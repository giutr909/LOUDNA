// SPDX-License-Identifier: AGPL-3.0-or-later
#include "loudness/Standards.hpp"

#include <array>
#include <cmath>
#include <vector>

namespace loudness {

namespace {

std::vector<LoudnessStandard> makeStandards()
{
    using C = StandardCategory;
    std::vector<LoudnessStandard> s;

    s.push_back({"ebu-r128", "EBU R 128", C::Broadcast, -23.0, 0.5, 0.5, -1.0, std::nullopt, std::nullopt, std::nullopt,
                 "EBU R 128 - Loudness normalisation and permitted maximum level of audio signals"});
    s.push_back({"ebu-r128-live", "EBU R 128 (live)", C::Broadcast, -23.0, 1.0, 1.0, -1.0, std::nullopt, std::nullopt,
                 std::nullopt, "EBU R 128 - tolerance for live programmes"});
    s.push_back({"ebu-r128-s1", "EBU R 128 s1 (short form / ads)", C::Broadcast, -23.0, 0.5, 0.5, -1.0, std::nullopt,
                 -18.0, std::nullopt, "EBU R 128 s1 - Loudness parameters for short-form content"});
    s.push_back({"atsc-a85", "ATSC A/85", C::Broadcast, -24.0, 2.0, 2.0, -2.0, std::nullopt, std::nullopt, std::nullopt,
                 "ATSC A/85 - Techniques for establishing and maintaining audio loudness for digital television"});
    s.push_back({"br-portaria-354", "Brasil - Portaria MC 354/2012", C::Broadcast, -23.0, 2.0, 2.0, std::nullopt, 15.0,
                 std::nullopt, std::nullopt, "Portaria MC n. 354/2012 (ITU-R BS.1770 / EBU R 128 LRA)"});
    s.push_back({"br-commercials", "Brasil - TV commercials (delivery)", C::Broadcast, -23.0, 0.0, 1.0, -3.0, 8.0,
                 std::nullopt, std::nullopt, "Brazilian broadcast industry delivery recommendation based on EBU R 128"});
    s.push_back({"op-59", "OP-59 (Australia)", C::Broadcast, -24.0, 1.0, 1.0, -2.0, std::nullopt, std::nullopt,
                 std::nullopt, "Free TV Australia OP-59 - Measurement and management of loudness"});
    s.push_back({"arib-tr-b32", "ARIB TR-B32 (Japan)", C::Broadcast, -24.0, 1.0, 1.0, -1.0, std::nullopt, std::nullopt,
                 std::nullopt, "ARIB TR-B32 - Operational guidelines for loudness of digital television programmes"});
    s.push_back({"streaming-music", "Streaming - music (-14 LUFS)", C::Streaming, -14.0, 1.0, 1.0, -1.0, std::nullopt,
                 std::nullopt, std::nullopt, "Common normalisation reference level of music streaming services"});
    s.push_back({"streaming-speech", "Streaming - speech / podcast (-16 LUFS)", C::Streaming, -16.0, 1.0, 1.0, -1.0,
                 std::nullopt, std::nullopt, std::nullopt, "AES TD1004 - Recommendations for loudness of audio streaming"});

    // Named streaming services. Each reference says where the values come from
    // and whether the service publishes them; see docs/STANDARDS.md.
    const auto none = std::nullopt;
    s.push_back({"spotify", "Spotify", C::AudioPlatform, -14.0, 1.0, 1.0, -1.0, none, none, none,
                 "Spotify for Artists, Loudness normalization (official): -14 LUFS (ITU-R BS.1770); true peak below "
                 "-1 dBTP, or -2 dBTP for masters louder than -14 LUFS."});
    s.push_back({"spotify-loud", "Spotify (Loud)", C::AudioPlatform, -11.0, 1.0, 1.0, -2.0, none, none, none,
                 "Spotify for Artists, Loudness normalization (official): \"Loud\" listening setting, -11 LUFS; masters "
                 "louder than -14 LUFS should stay below -2 dBTP."});
    s.push_back({"apple-music", "Apple Music", C::AudioPlatform, -16.0, 1.0, 1.0, -1.0, none, none, none,
                 "Sound Check normalises to about -16 LUFS (measured, widely reported; Apple does not publish the "
                 "level). True peak -1 dBTP: Apple Digital Masters guidance."});
    s.push_back({"apple-podcasts", "Apple Podcasts", C::AudioPlatform, -16.0, 1.0, 1.0, -1.0, none, none, none,
                 "Apple Podcasts audio requirements (official): -16 LKFS +/- 1 dB, true peak at or below -1 dBFS "
                 "(ITU-R BS.1770)."});
    s.push_back({"youtube-music", "YouTube Music", C::AudioPlatform, -14.0, 1.0, 1.0, -1.0, none, none, none,
                 "YouTube normalises loud content down to about -14 LUFS (measured, widely reported; Google does not "
                 "publish the level). -1 dBTP is the usual delivery margin."});
    s.push_back({"deezer", "Deezer", C::AudioPlatform, -15.0, 1.0, 1.0, -1.0, none, none, none,
                 "Deezer normalisation at -15 LUFS (stated by the Deezer community team; no current official "
                 "specification). -1 dBTP is the usual delivery margin."});
    s.push_back({"tidal", "TIDAL", C::AudioPlatform, -14.0, 1.0, 1.0, -1.0, none, none, none,
                 "TIDAL normalisation at -14 LUFS, ITU-R BS.1770 (widely reported). -1 dBTP is the usual delivery "
                 "margin."});
    s.push_back({"amazon-music", "Amazon Music", C::AudioPlatform, -14.0, 1.0, 1.0, -2.0, none, none, none,
                 "Amazon Music normalisation at about -14 LUFS, -2 dBTP (widely reported; Amazon does not publish a "
                 "specification)."});

    s.push_back({"youtube", "YouTube", C::VideoPlatform, -14.0, 1.0, 1.0, -1.0, none, none, none,
                 "YouTube normalises loud content down to about -14 LUFS (measured, widely reported; Google does not "
                 "publish the level). -1 dBTP is the usual delivery margin."});
    s.push_back({"netflix", "Netflix", C::VideoPlatform, -27.0, 2.0, 2.0, -2.0, none, none, none,
                 "Netflix Sound Mix Specifications (official): -27 LKFS +/- 2 LU, true peak -2 dBTP. Netflix measures "
                 "DIALOGUE-GATED loudness (ITU-R BS.1770-1 with dialogue gating); this meter measures the full "
                 "programme, so compare the dialogue level with a dialogue-gated tool before delivery."});
    s.push_back({"prime-video", "Prime Video", C::VideoPlatform, -24.0, 2.0, 2.0, -2.0, none, none, none,
                 "Prime Video delivery follows ATSC A/85: -24 LKFS +/- 2 LU, -2 dBTP. The specification of each "
                 "project prevails."});
    s.push_back({"hbo-max", "HBO Max", C::VideoPlatform, -24.0, 2.0, 2.0, -2.0, none, none, none,
                 "HBO Max audio/video specifications (official): -24 LKFS +/- 2 LU, true peak -2 dBTP. The "
                 "specification of each project prevails."});
    s.push_back({"vimeo", "Vimeo", C::VideoPlatform, -16.0, 1.0, 1.0, -1.0, none, none, none,
                 "Vimeo publishes no loudness target and does not normalise; this preset uses the AES TD1004 web "
                 "reference (-16 LUFS, -1 dBTP)."});

    s.push_back({"music-reference", "Music - reference (-18 LUFS)", C::Music, -18.0, 2.0, 2.0, -1.0, std::nullopt,
                 std::nullopt, std::nullopt, "Production reference level for dynamic music"});
    return s;
}

const std::vector<LoudnessStandard>& standards()
{
    static const std::vector<LoudnessStandard> instance = makeStandards();
    return instance;
}

constexpr double kWarningMargin = 0.5;

Verdict checkMax(double value, const std::optional<double>& limit) noexcept
{
    if (!limit)
        return Verdict::NotAvailable;
    if (std::isnan(value))
        return Verdict::NotAvailable;
    if (value > *limit)
        return Verdict::Fail;
    if (value > *limit - kWarningMargin)
        return Verdict::Warning;
    return Verdict::Pass;
}

Verdict worst(Verdict a, Verdict b) noexcept { return static_cast<int>(a) > static_cast<int>(b) ? a : b; }

} // namespace

std::span<const LoudnessStandard> builtInStandards() { return standards(); }

const LoudnessStandard* findStandard(std::string_view id)
{
    for (const auto& s : standards())
        if (s.id == id)
            return &s;
    return nullptr;
}

ComplianceReport evaluate(const Readings& r, const LoudnessStandard& standard) noexcept
{
    ComplianceReport report;

    if (std::isfinite(r.integratedLufs)) {
        const double deviation = r.integratedLufs - standard.targetLufs;
        if (deviation > standard.toleranceAboveLu + 1.0e-9 || -deviation > standard.toleranceBelowLu + 1.0e-9)
            report.integrated = Verdict::Fail;
        else if (std::fabs(deviation) > 0.5 * std::max(standard.toleranceAboveLu, standard.toleranceBelowLu) &&
                 std::fabs(deviation) > 0.2)
            report.integrated = Verdict::Warning;
        else
            report.integrated = Verdict::Pass;
    }

    if (r.step > 0)
        report.truePeak = checkMax(linearToDb(r.truePeakMax), standard.maxTruePeakDbtp);
    report.loudnessRange = checkMax(r.loudnessRangeLu, standard.maxLoudnessRangeLu);
    report.shortTerm = checkMax(r.maxShortTermLufs, standard.maxShortTermLufs);
    report.momentary = checkMax(r.maxMomentaryLufs, standard.maxMomentaryLufs);

    // No overall verdict before programme loudness exists: a meter that has
    // heard nothing must not claim compliance.
    if (report.integrated == Verdict::NotAvailable)
        return report;
    for (Verdict v : {report.integrated, report.truePeak, report.loudnessRange, report.shortTerm, report.momentary})
        report.overall = worst(report.overall, v);
    return report;
}

} // namespace loudness
