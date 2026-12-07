// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Reports.h"

#include "ui/MeterOptions.h"

#include <cmath>

namespace lm::report {

namespace {

/// Number with '.' decimals; empty when not available.
juce::String num(double v, int decimals = 1)
{
    if (!std::isfinite(v) || v < -200.0)
        return {};
    const double scale = std::pow(10.0, decimals);
    const double rounded = std::round(v * scale) / scale;
    return juce::String(rounded == 0.0 ? 0.0 : rounded, decimals); // no "-0.0"
}

juce::String dbtp(float linear)
{
    return linear > 0.0f ? num(loudness::linearToDb(linear)) : juce::String();
}

juce::String html(const juce::String& s)
{
    return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;").replace("\"", "&quot;");
}

juce::String shown(double v, const juce::String& unit, int decimals = 1)
{
    const auto t = num(v, decimals);
    return t.isEmpty() ? juce::String(juce::CharPointer_UTF8("\xe2\x80\x94")) : t + " " + unit;
}

juce::String verdictText(loudness::Verdict v)
{
    switch (v) {
    case loudness::Verdict::Pass: return TRANS("Pass");
    case loudness::Verdict::Warning: return TRANS("Near limit");
    case loudness::Verdict::Fail: return TRANS("Fail");
    case loudness::Verdict::NotAvailable: break;
    }
    return juce::String(juce::CharPointer_UTF8("\xe2\x80\x94"));
}

juce::String verdictClass(loudness::Verdict v)
{
    switch (v) {
    case loudness::Verdict::Pass: return "pass";
    case loudness::Verdict::Warning: return "warn";
    case loudness::Verdict::Fail: return "fail";
    case loudness::Verdict::NotAvailable: break;
    }
    return "na";
}

bool writeText(const juce::File& file, const juce::String& text)
{
    file.getParentDirectory().createDirectory();
    return file.replaceWithText(text, false, false, "\n");
}

/// Loudness graph (short-term, momentary, target, tolerance, limits) as SVG.
juce::String graphSvg(const media::AnalysisResult& r, const loudness::LoudnessStandard& s)
{
    constexpr double kW = 960.0, kH = 260.0, kLeft = 44.0, kBottom = 22.0;
    constexpr double kMinRel = -36.0, kMaxRel = 12.0;
    const double plotW = kW - kLeft - 8.0, plotH = kH - kBottom - 8.0;
    const double duration = std::max({r.durationSeconds, r.steps.size() / 10.0, 0.1});
    auto x = [&](double t) { return kLeft + t / duration * plotW; };
    auto y = [&](double lufs) {
        const double rel = juce::jlimit(kMinRel, kMaxRel, std::isfinite(lufs) ? lufs - s.targetLufs : kMinRel);
        return 8.0 + (kMaxRel - rel) / (kMaxRel - kMinRel) * plotH;
    };
    juce::String svg;
    svg << "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 " << kW << " " << kH << "' class='graph'>";
    svg << "<rect x='" << kLeft << "' y='8' width='" << plotW << "' height='" << plotH << "' fill='#f6f7f9' stroke='#c9ced6'/>";
    svg << "<rect x='" << kLeft << "' y='" << y(s.targetLufs + s.toleranceAboveLu) << "' width='" << plotW << "' height='"
        << (y(s.targetLufs - s.toleranceBelowLu) - y(s.targetLufs + s.toleranceAboveLu)) << "' fill='#22c55e' fill-opacity='0.15'/>";
    for (double rel = kMinRel; rel <= kMaxRel + 0.1; rel += 6.0) {
        const double yy = y(s.targetLufs + rel);
        svg << "<line x1='" << kLeft << "' x2='" << (kLeft + plotW) << "' y1='" << yy << "' y2='" << yy << "' stroke='"
            << (rel == 0.0 ? "#555" : "#dde1e6") << "' stroke-width='" << (rel == 0.0 ? 1.2 : 0.8) << "'/>";
        svg << "<text x='" << (kLeft - 6.0) << "' y='" << (yy + 4.0) << "' text-anchor='end'>"
            << juce::roundToInt(s.targetLufs + rel) << "</text>";
    }
    for (const auto& [limit, colour] : {std::pair{s.maxShortTermLufs, "#ef4444"}, std::pair{s.minShortTermLufs, "#2f6fd6"}}) {
        if (limit)
            svg << "<line x1='" << kLeft << "' x2='" << (kLeft + plotW) << "' y1='" << y(*limit) << "' y2='" << y(*limit)
                << "' stroke='" << colour << "' stroke-dasharray='6 4'/>";
    }
    for (int k = 0; k <= 6; ++k) {
        const double t = duration * k / 6.0;
        const auto total = static_cast<long long>(t);
        const auto label = juce::String::formatted("%02lld:%02lld:%02lld", total / 3600, (total / 60) % 60, total % 60);
        svg << "<text x='" << x(t) << "' y='" << (kH - 6.0) << "' text-anchor='" << (k == 0 ? "start" : (k == 6 ? "end" : "middle"))
            << "'>" << label << "</text>";
    }
    auto path = [&](bool shortTerm) {
        juce::String d;
        const size_t n = r.steps.size();
        const size_t stride = std::max<size_t>(1, n / 1600);
        bool started = false;
        for (size_t i = 0; i < n; i += stride) {
            float v = shortTerm ? r.steps[i].shortTermLufs : r.steps[i].momentaryLufs;
            for (size_t k = i + 1; k < std::min(n, i + stride); ++k)
                v = std::max(v, shortTerm ? r.steps[k].shortTermLufs : r.steps[k].momentaryLufs);
            if (!std::isfinite(v) || v - s.targetLufs < kMinRel) {
                started = false;
                continue;
            }
            d << (started ? " L" : " M") << juce::String(x(i / 10.0), 1) << "," << juce::String(y(v), 1);
            started = true;
        }
        return d;
    };
    svg << "<path d='" << path(false) << "' fill='none' stroke='#8fb8d8' stroke-width='0.8'/>";
    svg << "<path d='" << path(true) << "' fill='none' stroke='#d4a106' stroke-width='1.6'/>";
    if (std::isfinite(r.readings.integratedLufs))
        svg << "<line x1='" << kLeft << "' x2='" << (kLeft + plotW) << "' y1='" << y(r.readings.integratedLufs) << "' y2='"
            << y(r.readings.integratedLufs) << "' stroke='#111' stroke-dasharray='5 4'/>";
    svg << "</svg>";
    return svg;
}

} // namespace

