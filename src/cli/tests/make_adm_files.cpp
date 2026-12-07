// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Writes small ADM BWF files (RIFF/WAVE + chna + axml) with known loudness,
// used by the ADM rendering test (tests/CheckAdm.cmake):
//   adm_bed_stereo.wav    DirectSpeakers stereo, 997 Hz at -23 dBFS   -> -23.0 LUFS
//   adm_object_front.wav  object at 0 deg,  mono -20 dBFS            -> -23.0 LUFS
//   adm_object_side.wav   object at 90 deg (weight 1.41 in 7.1.4)     -> -21.5 LUFS
//   adm_object_jump.wav   10 s at 0 deg, then jump to 90 deg          -> -22.2 LUFS

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace {

constexpr int kRate = 48000;

struct Entry {
    int index;
    std::string uid, trackRef, packRef;
};

std::vector<float> sine(double dbfs, int frames)
{
    const double a = std::pow(10.0, dbfs / 20.0);
    std::vector<float> s(static_cast<size_t>(frames));
    for (int n = 0; n < frames; ++n)
        s[static_cast<size_t>(n)] = static_cast<float>(a * std::sin(2.0 * 3.14159265358979323846 * 997.0 * n / kRate));
    return s;
}

void put16(std::string& b, std::uint16_t v) { b.push_back(static_cast<char>(v & 0xff)), b.push_back(static_cast<char>(v >> 8)); }
void put32(std::string& b, std::uint32_t v)
{
    for (int i = 0; i < 4; ++i)
        b.push_back(static_cast<char>((v >> (8 * i)) & 0xff));
}

std::string chunk(const char* id, const std::string& payload)
{
    std::string c(id, 4);
    put32(c, static_cast<std::uint32_t>(payload.size()));
    c += payload;
    if (payload.size() % 2)
        c.push_back('\0');
    return c;
}

bool writeBwf(const std::string& path, const std::vector<std::vector<float>>& tracks, const std::vector<Entry>& entries,
              const std::string& axml)
{
    const auto channels = static_cast<std::uint16_t>(tracks.size());
    const size_t frames = tracks[0].size();
    std::string fmt;
    put16(fmt, 1);
    put16(fmt, channels);
    put32(fmt, kRate);
    put32(fmt, kRate * channels * 2u);
    put16(fmt, static_cast<std::uint16_t>(channels * 2));
    put16(fmt, 16);

    std::string chna;
    put16(chna, channels);
    put16(chna, static_cast<std::uint16_t>(entries.size()));
    for (const auto& e : entries) {
        put16(chna, static_cast<std::uint16_t>(e.index));
        chna += e.uid + e.trackRef + e.packRef;
        chna.push_back('\0');
    }

    std::string data;
    data.reserve(frames * channels * 2);
    for (size_t i = 0; i < frames; ++i)
        for (const auto& t : tracks) {
            const double v = std::fmax(-1.0, std::fmin(1.0, t[i]));
            put16(data, static_cast<std::uint16_t>(static_cast<std::int16_t>(std::lround(v * 32767.0))));
        }

    const std::string body = "WAVE" + chunk("fmt ", fmt) + chunk("chna", chna) + chunk("axml", axml) + chunk("data", data);
    std::string file = "RIFF";
    put32(file, static_cast<std::uint32_t>(body.size()));
    file += body;
    std::ofstream out(path, std::ios::binary);
    out.write(file.data(), static_cast<std::streamsize>(file.size()));
    return static_cast<bool>(out);
}

const std::string kHead = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                          "<ebuCoreMain xmlns=\"urn:ebu:metadata-schema:ebuCore_2014\" xml:lang=\"en\">"
                          "<coreMetadata><format><audioFormatExtended>\n";
const std::string kTail = "</audioFormatExtended></format></coreMetadata></ebuCoreMain>\n";

std::string time(double s)
{
    char buf[32];
    std::snprintf(buf, sizeof(buf), "00:00:%08.5f", s);
    return buf;
}

struct ObjBlock {
    double rtime, duration, azimuth;
    bool jump;
};

std::string objectXml(const std::vector<ObjBlock>& blocks)
{
    std::string b;
    int i = 1;
    for (const auto& blk : blocks) {
        char id[64];
        std::snprintf(id, sizeof(id), "AB_00031001_%08d", i++);
        b += std::string("<audioBlockFormat audioBlockFormatID=\"") + id + "\" rtime=\"" + time(blk.rtime) +
             "\" duration=\"" + time(blk.duration) + "\">" + "<position coordinate=\"azimuth\">" +
             std::to_string(blk.azimuth) + "</position><position coordinate=\"elevation\">0.0</position>" +
             "<position coordinate=\"distance\">1.0</position>" +
             (blk.jump ? "<jumpPosition interpolationLength=\"0\">1</jumpPosition>" : "") + "</audioBlockFormat>";
    }
    return kHead +
           "<audioProgramme audioProgrammeID=\"APR_1001\" audioProgrammeName=\"Test\">"
           "<audioContentIDRef>ACO_1001</audioContentIDRef></audioProgramme>"
           "<audioContent audioContentID=\"ACO_1001\" audioContentName=\"Main\">"
           "<audioObjectIDRef>AO_1001</audioObjectIDRef></audioContent>"
           "<audioObject audioObjectID=\"AO_1001\" audioObjectName=\"Object\">"
           "<audioPackFormatIDRef>AP_00031001</audioPackFormatIDRef>"
           "<audioTrackUIDRef>ATU_00000001</audioTrackUIDRef></audioObject>"
           "<audioPackFormat audioPackFormatID=\"AP_00031001\" audioPackFormatName=\"Object\" typeLabel=\"0003\" "
           "typeDefinition=\"Objects\"><audioChannelFormatIDRef>AC_00031001</audioChannelFormatIDRef></audioPackFormat>"
           "<audioChannelFormat audioChannelFormatID=\"AC_00031001\" audioChannelFormatName=\"Object\" "
           "typeLabel=\"0003\" typeDefinition=\"Objects\">" +
           b +
           "</audioChannelFormat>"
           "<audioStreamFormat audioStreamFormatID=\"AS_00031001\" audioStreamFormatName=\"PCM_Object\" "
           "formatLabel=\"0001\" formatDefinition=\"PCM\">"
           "<audioChannelFormatIDRef>AC_00031001</audioChannelFormatIDRef>"
           "<audioTrackFormatIDRef>AT_00031001_01</audioTrackFormatIDRef></audioStreamFormat>"
           "<audioTrackFormat audioTrackFormatID=\"AT_00031001_01\" audioTrackFormatName=\"PCM_Object\" "
           "formatLabel=\"0001\" formatDefinition=\"PCM\">"
           "<audioStreamFormatIDRef>AS_00031001</audioStreamFormatIDRef></audioTrackFormat>"
           "<audioTrackUID UID=\"ATU_00000001\" sampleRate=\"48000\" bitDepth=\"16\">"
           "<audioTrackFormatIDRef>AT_00031001_01</audioTrackFormatIDRef>"
           "<audioPackFormatIDRef>AP_00031001</audioPackFormatIDRef></audioTrackUID>" +
           kTail;
}

} // namespace

