// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Ffmpeg.h"

#include <cmath>
#include <map>

namespace lm::ffmpeg {

namespace {

#if JUCE_WINDOWS
constexpr const char* kExe = ".exe";
#else
constexpr const char* kExe = "";
#endif

Tools toolsIn(const juce::File& dir)
{
    return {dir.getChildFile(juce::String("ffmpeg") + kExe), dir.getChildFile(juce::String("ffprobe") + kExe)};
}

/// Runs a process and returns its standard output (stderr discarded).
bool runForOutput(const juce::StringArray& args, juce::MemoryBlock& out, int timeoutMs)
{
    juce::ChildProcess process;
    if (!process.start(args, juce::ChildProcess::wantStdOut))
        return false;

    juce::MemoryOutputStream stream(out, false);
    char buffer[65536];
    const auto start = juce::Time::getMillisecondCounter();
    for (;;) {
        const int n = process.readProcessOutput(buffer, sizeof(buffer));
        if (n > 0) {
            stream.write(buffer, static_cast<size_t>(n));
            continue;
        }
        if (!process.isRunning())
            break;
        if (juce::Time::getMillisecondCounter() - start > static_cast<juce::uint32>(timeoutMs)) {
            process.kill();
            return false;
        }
        juce::Thread::sleep(2);
    }
    stream.flush();
    return process.getExitCode() == 0;
}

double parseRate(const juce::String& rational)
{
    const auto num = rational.upToFirstOccurrenceOf("/", false, false).getDoubleValue();
    const auto den = rational.fromFirstOccurrenceOf("/", false, false).getDoubleValue();
    return den > 0.0 ? num / den : num;
}

// ---- Channel layouts ------------------------------------------------------------------------
// Standard FFmpeg layouts and the order of their channels (libavutil).
const std::map<juce::String, juce::StringArray>& layoutTable()
{
    static const std::map<juce::String, juce::StringArray> table{
        {"mono", {"FC"}},
        {"stereo", {"FL", "FR"}},
        {"2.1", {"FL", "FR", "LFE"}},
        {"3.0", {"FL", "FR", "FC"}},
        {"3.0(back)", {"FL", "FR", "BC"}},
        {"4.0", {"FL", "FR", "FC", "BC"}},
        {"quad", {"FL", "FR", "BL", "BR"}},
        {"quad(side)", {"FL", "FR", "SL", "SR"}},
        {"3.1", {"FL", "FR", "FC", "LFE"}},
        {"5.0", {"FL", "FR", "FC", "BL", "BR"}},
        {"5.0(side)", {"FL", "FR", "FC", "SL", "SR"}},
        {"4.1", {"FL", "FR", "FC", "LFE", "BC"}},
        {"5.1", {"FL", "FR", "FC", "LFE", "BL", "BR"}},
        {"5.1(side)", {"FL", "FR", "FC", "LFE", "SL", "SR"}},
        {"6.0", {"FL", "FR", "FC", "BC", "SL", "SR"}},
        {"6.0(front)", {"FL", "FR", "FLC", "FRC", "SL", "SR"}},
        {"3.1.2", {"FL", "FR", "FC", "LFE", "TFL", "TFR"}},
        {"hexagonal", {"FL", "FR", "FC", "BL", "BR", "BC"}},
        {"6.1", {"FL", "FR", "FC", "LFE", "BC", "SL", "SR"}},
        {"6.1(back)", {"FL", "FR", "FC", "LFE", "BL", "BR", "BC"}},
        {"6.1(front)", {"FL", "FR", "LFE", "FLC", "FRC", "SL", "SR"}},
        {"7.0", {"FL", "FR", "FC", "BL", "BR", "SL", "SR"}},
        {"7.0(front)", {"FL", "FR", "FC", "FLC", "FRC", "SL", "SR"}},
        {"7.1", {"FL", "FR", "FC", "LFE", "BL", "BR", "SL", "SR"}},
        {"7.1(wide)", {"FL", "FR", "FC", "LFE", "BL", "BR", "FLC", "FRC"}},
        {"7.1(wide-side)", {"FL", "FR", "FC", "LFE", "FLC", "FRC", "SL", "SR"}},
        {"5.1.2", {"FL", "FR", "FC", "LFE", "BL", "BR", "TFL", "TFR"}},
        {"octagonal", {"FL", "FR", "FC", "BL", "BR", "BC", "SL", "SR"}},
        {"cube", {"FL", "FR", "BL", "BR", "TFL", "TFR", "TBL", "TBR"}},
        {"5.1.4", {"FL", "FR", "FC", "LFE", "BL", "BR", "TFL", "TFR", "TBL", "TBR"}},
        {"7.1.2", {"FL", "FR", "FC", "LFE", "BL", "BR", "SL", "SR", "TFL", "TFR"}},
        {"7.1.4", {"FL", "FR", "FC", "LFE", "BL", "BR", "SL", "SR", "TFL", "TFR", "TBL", "TBR"}},
        {"7.2.3", {"FL", "FR", "FC", "LFE", "BL", "BR", "SL", "SR", "TFL", "TFR", "TBC", "LFE2"}},
        {"9.1.4", {"FL", "FR", "FC", "LFE", "BL", "BR", "FLC", "FRC", "SL", "SR", "TFL", "TFR", "TBL", "TBR"}},
    };
    return table;
}

struct Pos {
    double az, el;
    bool lfe;
};

Pos positionOf(const juce::String& name, bool hasSides)
{
    // Back L/R are the surrounds (110 deg) in 5.x layouts, rear surrounds
    // (135 deg) when side channels exist as well.
    const double back = hasSides ? 135.0 : 110.0;
    static const std::map<juce::String, Pos> fixed{
        {"FL", {30, 0, false}},     {"FR", {-30, 0, false}},    {"FC", {0, 0, false}},
        {"LFE", {0, -30, true}},    {"LFE2", {0, -30, true}},   {"FLC", {15, 0, false}},
        {"FRC", {-15, 0, false}},   {"BC", {180, 0, false}},    {"SL", {90, 0, false}},
        {"SR", {-90, 0, false}},    {"TC", {0, 90, false}},     {"TFL", {45, 45, false}},
        {"TFC", {0, 45, false}},    {"TFR", {-45, 45, false}},  {"TBL", {135, 45, false}},
        {"TBC", {180, 45, false}},  {"TBR", {-135, 45, false}}, {"TSL", {90, 45, false}},
        {"TSR", {-90, 45, false}},  {"WL", {60, 0, false}},     {"WR", {-60, 0, false}},
        {"BFL", {45, -30, false}},  {"BFC", {0, -30, false}},   {"BFR", {-45, -30, false}},
    };
    if (name == "BL")
        return {back, 0, false};
    if (name == "BR")
        return {-back, 0, false};
    if (auto it = fixed.find(name); it != fixed.end())
        return it->second;
    return {0, 0, false};
}

const char* friendlyLabel(const juce::String& n)
{
    static const std::map<juce::String, const char*> labels{
        {"FL", "L"},   {"FR", "R"},   {"FC", "C"},     {"LFE", "LFE"}, {"LFE2", "LFE2"}, {"BL", "Ls"},
        {"BR", "Rs"},  {"SL", "Lss"}, {"SR", "Rss"},   {"BC", "Cs"},   {"FLC", "Lc"},    {"FRC", "Rc"},
        {"TFL", "Ltf"}, {"TFR", "Rtf"}, {"TBL", "Ltr"}, {"TBR", "Rtr"}, {"TFC", "Ctf"},  {"TBC", "Ctr"},
        {"TC", "T"},   {"TSL", "Lts"}, {"TSR", "Rts"}, {"WL", "Lw"},   {"WR", "Rw"},
    };
    if (auto it = labels.find(n); it != labels.end())
        return it->second;
    return nullptr;
}

} // namespace

Tools locate(const juce::File& configuredFolder)
{
    juce::Array<juce::File> candidates;
    const auto self = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
    candidates.add(self.getChildFile("ffmpeg"));
    candidates.add(self);
    const auto module = juce::File::getSpecialLocation(juce::File::currentApplicationFile).getParentDirectory();
    candidates.add(module.getChildFile("ffmpeg"));
    if (configuredFolder != juce::File{})
        candidates.insert(0, configuredFolder);

    for (const auto& dir : candidates)
        if (auto tools = toolsIn(dir); tools.valid())
            return tools;

    // PATH
    const auto path = juce::SystemStats::getEnvironmentVariable("PATH", {});
#if JUCE_WINDOWS
    const auto dirs = juce::StringArray::fromTokens(path, ";", "\"");
#else
    const auto dirs = juce::StringArray::fromTokens(path, ":", "\"");
#endif
    for (const auto& d : dirs)
        if (d.isNotEmpty())
            if (auto tools = toolsIn(juce::File(d.unquoted())); tools.valid())
                return tools;
    return {};
}

std::optional<MediaInfo> probe(const Tools& tools, const juce::File& file, juce::String& error)
{
    if (!tools.valid()) {
        error = "FFmpeg not found";
        return std::nullopt;
    }

    juce::MemoryBlock out;
    const juce::StringArray args{tools.ffprobe.getFullPathName(), "-v", "error", "-print_format", "json",
                                 "-show_format", "-show_streams", file.getFullPathName()};
    if (!runForOutput(args, out, 60000)) {
        error = "ffprobe could not read the file";
        return std::nullopt;
    }

    const auto json = juce::JSON::parse(out.toString());
    if (!json.isObject()) {
        error = "ffprobe returned no information";
        return std::nullopt;
    }

    MediaInfo info;
    const auto format = json["format"];
    info.container = format["format_long_name"].toString();
    info.containerShort = format["format_name"].toString();
    info.durationSeconds = format["duration"].toString().getDoubleValue();
    if (!std::isfinite(info.durationSeconds) || info.durationSeconds < 0.0)
        info.durationSeconds = 0.0; // unknown
    info.bitRate = format["bit_rate"].toString().getLargeIntValue();

    int audioIndex = 0;
    if (const auto* streams = json["streams"].getArray()) {
        for (const auto& s : *streams) {
            const auto type = s["codec_type"].toString();
            if (type == "video" && !info.hasVideo) {
                // Cover art in audio files is an "attached picture", not video.
                const auto disposition = s["disposition"];
                if (static_cast<int>(disposition["attached_pic"]) == 1)
                    continue;
                info.hasVideo = true;
                info.videoCodec = s["codec_name"].toString();
                info.width = static_cast<int>(s["width"]);
                info.height = static_cast<int>(s["height"]);
                info.frameRate = parseRate(s["avg_frame_rate"].toString());
            } else if (type == "audio") {
                AudioStream a;
                a.index = audioIndex++;
                a.codec = s["codec_name"].toString();
                a.codecLongName = s["codec_long_name"].toString();
                a.profile = s["profile"].toString();
                a.layoutName = s["channel_layout"].toString();
                a.channels = static_cast<int>(s["channels"]);
                a.sampleRate = s["sample_rate"].toString().getDoubleValue();
                a.bitsPerSample = static_cast<int>(s["bits_per_raw_sample"].toString().getIntValue());
                const auto tags = s["tags"];
                a.language = tags["language"].toString();
                a.title = tags["title"].toString();
                a.objectBasedCodec = a.codec == "eac3" || a.codec == "truehd" || a.codec == "ac4";
                // Values outside these limits come from a damaged or hostile file.
                if (a.channels > 0 && a.channels <= kMaxDecodeChannels && a.sampleRate > 0.0 &&
                    a.sampleRate <= kMaxSampleRate)
                    info.audio.push_back(a);
            }
        }
    }

    if (info.audio.empty()) {
        error = "The file contains no audio.";
        return std::nullopt;
    }
    return info;
}

loudness::ChannelLayout layoutFromName(const juce::String& layoutName, int channels)
{
    const auto& table = layoutTable();
    const auto it = table.find(layoutName.trim().toLowerCase());
    if (it == table.end() || it->second.size() != channels)
        return loudness::ChannelLayout::forChannelCount(static_cast<std::size_t>(juce::jmax(0, channels)));

    const auto& names = it->second;
    const bool hasSides = names.contains("SL") || names.contains("SR");
    std::vector<loudness::ChannelInfo> list;
    for (const auto& n : names) {
        const auto p = positionOf(n, hasSides);
        loudness::ChannelInfo info;
        const char* label = friendlyLabel(n);
        info.label = label != nullptr ? label : n.toStdString();
        if (hasSides && n == "BL")
            info.label = "Lrs";
        if (hasSides && n == "BR")
            info.label = "Rrs";
        info.azimuthDeg = p.az;
        info.elevationDeg = p.el;
        info.isLfe = p.lfe;
        list.push_back(std::move(info));
    }
    if (layoutName == "mono")
        list[0].label = "M";
    return {layoutName.toStdString(), std::move(list)};
}

juce::String decodeAudio(const Tools& tools, const juce::File& file, int audioStreamIndex, int channels,
                         const std::function<bool(const float*, int)>& onBlock, const DecodeOptions& options)
{
    if (!tools.valid())
        return "FFmpeg not found";
    if (channels <= 0 || channels > kMaxDecodeChannels)
        return "Invalid channel count";

    juce::StringArray args{tools.ffmpeg.getFullPathName(), "-v", "error", "-nostdin", "-hide_banner"};
    if (options.startSeconds > 0.0)
        args.addArray({"-ss", juce::String(options.startSeconds, 3)});
    args.addArray({"-i", file.getFullPathName(), "-map", "0:a:" + juce::String(audioStreamIndex), "-vn", "-sn", "-dn"});
    if (options.outputChannels > 0)
        args.addArray({"-ac", juce::String(options.outputChannels)});
    if (options.outputSampleRate > 0.0)
        args.addArray({"-ar", juce::String(juce::roundToInt(options.outputSampleRate))});
    args.addArray({"-acodec", "pcm_f32le", "-f", "f32le", "-"});

    juce::ChildProcess process;
    if (!process.start(args, juce::ChildProcess::wantStdOut))
        return "FFmpeg could not be started";

    const int frameBytes = channels * static_cast<int>(sizeof(float));
    std::vector<char> buffer(static_cast<size_t>(frameBytes) * 16384);
    size_t filled = 0;
    bool stopped = false;

    for (;;) {
        const int n = process.readProcessOutput(buffer.data() + filled, static_cast<int>(buffer.size() - filled));
        if (n > 0) {
            filled += static_cast<size_t>(n);
            const auto frames = static_cast<int>(filled / static_cast<size_t>(frameBytes));
            if (frames > 0) {
                if (!onBlock(reinterpret_cast<const float*>(buffer.data()), frames)) {
                    stopped = true;
                    break;
                }
                const auto used = static_cast<size_t>(frames) * static_cast<size_t>(frameBytes);
                std::memmove(buffer.data(), buffer.data() + used, filled - used);
                filled -= used;
            }
            continue;
        }
        if (!process.isRunning())
            break;
        juce::Thread::sleep(1);
    }

    if (stopped) {
        process.kill();
        return {};
    }
    if (process.getExitCode() != 0)
        return "FFmpeg could not decode the audio (damaged file or unsupported codec)";
    return {};
}

juce::MemoryBlock extractFramePng(const Tools& tools, const juce::File& file, double seconds, int width)
{
    juce::MemoryBlock out;
    if (!tools.valid())
        return out;
    const juce::StringArray args{tools.ffmpeg.getFullPathName(),
                                 "-v", "error", "-nostdin", "-hide_banner",
                                 "-ss", juce::String(juce::jmax(0.0, seconds), 3),
                                 "-i", file.getFullPathName(),
                                 "-frames:v", "1", "-an",
                                 "-vf", "scale=" + juce::String(width) + ":-2",
                                 "-f", "image2pipe", "-vcodec", "png", "-"};
    if (!runForOutput(args, out, 30000))
        out.reset();
    return out;
}

} // namespace lm::ffmpeg