juce::File defaultFolder()
{
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(LM_PRODUCT_NAME);
}

juce::File logFolder()
{
    const auto& chosen = ui::meterOptions().logFolder;
    if (chosen.isNotEmpty() && juce::File::isAbsolutePath(chosen))
        return juce::File(chosen);
    return defaultFolder().getChildFile("Logs");
}

bool writeStepsCsv(const juce::File& file, const media::Item& item, const loudness::LoudnessStandard& standard)
{
    const auto& r = item.result;
    juce::String out;
    out.preallocateBytes(r.steps.size() * 48 + 256);
    out << "# " << LM_PRODUCT_NAME << " " << LM_VERSION_STRING << ", file: " << item.file.getFileName()
        << ", standard: " << juce::String::fromUTF8(standard.name.c_str()) << " (" << num(standard.targetLufs) << " LUFS)\n";
    out << "time_s,momentary_lufs,short_term_lufs,sliding_10s_lufs,true_peak_dbtp,downmix_deviation_lu\n";
    for (size_t i = 0; i < r.steps.size(); ++i) {
        const auto& s = r.steps[i];
        out << juce::String((i + 1) / 10.0, 1) << "," << num(s.momentaryLufs) << ","
            << (i >= media::kFirstFullShortTermStep ? num(s.shortTermLufs) : juce::String()) << ","
            << (i + 1 >= 100 ? num(s.slidingLufs) : juce::String()) // 10 s window complete
            << "," << dbtp(s.peak) << "," << num(s.downmixLu) << "\n";
    }
    return writeText(file, out);
}