int main(int argc, char* argv[])
{
    const std::string dir = argc > 1 ? std::string(argv[1]) + "/" : std::string();
    const std::vector<Entry> objChna{{1, "ATU_00000001", "AT_00031001_01", "AP_00031001"}};

    const std::string bedXml =
        kHead +
        "<audioProgramme audioProgrammeID=\"APR_1001\" audioProgrammeName=\"Test\">"
        "<audioContentIDRef>ACO_1001</audioContentIDRef></audioProgramme>"
        "<audioContent audioContentID=\"ACO_1001\" audioContentName=\"Main\">"
        "<audioObjectIDRef>AO_1001</audioObjectIDRef></audioContent>"
        "<audioObject audioObjectID=\"AO_1001\" audioObjectName=\"Bed\">"
        "<audioPackFormatIDRef>AP_00010002</audioPackFormatIDRef>"
        "<audioTrackUIDRef>ATU_00000001</audioTrackUIDRef><audioTrackUIDRef>ATU_00000002</audioTrackUIDRef></audioObject>"
        "<audioTrackUID UID=\"ATU_00000001\"><audioTrackFormatIDRef>AT_00010001_01</audioTrackFormatIDRef>"
        "<audioPackFormatIDRef>AP_00010002</audioPackFormatIDRef></audioTrackUID>"
        "<audioTrackUID UID=\"ATU_00000002\"><audioTrackFormatIDRef>AT_00010002_01</audioTrackFormatIDRef>"
        "<audioPackFormatIDRef>AP_00010002</audioPackFormatIDRef></audioTrackUID>" +
        kTail;
    const auto s23 = sine(-23.0, kRate * 10);
    bool ok = writeBwf(dir + "adm_bed_stereo.wav", {s23, s23},
                       {{1, "ATU_00000001", "AT_00010001_01", "AP_00010002"},
                        {2, "ATU_00000002", "AT_00010002_01", "AP_00010002"}},
                       bedXml);
    ok = ok && writeBwf(dir + "adm_object_front.wav", {sine(-20.0, kRate * 10)}, objChna, objectXml({{0, 10, 0.0, false}}));
    ok = ok && writeBwf(dir + "adm_object_side.wav", {sine(-20.0, kRate * 10)}, objChna, objectXml({{0, 10, 90.0, false}}));
    ok = ok && writeBwf(dir + "adm_object_jump.wav", {sine(-20.0, kRate * 20)}, objChna,
                        objectXml({{0, 10, 0.0, false}, {10, 10, 90.0, true}}));
    std::puts(ok ? "ADM test files written" : "could not write the ADM test files");
    return ok ? 0 : 1;
}
