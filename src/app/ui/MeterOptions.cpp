// SPDX-License-Identifier: AGPL-3.0-or-later
#include "MeterOptions.h"

#include "../AppSettings.h"
#include "Theme.h"

#include <cmath>

namespace lm::ui {

using namespace theme::colours;

namespace {
constexpr std::array<const char*, kReadoutIdCount> kReadoutKeys{
    "none", "program", "tpmax", "loudmax", "lra", "plr", "short", "momentary", "sliding", "downmix", "gain", "overs"};

namespace keys {
constexpr const char* unit = "opt.unit";
constexpr const char* radarResolution = "opt.radarResolution";
constexpr const char* momentaryRange = "opt.momentaryRange";
constexpr const char* loudnessMax = "opt.loudnessMax";
constexpr const char* slots = "opt.readouts";
constexpr const char* peakAlert = "opt.peakAlert";
constexpr const char* peakAlertDb = "opt.peakAlertDbtp";
constexpr const char* peakAlertHold = "opt.peakAlertHold";
constexpr const char* peakHold = "opt.peakHold";
constexpr const char* stLimits = "opt.shortTermLimits";
constexpr const char* dmxCentre = "opt.downmixCentre";
constexpr const char* dmxSurround = "opt.downmixSurround";
constexpr const char* dmxMono = "opt.downmixMono";
constexpr const char* specBands = "opt.spectrumBands";
constexpr const char* specBallistics = "opt.spectrumBallistics";
constexpr const char* specAutoTop = "opt.spectrumAutoTop";
constexpr const char* specTop = "opt.spectrumTop";
constexpr const char* specRange = "opt.spectrumRange";
constexpr const char* specHold = "opt.spectrumPeakHold";
constexpr const char* vecAuto = "opt.vectorscopeAutoGain";
constexpr const char* vecScale = "opt.vectorscopeScale";
constexpr const char* filmOrder = "opt.filmChannelOrder";
constexpr const char* logInterval = "opt.logInterval";
constexpr const char* logFolder = "opt.logFolder";
constexpr const char* maxAnalyses = "opt.maxAnalyses";
constexpr const char* trayIcon = "opt.trayIcon";
constexpr const char* closeToTray = "opt.closeToTray";
} // namespace keys

MeterOptions load()
{
    const juce::SharedResourcePointer<AppSettings> s;
    MeterOptions o;
    o.unit = static_cast<LoudnessUnit>(juce::jlimit(0, 2, static_cast<int>(s->getDouble(keys::unit, 0.0))));
    o.radarResolutionLu = juce::jlimit(3.0, 12.0, s->getDouble(keys::radarResolution, 6.0));
    o.momentaryRangeLu = s->getDouble(keys::momentaryRange, 18.0) < 13.5 ? 9.0 : 18.0;
    o.loudnessMaxMomentary = s->getString(keys::loudnessMax, "S") == "M";
    const auto saved = juce::StringArray::fromTokens(s->getString(keys::slots), ",", "");
    if (saved.size() == kReadoutSlots) {
        for (int i = 0; i < kReadoutSlots; ++i) {
            for (int k = 0; k < kReadoutIdCount; ++k)
                if (saved[i].trim() == kReadoutKeys[static_cast<size_t>(k)])
                    o.slots[static_cast<size_t>(i)] = static_cast<ReadoutId>(k);
        }
    }
    const auto alert = s->getString(keys::peakAlert, "standard");
    o.peakAlert = alert == "off" ? PeakAlertMode::Off : (alert == "level" ? PeakAlertMode::Level : PeakAlertMode::Standard);
    o.peakAlertDbtp = juce::jlimit(-12.0, 0.0, s->getDouble(keys::peakAlertDb, -1.0));
    o.peakAlertHoldSeconds = s->getDouble(keys::peakAlertHold, 2.0);
    o.peakHoldSeconds = s->getDouble(keys::peakHold, 2.0);
    o.showShortTermLimits = s->getDouble(keys::stLimits, 1.0) > 0.5;
    o.downmix.centreDb = juce::jlimit(-12.0, 0.0, s->getDouble(keys::dmxCentre, -3.0));
    o.downmix.surroundDb = juce::jlimit(-12.0, 0.0, s->getDouble(keys::dmxSurround, -3.0));
    o.downmix.monoCompensated = s->getDouble(keys::dmxMono, 1.0) > 0.5;
    o.spectrumBands = s->getDouble(keys::specBands, 31.0) < 20.0 ? 10 : 31;
    o.spectrumBallistics = juce::jlimit(0, 2, static_cast<int>(s->getDouble(keys::specBallistics, 1.0)));
    o.spectrumAutoTop = s->getDouble(keys::specAutoTop, 0.0) > 0.5;
    o.spectrumTopDb = juce::jlimit(-24.0, 0.0, s->getDouble(keys::specTop, 0.0));
    o.spectrumRangeDb = juce::jlimit(48.0, 96.0, s->getDouble(keys::specRange, 84.0));
    o.spectrumPeakHold = s->getDouble(keys::specHold, 1.0) > 0.5;
    o.vectorscopeAutoGain = juce::jlimit(0, 2, static_cast<int>(s->getDouble(keys::vecAuto, 2.0)));
    o.vectorscopeScaleDb = juce::jlimit(-24.0, 0.0, s->getDouble(keys::vecScale, 0.0));
    o.filmChannelOrder = s->getDouble(keys::filmOrder, 0.0) > 0.5;
    o.logIntervalSeconds = juce::jlimit(0.1, 10.0, s->getDouble(keys::logInterval, 1.0));
    o.logFolder = s->getString(keys::logFolder);
    o.maxAnalyses = juce::jlimit(1, 8, static_cast<int>(s->getDouble(keys::maxAnalyses, 2.0)));
    o.trayIcon = s->getDouble(keys::trayIcon, 0.0) > 0.5;
    o.closeToTray = s->getDouble(keys::closeToTray, 0.0) > 0.5;
    return o;
}

MeterOptions& current()
{
    static MeterOptions options = load();
    return options;
}

int& generation()
{
    static int g = 0;
    return g;
}

std::optional<double> optionalFrom(const juce::String& text)
{
    if (text.trim().isEmpty())
        return std::nullopt;
    return text.getDoubleValue();
}

juce::String textFrom(const std::optional<double>& v) { return v ? juce::String(*v, 1) : juce::String(); }

juce::Colour markerFor(loudness::Verdict v)
{
    return v == loudness::Verdict::NotAvailable ? juce::Colours::transparentBlack : theme::verdictColour(v);
}
} // namespace

const MeterOptions& meterOptions() { return current(); }

void setMeterOptions(const MeterOptions& o)
{
    current() = o;
    ++generation();
    const juce::SharedResourcePointer<AppSettings> s;
    s->set(keys::unit, static_cast<int>(o.unit));
    s->set(keys::radarResolution, o.radarResolutionLu);
    s->set(keys::momentaryRange, o.momentaryRangeLu);
    s->set(keys::loudnessMax, o.loudnessMaxMomentary ? "M" : "S");
    juce::StringArray slots;
    for (auto id : o.slots)
        slots.add(kReadoutKeys[static_cast<size_t>(id)]);
    s->set(keys::slots, slots.joinIntoString(","));
    s->set(keys::peakAlert, o.peakAlert == PeakAlertMode::Off     ? "off"
                            : o.peakAlert == PeakAlertMode::Level ? "level"
                                                                  : "standard");
    s->set(keys::peakAlertDb, o.peakAlertDbtp);
    s->set(keys::peakAlertHold, o.peakAlertHoldSeconds);
    s->set(keys::peakHold, o.peakHoldSeconds);
    s->set(keys::stLimits, o.showShortTermLimits ? 1 : 0);
    s->set(keys::dmxCentre, o.downmix.centreDb);
    s->set(keys::dmxSurround, o.downmix.surroundDb);
    s->set(keys::dmxMono, o.downmix.monoCompensated ? 1 : 0);
    s->set(keys::specBands, o.spectrumBands);
    s->set(keys::specBallistics, o.spectrumBallistics);
    s->set(keys::specAutoTop, o.spectrumAutoTop ? 1 : 0);
    s->set(keys::specTop, o.spectrumTopDb);
    s->set(keys::specRange, o.spectrumRangeDb);
    s->set(keys::specHold, o.spectrumPeakHold ? 1 : 0);
    s->set(keys::vecAuto, o.vectorscopeAutoGain);
    s->set(keys::vecScale, o.vectorscopeScaleDb);
    s->set(keys::filmOrder, o.filmChannelOrder ? 1 : 0);
    s->set(keys::logInterval, o.logIntervalSeconds);
    s->set(keys::logFolder, o.logFolder);
    s->set(keys::maxAnalyses, o.maxAnalyses);
    s->set(keys::trayIcon, o.trayIcon ? 1 : 0);
    s->set(keys::closeToTray, o.closeToTray ? 1 : 0);
#if JUCE_WINDOWS
    // A chosen log folder is also noted in the registry: the uninstaller reads it
    // to offer removing the logs written there (and only those files).
    const juce::String key = "HKEY_CURRENT_USER\\Software\\" LM_PRODUCT_NAME "\\LogFolder";
    if (o.logFolder.isEmpty()) {
        if (juce::WindowsRegistry::valueExists(key))
            juce::WindowsRegistry::deleteValue(key);
    } else if (juce::WindowsRegistry::getValue(key) != o.logFolder) {
        juce::WindowsRegistry::setValue(key, o.logFolder);
    }
#endif
}

int meterOptionsGeneration() { return generation(); }

// ---- Units -------------------------------------------------------------------

juce::String loudnessUnitName()
{
    switch (meterOptions().unit) {
    case LoudnessUnit::Lkfs: return "LKFS";
    case LoudnessUnit::Relative: return "LU";
    case LoudnessUnit::Lufs: break;
    }
    return "LUFS";
}

double displayLoudness(double lufs, double target)
{
    return meterOptions().unit == LoudnessUnit::Relative ? lufs - target : lufs;
}

juce::String formatSigned(double value, int decimals)
{
    if (!std::isfinite(value) || value < -99.9)
        return theme::formatLevel(loudness::Readings::kNaN);
    const auto text = juce::String(value, decimals);
    return value > 0.0 && text != juce::String(0.0, decimals) ? "+" + text : text;
}

juce::String scaleLabel(double lufs, double target)
{
    const int v = juce::roundToInt(displayLoudness(lufs, target));
    return meterOptions().unit == LoudnessUnit::Relative && v > 0 ? "+" + juce::String(v) : juce::String(v);
}

juce::String formatLoudness(double lufs, double target, int decimals)
{
    if (!std::isfinite(lufs) || lufs < -99.9)
        return theme::formatLevel(loudness::Readings::kNaN);
    if (meterOptions().unit == LoudnessUnit::Relative)
        return formatSigned(lufs - target, decimals);
    return theme::formatLevel(lufs, decimals);
}

// ---- Standards ---------------------------------------------------------------

namespace custom {
constexpr const char* target = "custom.target";
constexpr const char* above = "custom.toleranceAbove";
constexpr const char* below = "custom.toleranceBelow";
constexpr const char* truePeak = "custom.truePeak";
constexpr const char* lra = "custom.loudnessRange";
constexpr const char* stMax = "custom.shortTermMax";
constexpr const char* stMin = "custom.shortTermMin";
constexpr const char* mMax = "custom.momentaryMax";
} // namespace custom

loudness::LoudnessStandard customStandard()
{
    const juce::SharedResourcePointer<AppSettings> s;
    loudness::LoudnessStandard st;
    st.id = kCustomStandardId;
    st.name = TRANS("Custom").toStdString();
    st.category = loudness::StandardCategory::Custom;
    st.targetLufs = juce::jlimit(-60.0, 0.0, s->getDouble(custom::target, -23.0));
    st.toleranceAboveLu = juce::jlimit(0.0, 10.0, s->getDouble(custom::above, 1.0));
    st.toleranceBelowLu = juce::jlimit(0.0, 10.0, s->getDouble(custom::below, 1.0));
    st.maxTruePeakDbtp = optionalFrom(s->getString(custom::truePeak, "-1.0"));
    st.maxLoudnessRangeLu = optionalFrom(s->getString(custom::lra, ""));
    st.maxShortTermLufs = optionalFrom(s->getString(custom::stMax, ""));
    st.minShortTermLufs = optionalFrom(s->getString(custom::stMin, ""));
    st.maxMomentaryLufs = optionalFrom(s->getString(custom::mMax, ""));
    st.reference = TRANS("Values defined by the user in Settings").toStdString();
    return st;
}

void setCustomStandard(const loudness::LoudnessStandard& st)
{
    const juce::SharedResourcePointer<AppSettings> s;
    s->set(custom::target, st.targetLufs);
    s->set(custom::above, st.toleranceAboveLu);
    s->set(custom::below, st.toleranceBelowLu);
    s->set(custom::truePeak, textFrom(st.maxTruePeakDbtp));
    s->set(custom::lra, textFrom(st.maxLoudnessRangeLu));
    s->set(custom::stMax, textFrom(st.maxShortTermLufs));
    s->set(custom::stMin, textFrom(st.minShortTermLufs));
    s->set(custom::mMax, textFrom(st.maxMomentaryLufs));
    ++generation();
}

juce::var standardToVar(const loudness::LoudnessStandard& s)
{
    auto* o = new juce::DynamicObject();
    o->setProperty("name", juce::String::fromUTF8(s.name.c_str()));
    o->setProperty("target", s.targetLufs);
    o->setProperty("toleranceAbove", s.toleranceAboveLu);
    o->setProperty("toleranceBelow", s.toleranceBelowLu);
    auto opt = [o](const char* key, const std::optional<double>& v) {
        if (v)
            o->setProperty(key, *v);
    };
    opt("maxTruePeak", s.maxTruePeakDbtp);
    opt("maxLoudnessRange", s.maxLoudnessRangeLu);
    opt("maxShortTerm", s.maxShortTermLufs);
    opt("minShortTerm", s.minShortTermLufs);
    opt("maxMomentary", s.maxMomentaryLufs);
    return juce::var(o);
}

std::optional<loudness::LoudnessStandard> standardFromVar(const juce::var& v)
{
    const auto name = v.getProperty("name", {}).toString().trim();
    if (!v.isObject() || name.isEmpty() || !v.hasProperty("target"))
        return std::nullopt;
    loudness::LoudnessStandard s;
    s.name = name.toStdString();
    s.id = (juce::String(kUserStandardPrefix) + name).toStdString();
    s.category = loudness::StandardCategory::Custom;
    s.targetLufs = juce::jlimit(-60.0, 0.0, static_cast<double>(v.getProperty("target", -23.0)));
    s.toleranceAboveLu = juce::jlimit(0.0, 10.0, static_cast<double>(v.getProperty("toleranceAbove", 1.0)));
    s.toleranceBelowLu = juce::jlimit(0.0, 10.0, static_cast<double>(v.getProperty("toleranceBelow", 1.0)));
    auto opt = [&v](const char* key) -> std::optional<double> {
        if (!v.hasProperty(key))
            return std::nullopt;
        return static_cast<double>(v.getProperty(key, 0.0));
    };
    s.maxTruePeakDbtp = opt("maxTruePeak");
    s.maxLoudnessRangeLu = opt("maxLoudnessRange");
    s.maxShortTermLufs = opt("maxShortTerm");
    s.minShortTermLufs = opt("minShortTerm");
    s.maxMomentaryLufs = opt("maxMomentary");
    s.reference = TRANS("Values defined by the user in Settings").toStdString();
    return s;
}

std::vector<loudness::LoudnessStandard> userStandards()
{
    const juce::SharedResourcePointer<AppSettings> settings;
    std::vector<loudness::LoudnessStandard> out;
    const auto parsed = juce::JSON::parse(settings->getString("userStandards", "[]"));
    if (const auto* list = parsed.getArray())
        for (const auto& v : *list)
            if (auto s = standardFromVar(v))
                out.push_back(std::move(*s));
    return out;
}

void setUserStandards(const std::vector<loudness::LoudnessStandard>& standards)
{
    juce::Array<juce::var> list;
    for (const auto& s : standards)
        list.add(standardToVar(s));
    const juce::SharedResourcePointer<AppSettings> settings;
    settings->set("userStandards", juce::JSON::toString(juce::var(list), true));
    ++generation();
}

loudness::LoudnessStandard resolveStandard(const juce::String& id)
{
    if (id == kCustomStandardId)
        return customStandard();
    if (id.startsWith(kUserStandardPrefix))
        for (const auto& s : userStandards())
            if (juce::String(s.id) == id)
                return s;
    if (const auto* s = loudness::findStandard(id.toStdString()))
        return *s;
    return *loudness::findStandard("ebu-r128");
}

std::optional<double> peakAlertLevel(const loudness::LoudnessStandard& standard)
{
    switch (meterOptions().peakAlert) {
    case PeakAlertMode::Off: return std::nullopt;
    case PeakAlertMode::Level: return meterOptions().peakAlertDbtp;
    case PeakAlertMode::Standard: break;
    }
    return standard.maxTruePeakDbtp;
}

// ---- Overs / unders -------------------------------------------------------------

void LimitCounter::add(double st, const loudness::LoudnessStandard& standard)
{
    if (!std::isfinite(st))
        return;
    constexpr double kRearm = 0.5;
    if (standard.maxShortTermLufs) {
        if (!above_ && st > *standard.maxShortTermLufs) {
            above_ = true;
            ++overs_;
        } else if (above_ && st < *standard.maxShortTermLufs - kRearm) {
            above_ = false;
        }
    }
    if (standard.minShortTermLufs) {
        if (!below_ && st < *standard.minShortTermLufs) {
            below_ = true;
            ++unders_;
        } else if (below_ && st > *standard.minShortTermLufs + kRearm) {
            below_ = false;
        }
    }
}

// ---- Readouts -------------------------------------------------------------------

juce::String readoutName(ReadoutId id)
{
    switch (id) {
    case ReadoutId::None: return TRANS("(empty)");
    case ReadoutId::Program: return TRANS("Program loudness");
    case ReadoutId::TruePeakMax: return TRANS("True-peak max");
    case ReadoutId::LoudnessMax: return TRANS("Loudness max");
    case ReadoutId::LoudnessRange: return TRANS("Loudness range");
    case ReadoutId::PeakToLoudness: return TRANS("Peak to loudness");
    case ReadoutId::ShortTerm: return TRANS("Short-term (3 s)");
    case ReadoutId::Momentary: return TRANS("Momentary (400 ms)");
    case ReadoutId::Sliding: return TRANS("Sliding loudness (10 s)");
    case ReadoutId::Downmix: return TRANS("Downmix deviation");
    case ReadoutId::SuggestedGain: return TRANS("Gain to target");
    case ReadoutId::OversUnders: return TRANS("Overs / unders");
    }
    return {};
}

std::vector<ReadoutColumn::Row> buildReadouts(const ReadoutValues& v, const loudness::LoudnessStandard& standard)
{
    const auto& o = meterOptions();
    const auto unit = loudnessUnitName();
    const double target = standard.targetLufs;
    const auto none = juce::Colours::transparentBlack;

    loudness::Readings r;
    r.integratedLufs = v.integrated;
    r.loudnessRangeLu = v.loudnessRange;
    r.maxShortTermLufs = v.maxShortTerm;
    r.maxMomentaryLufs = v.maxMomentary;
    r.truePeakMax = std::isfinite(v.truePeakDb) ? static_cast<float>(std::pow(10.0, v.truePeakDb / 20.0)) : 0.0f;
    r.step = std::isfinite(v.truePeakDb) ? 1 : 0;
    const auto report = loudness::evaluate(r, standard);
    const double plr = std::isfinite(v.truePeakDb) && std::isfinite(v.integrated) ? v.truePeakDb - v.integrated
                                                                                 : loudness::Readings::kNaN;
    const auto nowColour = v.atCursor ? momentary : value;

    std::vector<ReadoutColumn::Row> rows;
    for (auto id : o.slots) {
        switch (id) {
        case ReadoutId::None: break;
        case ReadoutId::Program:
            rows.push_back({readoutName(id), formatLoudness(v.integrated, target), unit, value, markerFor(report.integrated)});
            break;
        case ReadoutId::TruePeakMax:
            rows.push_back({readoutName(id), theme::formatLevel(v.truePeakDb), "dBTP", value, markerFor(report.truePeak)});
            break;
        case ReadoutId::LoudnessMax:
            if (o.loudnessMaxMomentary)
                rows.push_back({TRANS("Loudness max (M)"), formatLoudness(v.maxMomentary, target), unit, value,
                                markerFor(report.momentary)});
            else
                rows.push_back({TRANS("Loudness max (S)"), formatLoudness(v.maxShortTerm, target), unit, value,
                                markerFor(report.shortTerm)});
            break;
        case ReadoutId::LoudnessRange:
            rows.push_back({readoutName(id), theme::formatLevel(v.loudnessRange), "LU", value, markerFor(report.loudnessRange)});
            break;
        case ReadoutId::PeakToLoudness:
            rows.push_back({readoutName(id), theme::formatLevel(plr), "LU", value, none});
            break;
        case ReadoutId::ShortTerm:
            rows.push_back({v.wholeFile ? TRANS("Short-term max") : (v.atCursor ? TRANS("Short-term at the cursor") : readoutName(id)),
                            formatLoudness(v.shortTerm, target), unit, nowColour, none});
            break;
        case ReadoutId::Momentary:
            rows.push_back({v.wholeFile ? TRANS("Momentary max") : readoutName(id), formatLoudness(v.momentary, target), unit,
                            nowColour, none});
            break;
        case ReadoutId::Sliding:
            rows.push_back({v.wholeFile ? TRANS("Sliding loudness max (10 s)") : readoutName(id),
                            formatLoudness(v.sliding, target), unit, nowColour, none});
            break;
        case ReadoutId::Downmix: {
            const auto c = std::isfinite(v.downmixLu) && std::abs(v.downmixLu) > 3.0 ? warning : nowColour;
            auto caption = v.wholeFile ? TRANS("Downmix deviation (programme)") : readoutName(id);
            if (!o.downmix.monoCompensated)
                caption << " - " << TRANS("sum");
            rows.push_back({caption, formatSigned(v.downmixLu), "LU", c, none});
            break;
        }
        case ReadoutId::SuggestedGain:
            rows.push_back({readoutName(id),
                            formatSigned(std::isfinite(v.integrated) ? target - v.integrated : loudness::Readings::kNaN),
                            "dB", value, none});
            break;
        case ReadoutId::OversUnders: {
            const bool counted = v.overs >= 0 && (standard.maxShortTermLufs || standard.minShortTermLufs);
            juce::String counts = theme::formatLevel(loudness::Readings::kNaN);
            if (counted)
                counts = (standard.maxShortTermLufs ? juce::String(v.overs) : juce::String("-")) + " / " +
                       (standard.minShortTermLufs ? juce::String(v.unders) : juce::String("-"));
            const auto c = counted && (v.overs > 0 || v.unders > 0) ? warning : value;
            rows.push_back({readoutName(id), counts, {}, c, none});
            break;
        }
        }
    }
    if (rows.empty())
        rows.push_back({readoutName(ReadoutId::Program), formatLoudness(v.integrated, target), unit, value,
                        markerFor(report.integrated)});
    return rows;
}

juce::String standardName(const loudness::LoudnessStandard& s)
{
    const auto name = juce::String::fromUTF8(s.name.c_str());
    return s.id.rfind(kUserStandardPrefix, 0) == 0 ? name : juce::translate(name);
}

juce::String standardReference(const loudness::LoudnessStandard& s)
{
    return juce::translate(juce::String::fromUTF8(s.reference.c_str()));
}

juce::String layoutDisplayName(const juce::String& name)
{
    if (name.equalsIgnoreCase("stereo"))
        return TRANS("Stereo");
    if (name.equalsIgnoreCase("mono"))
        return TRANS("Mono");
    return name;
}

} // namespace lm::ui
