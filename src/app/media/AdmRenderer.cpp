// SPDX-License-Identifier: AGPL-3.0-or-later
//
// ADM BWF rendering with the EBU open-source libraries:
//   libbw64 (file reading), libadm (ITU-R BS.2076 metadata),
//   libear (ITU-R BS.2127 gain calculators).
//
// Pipeline (per BS.2127, simplified where it cannot change loudness):
//  1. Read axml + chna, parse the ADM document (common definitions added).
//  2. Follow the routes of the first audioProgramme (or of every object when
//     there is no programme) down to each audioTrackUID / audioChannelFormat.
//  3. For each audioBlockFormat, compute loudspeaker gains:
//       Objects        -> GainCalculatorObjects (direct + diffuse)
//       DirectSpeakers -> GainCalculatorDirectSpeakers
//     HOA, Matrix and Binaural channels are skipped (with a warning).
//  4. Apply the gains sample by sample, interpolating between blocks as
//     BS.2127 specifies (over the whole block, or over interpolationLength
//     when jumpPosition is set).
// Simplification: the diffuse part is combined by power with the direct
// part (sqrt(direct^2 + diffuse^2)) instead of being sent through the
// decorrelation filters. Those filters have a flat magnitude response, so
// the energy per loudspeaker, and therefore the measured loudness, is the
// same; only the inter-channel coherence differs.

#include "AdmRenderer.h"

#include "../Log.h"

#include <atomic>
#include <functional>
#include <cmath>
#include <limits>
#include <mutex>

#if LM_HAVE_ADM
#include <adm/adm.hpp>
#include <adm/common_definitions.hpp>
#include <adm/parse.hpp>
#include <bw64/bw64.hpp>
#include <ear/ear.hpp>

#include <map>
#include <set>
#include <sstream>

#if JUCE_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#endif