bool writeHtmlReport(const juce::File& file, const media::Item& item, const loudness::LoudnessStandard& standard)
{
    const auto& r = item.result;
    const auto& rd = r.readings;
    const auto report = loudness::evaluate(rd, standard);
    const double tp = rd.step > 0 ? loudness::linearToDb(rd.truePeakMax) : loudness::Readings::kNaN;
    ui::LimitCounter counter;
    for (size_t i = media::kFirstFullShortTermStep; i < r.steps.size(); ++i)
        counter.add(r.steps[i].shortTermLufs, standard);

    auto limitText = [](const std::optional<double>& v, const juce::String& unit) {
        return v ? num(*v) + " " + unit : juce::String(juce::CharPointer_UTF8("\xe2\x80\x94"));
    };
    auto row = [](const juce::String& name, const juce::String& value, const juce::String& limit, loudness::Verdict v,
                  bool hasVerdict = true) {
        juce::String s;
        s << "<tr><td>" << html(name) << "</td><td class='num'>" << html(value) << "</td><td class='num'>" << html(limit)
          << "</td><td class='" << (hasVerdict ? verdictClass(v) : juce::String("na")) << "'>"
          << (hasVerdict ? html(verdictText(v)) : juce::String()) << "</td></tr>\n";
        return s;
    };

    juce::String target;
    target << num(standard.targetLufs) << " LUFS (" << "-" << num(standard.toleranceBelowLu) << " / +"
           << num(standard.toleranceAboveLu) << " LU)";

    juce::String h;
    h << "<!DOCTYPE html>\n<html><head><meta charset='utf-8'><title>" << html(TRANS("Loudness report")) << " - "
      << html(item.file.getFileName()) << "</title>\n<style>\n"
      << "body{font-family:Inter,system-ui,sans-serif;color:#1d232b;margin:32px;max-width:1000px}"
      << "h1{font-size:22px;margin:0 0 4px}h2{font-size:16px;margin:24px 0 8px}"
      << ".meta{color:#5b6573;font-size:13px}table{border-collapse:collapse;width:100%;font-size:14px}"
      << "td,th{border-bottom:1px solid #e3e6ea;padding:6px 8px;text-align:left}th{color:#5b6573;font-weight:600}"
      << ".num{text-align:right;font-variant-numeric:tabular-nums}.pass{color:#15803d;font-weight:600}"
      << ".warn{color:#b45309;font-weight:600}.fail{color:#b91c1c;font-weight:600}.na{color:#8a94a3}"
      << ".overall{font-size:18px;margin:12px 0}.graph{width:100%;height:auto;font-size:11px;fill:#5b6573}"
      << ".legend span{display:inline-block;margin-right:16px;font-size:12px;color:#5b6573}"
      << "@media print{body{margin:12mm}}\n</style></head><body>\n";
    h << "<h1>" << html(TRANS("Loudness report")) << "</h1>\n";
    h << "<div class='meta'>" << html(item.file.getFullPathName()) << "<br>"
      << html(r.container + "  |  " + r.codec + "  |  " + juce::String(r.sampleRate / 1000.0, 1) + " kHz  |  " + r.layoutName +
              " (" + juce::String(r.numChannels) + " ch)  |  " +
              juce::String::formatted("%02d:%02d:%02d", static_cast<int>(r.durationSeconds) / 3600,
                                      (static_cast<int>(r.durationSeconds) / 60) % 60, static_cast<int>(r.durationSeconds) % 60))
      << "<br>" << html(TRANS("Measured with")) << " " << LM_PRODUCT_NAME << " " << LM_VERSION_STRING << " (ITU-R BS.1770-5, EBU Tech 3341 / 3342), "
      << html(juce::Time::getCurrentTime().formatted("%Y-%m-%d %H:%M")) << "</div>\n";

    h << "<h2>" << html(TRANS("Standard")) << ": " << html(ui::standardName(standard)) << "</h2>\n";
    h << "<div class='meta'>" << html(ui::standardReference(standard)) << "</div>\n";
    h << "<div class='overall'>" << html(TRANS("Result")) << ": <span class='" << verdictClass(report.overall) << "'>"
      << html(verdictText(report.overall)) << "</span></div>\n";

    h << "<table><tr><th>" << html(TRANS("Measurement")) << "</th><th class='num'>" << html(TRANS("Value")) << "</th><th class='num'>"
      << html(TRANS("Limit")) << "</th><th>" << html(TRANS("Verdict")) << "</th></tr>\n";
    h << row(TRANS("Program loudness"), shown(rd.integratedLufs, "LUFS"), target, report.integrated);
    h << row(TRANS("True-peak max"), shown(tp, "dBTP"), limitText(standard.maxTruePeakDbtp, "dBTP"), report.truePeak);
    h << row(TRANS("Loudness range"), shown(rd.loudnessRangeLu, "LU"), limitText(standard.maxLoudnessRangeLu, "LU"), report.loudnessRange);
    h << row(TRANS("Loudness max (S)"), shown(rd.maxShortTermLufs, "LUFS"), limitText(standard.maxShortTermLufs, "LUFS"), report.shortTerm);
    h << row(TRANS("Loudness max (M)"), shown(rd.maxMomentaryLufs, "LUFS"), limitText(standard.maxMomentaryLufs, "LUFS"), report.momentary);
    h << row(TRANS("Sliding loudness max (10 s)"), shown(rd.maxSlidingLufs, "LUFS"), {}, {}, false);
    h << row(TRANS("Peak to loudness"), shown(std::isfinite(tp) ? tp - rd.integratedLufs : loudness::Readings::kNaN, "LU"), {}, {}, false);
    h << row(TRANS("Gain to target"), shown(std::isfinite(rd.integratedLufs) ? standard.targetLufs - rd.integratedLufs
                                                                             : loudness::Readings::kNaN, "dB"), {}, {}, false);
    h << row(TRANS("Downmix deviation (programme)"), shown(rd.downmixProgramLu, "LU"), {}, {}, false);
    if (standard.maxShortTermLufs || standard.minShortTermLufs)
        h << row(TRANS("Overs / unders"),
                 (standard.maxShortTermLufs ? juce::String(counter.overs()) : juce::String("-")) + " / " +
                     (standard.minShortTermLufs ? juce::String(counter.unders()) : juce::String("-")),
                 limitText(standard.maxShortTermLufs, "LUFS") + " / " + limitText(standard.minShortTermLufs, "LUFS"), {}, false);
    h << "</table>\n";

    h << "<h2>" << html(TRANS("Loudness history")) << "</h2>\n" << graphSvg(r, standard) << "\n";
    h << "<div class='legend'><span style='color:#d4a106'>&#9644; " << html(TRANS("Short-term")) << "</span><span style='color:#8fb8d8'>&#9644; "
      << html(TRANS("Momentary")) << "</span><span>- - " << html(TRANS("Integrated")) << "</span><span style='color:#22c55e'>&#9632; "
      << html(TRANS("Tolerance")) << "</span></div>\n";
    if (!r.warnings.isEmpty())
        h << "<h2>" << html(TRANS("Notes")) << "</h2><div class='meta'>" << html(r.warnings.joinIntoString(" ")) << "</div>\n";
    h << "</body></html>\n";
    return writeText(file, h);
}

