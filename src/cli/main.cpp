// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Command-line loudness analysis, for batch quality control and automation.
//
//   loudna-analyze [--standard <id>] [--json] [--stream <n>] [--ffmpeg <folder> | --no-ffmpeg] <file> [<file> ...]
//   loudna-analyze --list-standards
//
// Exit code: 0 = all files measured (and compliant when --standard is given),
//            1 = at least one file is not compliant,
//            2 = at least one file could not be measured / usage error.

#include <juce_audio_formats/juce_audio_formats.h>

#include "../app/media/AdmRenderer.h"
#include "../app/media/MediaAnalysis.h"
#include "loudness/Standards.hpp"

#include <cmath>
#include <iostream>

namespace {

juce::String num(double v, int decimals = 1)
{
    return std::isfinite(v) ? juce::String(v, decimals) : juce::String("null");
}

juce::String verdictName(loudness::Verdict v)
{
    switch (v) {
    case loudness::Verdict::Pass: return "pass";
    case loudness::Verdict::Warning: return "near-limit";
    case loudness::Verdict::Fail: return "fail";
    case loudness::Verdict::NotAvailable: break;
    }
    return "n/a";
}

void printUsage()
{
    std::cout << "Usage: loudna-analyze [--standard <id>] [--json] [--stream <n>]\n"
                 "                        [--ffmpeg <folder> | --no-ffmpeg] <file> [<file> ...]\n"
                 "       loudna-analyze --list-standards\n\n"
                 "Measures integrated loudness, loudness range, true peak and maximum\n"
                 "momentary / short-term loudness (ITU-R BS.1770-5, EBU R 128).\n\n"
                 "Audio and video files are decoded with FFmpeg when it is found (folder\n"
                 "'ffmpeg' next to this program, --ffmpeg <folder>, or the PATH);\n"
                 "otherwise, or with --no-ffmpeg, only WAV, AIFF, FLAC, Ogg and MP3 are read.\n"
                 "--stream <n> selects the audio stream of the file (0 = first).\n";
}

/// Value of "--name=value" or "--name value"; records the index of a
/// separate value so it is not taken as a file name.
juce::String optionValue(const juce::ArgumentList& args, const juce::String& name, juce::Array<int>& consumed)
{
    auto value = args.getValueForOption(name);
    if (value.isEmpty()) {
        const int optionIndex = args.indexOfOption(name);
        if (optionIndex >= 0 && optionIndex + 1 < args.size()) {
            consumed.add(optionIndex + 1);
            value = args[optionIndex + 1].text;
        }
    }
    return value;
}

} // namespace