namespace lm::media {

namespace {
std::mutex layoutMutex;
juce::String currentLayout{"4+7+0"};
} // namespace

const std::vector<AdmLayoutChoice>& admLayouts()
{
    static const std::vector<AdmLayoutChoice> layouts{
        {"0+2+0", "2.0"}, {"0+5+0", "5.1"}, {"4+5+0", "5.1.4"},
        {"4+7+0", "7.1.4"}, {"4+9+0", "9.1.4"}, {"9+10+3", "22.2"},
    };
    return layouts;
}

bool admRenderingAvailable()
{
#if LM_HAVE_ADM
    return true;
#else
    return false;
#endif
}

void setAdmRenderLayout(const juce::String& id)
{
    for (const auto& l : admLayouts())
        if (id == l.id) {
            const std::scoped_lock lock(layoutMutex);
            currentLayout = id;
            return;
        }
}

juce::String admRenderLayout()
{
    const std::scoped_lock lock(layoutMutex);
    return currentLayout;
}

#if !LM_HAVE_ADM

bool renderAdm(const juce::File&, const juce::String&, AdmRenderInfo& info, const std::function<void(const AdmRenderInfo&)>&,
               const std::function<bool(const float* const*, int, int, double)>&)
{
    info.error = "ADM rendering is not included in this build.";
    return false;
}

#else

namespace {

constexpr std::int64_t kNoEnd = std::numeric_limits<std::int64_t>::max();

std::int64_t toSamples(const adm::Time& t, double sampleRate)
{
    return static_cast<std::int64_t>(std::llround(static_cast<double>(t.asNanoseconds().count()) * sampleRate / 1e9));
}

/// One block of metadata with the gains it produces.
struct GainBlock {
    std::int64_t start = 0;
    std::int64_t end = kNoEnd;
    std::int64_t interpolation = 0; ///< ramp length from the previous gains
    std::vector<float> gains;       ///< per output loudspeaker
};

struct Track {
    int input = 0; ///< channel index in the file
    std::vector<GainBlock> blocks;
    // Render state
    size_t current = 0;
    std::vector<float> previous; ///< gains before the current block's ramp
};

ear::ObjectsTypeMetadata toEar(const adm::AudioBlockFormatObjects& b)
{
    ear::ObjectsTypeMetadata m;
    m.cartesian = b.get<adm::Cartesian>().get();
    if (b.has<adm::CartesianPosition>()) {
        const auto p = b.get<adm::CartesianPosition>();
        m.position = ear::CartesianPosition(p.get<adm::X>().get(), p.get<adm::Y>().get(),
                                            p.has<adm::Z>() ? p.get<adm::Z>().get() : 0.0);
    } else if (b.has<adm::SphericalPosition>()) {
        const auto p = b.get<adm::SphericalPosition>();
        m.position = ear::PolarPosition(p.get<adm::Azimuth>().get(), p.get<adm::Elevation>().get(),
                                        p.has<adm::Distance>() ? p.get<adm::Distance>().get() : 1.0);
    }
    m.width = b.get<adm::Width>().get();
    m.height = b.get<adm::Height>().get();
    m.depth = b.get<adm::Depth>().get();
    m.gain = b.get<adm::Gain>().asLinear();
    m.diffuse = b.get<adm::Diffuse>().get();
    m.screenRef = b.get<adm::ScreenRef>().get();
    if (b.has<adm::ChannelLock>()) {
        const auto cl = b.get<adm::ChannelLock>();
        m.channelLock.flag = cl.get<adm::ChannelLockFlag>().get();
        if (cl.has<adm::MaxDistance>())
            m.channelLock.maxDistance = static_cast<double>(cl.get<adm::MaxDistance>().get());
    }
    if (b.has<adm::ObjectDivergence>()) {
        const auto od = b.get<adm::ObjectDivergence>();
        const double divergence = od.get<adm::Divergence>().get();
        if (m.cartesian)
            m.objectDivergence = ear::CartesianObjectDivergence(divergence, od.get<adm::PositionRange>().get());
        else
            m.objectDivergence = ear::PolarObjectDivergence(divergence, od.get<adm::AzimuthRange>().get());
    }
    return m;
}

ear::DirectSpeakersTypeMetadata toEar(const adm::AudioBlockFormatDirectSpeakers& b, const adm::AudioChannelFormat& channel,
                                      const std::shared_ptr<const adm::AudioPackFormat>& pack)
{
    ear::DirectSpeakersTypeMetadata m;
    if (b.has<adm::SpeakerLabels>())
        for (const auto& label : b.get<adm::SpeakerLabels>())
            m.speakerLabels.push_back(label.get());
    if (b.has<adm::CartesianSpeakerPosition>()) {
        const auto p = b.get<adm::CartesianSpeakerPosition>();
        ear::CartesianSpeakerPosition c;
        c.X = p.get<adm::X>().get();
        c.Y = p.get<adm::Y>().get();
        c.Z = p.has<adm::Z>() ? p.get<adm::Z>().get() : 0.0;
        m.position = c;
    } else if (b.has<adm::SphericalSpeakerPosition>()) {
        const auto p = b.get<adm::SphericalSpeakerPosition>();
        ear::PolarSpeakerPosition s;
        s.azimuth = p.get<adm::Azimuth>().get();
        s.elevation = p.get<adm::Elevation>().get();
        s.distance = p.has<adm::Distance>() ? p.get<adm::Distance>().get() : 1.0;
        if (p.has<adm::AzimuthMin>())
            s.azimuthMin = static_cast<double>(p.get<adm::AzimuthMin>().get());
        if (p.has<adm::AzimuthMax>())
            s.azimuthMax = static_cast<double>(p.get<adm::AzimuthMax>().get());
        if (p.has<adm::ElevationMin>())
            s.elevationMin = static_cast<double>(p.get<adm::ElevationMin>().get());
        if (p.has<adm::ElevationMax>())
            s.elevationMax = static_cast<double>(p.get<adm::ElevationMax>().get());
        m.position = s;
    }
    if (channel.has<adm::Frequency>()) {
        const auto f = channel.get<adm::Frequency>();
        if (f.has<adm::LowPass>())
            m.channelFrequency.lowPass = static_cast<double>(f.get<adm::LowPass>().get());
        if (f.has<adm::HighPass>())
            m.channelFrequency.highPass = static_cast<double>(f.get<adm::HighPass>().get());
    }
    if (pack != nullptr)
        m.audioPackFormatID = adm::formatId(pack->get<adm::AudioPackFormatId>());
    return m;
}

/// Path usable by the narrow-character file API of libbw64.
std::string narrowPath(const juce::File& file)
{
    const auto path = file.getFullPathName();
#if JUCE_WINDOWS
    bool ascii = true;
    for (auto c : path)
        ascii = ascii && c < 128;
    if (!ascii) {
        wchar_t shortPath[MAX_PATH * 2] = {};
        if (GetShortPathNameW(path.toWideCharPointer(), shortPath, MAX_PATH * 2) > 0)
            return juce::String(shortPath).toStdString();
    }
#endif
    return path.toStdString();
}

template <typename Block>
void addTiming(GainBlock& g, const Block& b, double sampleRate, std::int64_t objectStart)
{
    g.start = objectStart + (b.template has<adm::Rtime>() ? toSamples(b.template get<adm::Rtime>().get(), sampleRate) : 0);
    if (b.template has<adm::Duration>())
        g.end = g.start + toSamples(b.template get<adm::Duration>().get(), sampleRate);
}

} // namespace

bool renderAdm(const juce::File& file, const juce::String& layoutId, AdmRenderInfo& info,
               const std::function<void(const AdmRenderInfo&)>& onPrepared,
               const std::function<bool(const float* const* channels, int numChannels, int frames, double progress)>& onBlock)
{
    try {
        auto reader = bw64::readFile(narrowPath(file));
        const auto axml = reader->axmlChunk();
        const auto chna = reader->chnaChunk();
        if (axml == nullptr || chna == nullptr) {
            info.error = "The file has no ADM metadata (axml/chna).";
            return false;
        }
        info.sampleRate = reader->sampleRate();
        info.frames = static_cast<std::int64_t>(reader->numberOfFrames());
        info.inputTracks = reader->channels();
        const double sr = info.sampleRate;

        // Output layout
        info.layoutId = layoutId;
        for (const auto& l : admLayouts())
            if (layoutId == l.id)
                info.layoutLabel = l.label;
        if (info.layoutLabel.isEmpty()) {
            info.layoutId = "4+7+0";
            info.layoutLabel = "7.1.4";
        }
        const ear::Layout earLayout = ear::getLayout(info.layoutId.toStdString());
        std::vector<loudness::ChannelInfo> outChannels;
        for (const auto& c : earLayout.channels()) {
            loudness::ChannelInfo ci;
            ci.label = c.name();
            ci.azimuthDeg = c.polarPositionNominal().azimuth;
            ci.elevationDeg = c.polarPositionNominal().elevation;
            ci.isLfe = c.isLfe();
            outChannels.push_back(ci);
        }
        info.layout = loudness::ChannelLayout(info.layoutLabel.toStdString() + " (ADM)", outChannels);
        const size_t outCount = outChannels.size();

        // Metadata
        std::istringstream xml(axml->data());
        auto document = adm::parseXml(xml, adm::xml::ParserOptions::recursive_node_search);
        adm::addCommonDefinitionsTo(document);

        std::map<std::string, int> trackIndexByUid;
        for (const auto& id : chna->audioIds())
            trackIndexByUid[id.uid()] = static_cast<int>(id.trackIndex()) - 1;

        // Track routes: programme -> contents -> objects (nested) -> track UIDs.
        struct TrackRoute {
            std::shared_ptr<const adm::AudioObject> object;
            std::shared_ptr<const adm::AudioTrackUid> uid;
            std::shared_ptr<const adm::AudioChannelFormat> channel;
        };
        std::vector<TrackRoute> routes;
        std::set<const adm::AudioObject*> visited;
        std::function<void(std::shared_ptr<const adm::AudioObject>)> addObject =
            [&](std::shared_ptr<const adm::AudioObject> object) {
                if (object == nullptr || !visited.insert(object.get()).second)
                    return;
                for (const auto& uid : object->getReferences<adm::AudioTrackUid>()) {
                    std::shared_ptr<const adm::AudioChannelFormat> channel = uid->getReference<adm::AudioChannelFormat>();
                    if (channel == nullptr)
                        if (const auto track = uid->getReference<adm::AudioTrackFormat>())
                            if (const auto stream = track->getReference<adm::AudioStreamFormat>())
                                channel = stream->getReference<adm::AudioChannelFormat>();
                    routes.push_back({object, uid, channel});
                }
                for (const auto& nested : object->getReferences<adm::AudioObject>())
                    addObject(nested);
            };
        const auto programmes = document->getElements<adm::AudioProgramme>();
        if (programmes.size() > 0) {
            for (const auto& content : (*programmes.begin())->getReferences<adm::AudioContent>())
                for (const auto& object : content->getReferences<adm::AudioObject>())
                    addObject(object);
            if (programmes.size() > 1)
                info.warnings.add("The file has several programmes; the first one is measured.");
        } else {
            for (const auto& object : document->getElements<adm::AudioObject>())
                addObject(object);
        }

        ear::GainCalculatorObjects objectsCalc(earLayout);
        ear::GainCalculatorDirectSpeakers speakersCalc(earLayout);
        std::vector<float> direct(outCount), diffuse(outCount), speakerGains(outCount);
        std::set<std::string> seenUids;
        std::vector<Track> tracks;

        for (const auto& route : routes) {
            const auto& uid = route.uid;
            const auto& channel = route.channel;
            const auto& object = route.object;
            if (uid == nullptr || channel == nullptr)
                continue;
            const auto uidText = adm::formatId(uid->get<adm::AudioTrackUidId>());
            if (!seenUids.insert(uidText).second)
                continue;
            const auto found = trackIndexByUid.find(uidText);
            if (found == trackIndexByUid.end() || found->second < 0 || found->second >= info.inputTracks) {
                ++info.skippedTracks;
                continue;
            }

            std::int64_t objectStart = 0;
            std::int64_t objectEnd = kNoEnd;
            double objectGain = 1.0;
            if (object != nullptr) {
                if (object->has<adm::Start>())
                    objectStart = toSamples(object->get<adm::Start>().get(), sr);
                if (object->has<adm::Duration>())
                    objectEnd = objectStart + toSamples(object->get<adm::Duration>().get(), sr);
                objectGain = object->get<adm::Gain>().asLinear();
            }

            Track track;
            track.input = found->second;
            const auto type = channel->get<adm::TypeDescriptor>();
            if (type == adm::TypeDefinition::OBJECTS) {
                for (const auto& b : channel->getElements<adm::AudioBlockFormatObjects>()) {
                    GainBlock g;
                    addTiming(g, b, sr, objectStart);
                    const bool jump = b.has<adm::JumpPosition>() && b.get<adm::JumpPosition>().get<adm::JumpPositionFlag>().get();
                    if (jump)
                        g.interpolation = b.get<adm::JumpPosition>().has<adm::InterpolationLength>()
                                              ? toSamples(adm::Time(std::chrono::duration_cast<std::chrono::nanoseconds>(
                                                              b.get<adm::JumpPosition>().get<adm::InterpolationLength>().get())),
                                                          sr)
                                              : 0;
                    else
                        g.interpolation = g.end != kNoEnd ? g.end - g.start : 0;
                    objectsCalc.calculate(toEar(b), direct, diffuse, [](const ear::Warning&) {});
                    g.gains.resize(outCount);
                    for (size_t o = 0; o < outCount; ++o)
                        g.gains[o] = static_cast<float>(objectGain * std::sqrt(direct[o] * direct[o] + diffuse[o] * diffuse[o]));
                    track.blocks.push_back(std::move(g));
                }
                ++info.objectTracks;
            } else if (type == adm::TypeDefinition::DIRECT_SPEAKERS) {
                const auto pack = uid->getReference<adm::AudioPackFormat>();
                for (const auto& b : channel->getElements<adm::AudioBlockFormatDirectSpeakers>()) {
                    GainBlock g;
                    addTiming(g, b, sr, objectStart);
                    speakersCalc.calculate(toEar(b, *channel, pack), speakerGains, [](const ear::Warning&) {});
                    g.gains.resize(outCount);
                    for (size_t o = 0; o < outCount; ++o)
                        g.gains[o] = static_cast<float>(objectGain * speakerGains[o]);
                    track.blocks.push_back(std::move(g));
                }
                ++info.speakerTracks;
            } else {
                ++info.skippedTracks;
                continue;
            }
            if (track.blocks.empty()) {
                ++info.skippedTracks;
                continue;
            }
            // Open-ended blocks last until the next block; nothing plays after the object ends.
            for (size_t i = 0; i < track.blocks.size(); ++i) {
                auto& g = track.blocks[i];
                if (g.end == kNoEnd && i + 1 < track.blocks.size())
                    g.end = track.blocks[i + 1].start;
                g.end = std::min(g.end, objectEnd);
            }
            track.previous = track.blocks.front().gains; // first block: no ramp
            track.blocks.front().interpolation = 0;
            tracks.push_back(std::move(track));
        }

        if (info.skippedTracks > 0)
            info.warnings.add(juce::String(info.skippedTracks) +
                              " ADM track(s) skipped (HOA, Matrix or Binaural, or not referenced).");
        if (tracks.empty()) {
            info.error = "No renderable ADM track (Objects or DirectSpeakers) was found.";
            return false;
        }
        log::info("ADM: " + juce::String(info.objectTracks) + " object and " + juce::String(info.speakerTracks) +
                  " direct-speaker track(s) rendered to " + info.layoutLabel + " (" + info.layoutId + ")");
        if (onPrepared)
            onPrepared(info);

        // Rendering
        constexpr std::uint64_t kBlock = 4096;
        const auto inCount = static_cast<size_t>(info.inputTracks);
        std::vector<float> interleaved(kBlock * inCount);
        std::vector<std::vector<float>> out(outCount, std::vector<float>(kBlock));
        std::vector<const float*> outPtrs(outCount);
        for (size_t o = 0; o < outCount; ++o)
            outPtrs[o] = out[o].data();

        std::int64_t position = 0;
        while (position < info.frames) {
            const auto n = static_cast<std::int64_t>(reader->read(interleaved.data(), kBlock));
            if (n <= 0)
                break;
            for (auto& ch : out)
                std::fill(ch.begin(), ch.begin() + n, 0.0f);

            for (auto& t : tracks) {
                const float* in = interleaved.data() + t.input;
                std::int64_t s = 0;
                while (s < n) {
                    const std::int64_t time = position + s;
                    while (t.current < t.blocks.size() && time >= t.blocks[t.current].end) {
                        t.previous = t.blocks[t.current].gains;
                        ++t.current;
                    }
                    if (t.current >= t.blocks.size())
                        break; // object finished
                    const auto& b = t.blocks[t.current];
                    if (time < b.start) { // silent until the block starts
                        s = std::min<std::int64_t>(n, b.start - position);
                        continue;
                    }
                    const std::int64_t rampEnd = b.start + b.interpolation;
                    const bool ramping = time < rampEnd && b.interpolation > 0;
                    const std::int64_t segEnd = std::min({n, b.end - position, ramping ? rampEnd - position : n});
                    for (size_t o = 0; o < outCount; ++o) {
                        float* dst = out[o].data();
                        if (ramping) {
                            const double step = (b.gains[o] - t.previous[o]) / static_cast<double>(b.interpolation);
                            double g = t.previous[o] + step * static_cast<double>(time - b.start);
                            if (g == 0.0 && step == 0.0)
                                continue;
                            for (std::int64_t k = s; k < segEnd; ++k, g += step)
                                dst[k] += static_cast<float>(g) * in[static_cast<size_t>(k) * inCount];
                        } else {
                            const float g = b.gains[o];
                            if (g == 0.0f)
                                continue;
                            for (std::int64_t k = s; k < segEnd; ++k)
                                dst[k] += g * in[static_cast<size_t>(k) * inCount];
                        }
                    }
                    s = segEnd;
                }
            }

            position += n;
            const double progress = info.frames > 0 ? static_cast<double>(position) / static_cast<double>(info.frames) : 0.0;
            if (onBlock && !onBlock(outPtrs.data(), static_cast<int>(outCount), static_cast<int>(n), progress))
                return true; // cancelled by the caller
        }
        return true;
    } catch (const std::exception& e) {
        info.error = juce::String("ADM: ") + e.what();
        log::error("ADM rendering failed for '" + file.getFileName() + "': " + e.what());
        return false;
    }
}

#endif

} // namespace lm::media