namespace {

/// JSON number ('.' decimals) or null when not available.
juce::String jnum(double v, int decimals = 1)
{
    const auto t = num(v, decimals);
    return t.isEmpty() ? juce::String("null") : t;
}

juce::String jopt(const std::optional<double>& v) { return v ? jnum(*v) : juce::String("null"); }

juce::String jstr(const juce::String& s) { return "\"" + juce::JSON::escapeString(s) + "\""; }

const char* verdictKey(loudness::Verdict v)
{
    switch (v) {
    case loudness::Verdict::Pass: return "\"pass\"";
    case loudness::Verdict::Warning: return "\"near_limit\"";
    case loudness::Verdict::Fail: return "\"fail\"";
    case loudness::Verdict::NotAvailable: break;
    }
    return "null";
}

} // namespace

bool writeJson(const juce::File& file, const media::Item& item, const loudness::LoudnessStandard& standard,
               bool includeSteps)
{
    const auto& r = item.result;
    const auto& rd = r.readings;
    const auto report = loudness::evaluate(rd, standard);
    const double tp = rd.step > 0 ? loudness::linearToDb(rd.truePeakMax) : loudness::Readings::kNaN;
    ui::LimitCounter counter;
    for (size_t i = media::kFirstFullShortTermStep; i < r.steps.size(); ++i)
        counter.add(r.steps[i].shortTermLufs, standard);

    juce::String j;
    j.preallocateBytes(256 * 1024 + (includeSteps ? r.steps.size() * 40 : 0));
    j << "{\n";
    j << "  \"format\": \"loudna-analysis\",\n  \"format_version\": 1,\n";
    j << "  \"generator\": " << jstr(juce::String(LM_PRODUCT_NAME) + " " + LM_VERSION_STRING) << ",\n";
    j << "  \"created\": " << jstr(juce::Time::getCurrentTime().toISO8601(true)) << ",\n";
    j << "  \"method\": \"ITU-R BS.1770-5, EBU Tech 3341 / 3342\",\n";

    j << "  \"file\": {\n";
    j << "    \"name\": " << jstr(item.file.getFileName()) << ",\n";
    j << "    \"path\": " << jstr(item.file.getFullPathName()) << ",\n";
    j << "    \"size_bytes\": " << item.file.getSize() << ",\n";
    j << "    \"container\": " << jstr(r.container) << ",\n";
    j << "    \"codec\": " << jstr(r.codec) << ",\n";
    j << "    \"audio_stream\": " << r.audioStream << ",\n";
    j << "    \"audio_stream_count\": " << r.audioStreamCount << ",\n";
    j << "    \"has_video\": " << (r.hasVideo ? "true" : "false") << ",\n";
    j << "    \"channels\": " << r.numChannels << ",\n";
    j << "    \"layout\": " << jstr(r.layoutName) << ",\n";
    j << "    \"sample_rate_hz\": " << jnum(r.sampleRate, 0) << ",\n";
    j << "    \"duration_s\": " << jnum(r.durationSeconds, 3) << "\n";
    j << "  },\n";

    j << "  \"standard\": {\n";
    j << "    \"id\": " << jstr(juce::String::fromUTF8(standard.id.c_str())) << ",\n";
    j << "    \"name\": " << jstr(ui::standardName(standard)) << ",\n";
    j << "    \"target_lufs\": " << jnum(standard.targetLufs) << ",\n";
    j << "    \"tolerance_above_lu\": " << jnum(standard.toleranceAboveLu) << ",\n";
    j << "    \"tolerance_below_lu\": " << jnum(standard.toleranceBelowLu) << ",\n";
    j << "    \"max_true_peak_dbtp\": " << jopt(standard.maxTruePeakDbtp) << ",\n";
    j << "    \"max_loudness_range_lu\": " << jopt(standard.maxLoudnessRangeLu) << ",\n";
    j << "    \"max_short_term_lufs\": " << jopt(standard.maxShortTermLufs) << ",\n";
    j << "    \"min_short_term_lufs\": " << jopt(standard.minShortTermLufs) << ",\n";
    j << "    \"max_momentary_lufs\": " << jopt(standard.maxMomentaryLufs) << ",\n";
    j << "    \"reference\": " << jstr(ui::standardReference(standard)) << "\n";
    j << "  },\n";

    j << "  \"readings\": {\n";
    j << "    \"integrated_lufs\": " << jnum(rd.integratedLufs) << ",\n";
    j << "    \"loudness_range_lu\": " << jnum(rd.loudnessRangeLu) << ",\n";
    j << "    \"true_peak_max_dbtp\": " << jnum(tp) << ",\n";
    j << "    \"short_term_max_lufs\": " << jnum(rd.maxShortTermLufs) << ",\n";
    j << "    \"momentary_max_lufs\": " << jnum(rd.maxMomentaryLufs) << ",\n";
    j << "    \"sliding_10s_max_lufs\": " << jnum(rd.maxSlidingLufs) << ",\n";
    j << "    \"peak_to_loudness_lu\": "
      << jnum(std::isfinite(tp) ? tp - rd.integratedLufs : loudness::Readings::kNaN) << ",\n";
    j << "    \"gain_to_target_db\": "
      << jnum(std::isfinite(rd.integratedLufs) ? standard.targetLufs - rd.integratedLufs : loudness::Readings::kNaN)
      << ",\n";
    j << "    \"downmix_deviation_lu\": " << jnum(rd.downmixProgramLu) << ",\n";
    j << "    \"overs\": " << (standard.maxShortTermLufs ? juce::String(counter.overs()) : juce::String("null")) << ",\n";
    j << "    \"unders\": " << (standard.minShortTermLufs ? juce::String(counter.unders()) : juce::String("null")) << "\n";
    j << "  },\n";

    j << "  \"compliance\": {\n";
    j << "    \"overall\": " << verdictKey(report.overall) << ",\n";
    j << "    \"integrated\": " << verdictKey(report.integrated) << ",\n";
    j << "    \"true_peak\": " << verdictKey(report.truePeak) << ",\n";
    j << "    \"loudness_range\": " << verdictKey(report.loudnessRange) << ",\n";
    j << "    \"short_term\": " << verdictKey(report.shortTerm) << ",\n";
    j << "    \"momentary\": " << verdictKey(report.momentary) << "\n";
    j << "  },\n";

    j << "  \"notes\": [";
    for (int i = 0; i < r.warnings.size(); ++i)
        j << (i > 0 ? ", " : "") << jstr(r.warnings[i]);
    j << "]";

    if (includeSteps) {
        // Columns, one value every 100 ms (null where the measurement window
        // is not complete yet or the signal is silent).
        auto column = [&](const char* name, auto value, bool last) {
            j << "    \"" << name << "\": [";
            for (size_t i = 0; i < r.steps.size(); ++i) {
                if (i > 0)
                    j << (i % 20 == 0 ? ",\n      " : ",");
                j << value(i);
            }
            j << "]" << (last ? "\n" : ",\n");
        };
        j << ",\n  \"steps\": {\n    \"interval_s\": 0.1,\n    \"count\": " << static_cast<int>(r.steps.size()) << ",\n";
        column("momentary_lufs", [&](size_t i) { return jnum(r.steps[i].momentaryLufs); }, false);
        column("short_term_lufs", [&](size_t i) {
            return i >= media::kFirstFullShortTermStep ? jnum(r.steps[i].shortTermLufs) : juce::String("null");
        }, false);
        column("sliding_10s_lufs", [&](size_t i) {
            return i + 1 >= 100 ? jnum(r.steps[i].slidingLufs) : juce::String("null");
        }, false);
        column("true_peak_dbtp", [&](size_t i) {
            const auto t = dbtp(r.steps[i].peak);
            return t.isEmpty() ? juce::String("null") : t;
        }, false);
        column("downmix_deviation_lu", [&](size_t i) { return jnum(r.steps[i].downmixLu); }, true);
        j << "  }";
    }
    j << "\n}\n";
    return writeText(file, j);
}