int main(int argc, char* argv[])
{
    const juce::ArgumentList args(argc, argv);

    if (args.containsOption("--help|-h") || args.size() == 0) {
        printUsage();
        return args.size() == 0 ? 2 : 0;
    }

    if (args.containsOption("--list-standards")) {
        for (const auto& s : loudness::builtInStandards())
            std::cout << s.id << "\t" << s.name << "\t" << s.targetLufs << " LUFS\n";
        return 0;
    }

    juce::Array<int> consumed; // indices of option values
    const loudness::LoudnessStandard* standard = nullptr;
    if (args.containsOption("--standard")) {
        const auto id = optionValue(args, "--standard", consumed);
        standard = loudness::findStandard(id.toStdString());
        if (standard == nullptr) {
            std::cerr << "Unknown standard '" << id << "'. Use --list-standards.\n";
            return 2;
        }
    }
    const bool json = args.containsOption("--json");

    int streamIndex = 0;
    if (args.containsOption("--stream"))
        streamIndex = juce::jmax(0, optionValue(args, "--stream", consumed).getIntValue());

    juce::File ffmpegFolder;
    if (args.containsOption("--ffmpeg"))
        ffmpegFolder = juce::File::getCurrentWorkingDirectory().getChildFile(optionValue(args, "--ffmpeg", consumed).unquoted());
    if (args.containsOption("--adm-layout")) {
        const auto id = optionValue(args, "--adm-layout", consumed);
        bool known = false;
        for (const auto& l : lm::media::admLayouts())
            known = known || id == l.id;
        if (!known) {
            std::cerr << "Unknown ADM layout '" << id << "'. Use one of:";
            for (const auto& l : lm::media::admLayouts())
                std::cerr << " " << l.id << " (" << l.label << ")";
            std::cerr << "\n";
            return 2;
        }
        lm::media::setAdmRenderLayout(id);
    }

    // --no-ffmpeg: built-in decoders only (WAV, AIFF, FLAC, Ogg, MP3).
    const auto tools = args.containsOption("--no-ffmpeg") ? lm::ffmpeg::Tools{} : lm::ffmpeg::locate(ffmpegFolder);

    int exitCode = 0;
    juce::StringArray jsonItems;

    for (int index = 0; index < args.size(); ++index) {
        const auto& arg = args[index];
        if (arg.isOption() || consumed.contains(index))
            continue;

        const juce::File file = juce::File::getCurrentWorkingDirectory().getChildFile(arg.text.unquoted());
        if (!file.existsAsFile()) {
            std::cerr << "File not found: " << arg.text << "\n";
            exitCode = 2;
            continue;
        }

        const auto result = lm::media::analyse(file, tools, streamIndex);
        const auto& r = result.readings;
        const double tp = loudness::linearToDb(r.truePeakMax);
        const double sp = loudness::linearToDb(r.samplePeakMax);
        loudness::ComplianceReport report;
        if (standard != nullptr && result.ok)
            report = loudness::evaluate(r, *standard);

        if (!result.ok)
            exitCode = 2;
        else if (report.overall == loudness::Verdict::Fail && exitCode == 0)
            exitCode = 1;

        if (json) {
            juce::DynamicObject::Ptr o = new juce::DynamicObject();
            o->setProperty("file", result.fileName);
            o->setProperty("ok", result.ok);
            if (!result.ok) {
                o->setProperty("error", result.error);
            } else {
                o->setProperty("decoder", result.decoder);
                o->setProperty("container", result.container);
                o->setProperty("codec", result.codec);
                o->setProperty("hasVideo", result.hasVideo);
                o->setProperty("audioStream", result.audioStream);
                o->setProperty("audioStreams", result.audioStreamCount);
                o->setProperty("sampleRate", result.sampleRate);
                o->setProperty("channels", result.numChannels);
                o->setProperty("layout", result.layoutName);
                o->setProperty("durationSeconds", result.durationSeconds);
                auto put = [&](const char* key, double v) {
                    o->setProperty(key, std::isfinite(v) ? juce::var(std::round(v * 100.0) / 100.0) : juce::var());
                };
                put("integratedLufs", r.integratedLufs);
                put("loudnessRangeLu", r.loudnessRangeLu);
                put("truePeakDbtp", tp);
                put("samplePeakDbfs", sp);
                put("maxMomentaryLufs", r.maxMomentaryLufs);
                put("maxShortTermLufs", r.maxShortTermLufs);
                if (standard != nullptr) {
                    juce::DynamicObject::Ptr c = new juce::DynamicObject();
                    c->setProperty("standard", juce::String(standard->id));
                    c->setProperty("overall", verdictName(report.overall));
                    c->setProperty("integrated", verdictName(report.integrated));
                    c->setProperty("truePeak", verdictName(report.truePeak));
                    c->setProperty("loudnessRange", verdictName(report.loudnessRange));
                    c->setProperty("maxShortTerm", verdictName(report.shortTerm));
                    c->setProperty("maxMomentary", verdictName(report.momentary));
                    o->setProperty("compliance", juce::var(c.get()));
                }
                if (!result.warnings.isEmpty()) {
                    juce::Array<juce::var> w;
                    for (const auto& text : result.warnings)
                        w.add(text);
                    o->setProperty("warnings", w);
                }
            }
            jsonItems.add(juce::JSON::toString(juce::var(o.get()), true));
        } else {
            std::cout << result.fileName << "\n";
            if (!result.ok) {
                std::cout << "  error: " << result.error << "\n\n";
                continue;
            }
            std::cout << "  " << result.container << " / " << result.codec << " (" << result.decoder << "), " << juce::String(result.sampleRate, 0) << " Hz, "
                      << result.layoutName << " (" << result.numChannels << " ch), "
                      << juce::String(result.durationSeconds, 2) << " s\n"
                      << "  Integrated      " << num(r.integratedLufs) << " LUFS\n"
                      << "  Loudness range  " << num(r.loudnessRangeLu) << " LU\n"
                      << "  True peak       " << num(tp) << " dBTP\n"
                      << "  Sample peak     " << num(sp) << " dBFS\n"
                      << "  Max momentary   " << num(r.maxMomentaryLufs) << " LUFS\n"
                      << "  Max short-term  " << num(r.maxShortTermLufs) << " LUFS\n";
            if (standard != nullptr)
                std::cout << "  " << standard->name << ": " << verdictName(report.overall) << " (integrated "
                          << verdictName(report.integrated) << ", true peak " << verdictName(report.truePeak)
                          << ", LRA " << verdictName(report.loudnessRange) << ")\n";
            for (const auto& w : result.warnings)
                std::cout << "  warning: " << w << "\n";
            std::cout << "\n";
        }
    }

    if (json)
        std::cout << "[" << jsonItems.joinIntoString(",\n") << "]\n";
    return exitCode;
}