//==============================================================================
LiveLogger::~LiveLogger() { stop(); }

bool LiveLogger::start(const juce::File& folder, const juce::String& standardName, double intervalSeconds)
{
    stop();
    folder.createDirectory();
    file_ = folder.getChildFile("live-" + juce::Time::getCurrentTime().formatted("%Y%m%d-%H%M%S") + ".csv")
                .getNonexistentSibling();
    auto stream = std::make_unique<juce::FileOutputStream>(file_);
    if (!stream->openedOk())
        return false;
    interval_ = juce::jmax(0.1, intervalSeconds);
    nextRow_ = 0.0;
    rowsSinceFlush_ = 0;
    *stream << "# " << LM_PRODUCT_NAME << " " << LM_VERSION_STRING << ", standard: " << standardName << "\n"
            << "local_time,measured_s,momentary_lufs,short_term_lufs,integrated_lufs,loudness_range_lu,"
               "true_peak_max_dbtp,sliding_10s_lufs,downmix_deviation_lu,overs,unders\n";
    stream->flush();
    stream_ = std::move(stream);
    return true;
}

void LiveLogger::stop()
{
    if (stream_ != nullptr)
        stream_->flush();
    stream_ = nullptr;
}

void LiveLogger::measurementReset() { nextRow_ = 0.0; }

void LiveLogger::add(const loudness::Readings& r, int overs, int unders)
{
    if (stream_ == nullptr || r.step == 0)
        return;
    if (r.measuredSeconds + 1.0e-6 < nextRow_)
        return;
    nextRow_ = (std::floor(r.measuredSeconds / interval_ + 1.0e-6) + 1.0) * interval_;
    *stream_ << juce::Time::getCurrentTime().formatted("%Y-%m-%d %H:%M:%S") << "," << juce::String(r.measuredSeconds, 1) << ","
             << num(r.momentaryLufs) << "," << num(r.shortTermLufs) << "," << num(r.integratedLufs) << ","
             << num(r.loudnessRangeLu) << "," << dbtp(r.truePeakMax) << "," << num(r.slidingLufs) << ","
             << num(r.downmixShortTermLu) << "," << overs << "," << unders << "\n";
    if (++rowsSinceFlush_ >= 10) {
        stream_->flush();
        rowsSinceFlush_ = 0;
    }
}

} // namespace lm::report
