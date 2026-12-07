// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Views.h"

#include "MeterOptions.h"
#include "Theme.h"

#include <cmath>
#include <utility>

namespace lm::ui {

using namespace theme::colours;

namespace {

constexpr double kMinRel = -36.0; // graph range relative to the target
constexpr double kMaxRel = 12.0;

double nowMs() { return juce::Time::getMillisecondCounterHiRes(); }

/// Loudness scale on the left of a graph (every 6 LU, in the chosen unit).
void drawLoudnessScale(juce::Graphics& g, juce::Rectangle<float> scale, juce::Rectangle<float> plot,
                       const loudness::LoudnessStandard& standard, const std::function<float(double)>& yFor)
{
    g.setFont(theme::font(theme::type::caption));
    for (double rel = kMinRel; rel <= kMaxRel + 0.1; rel += 6.0) {
        const float y = yFor(standard.targetLufs + rel);
        g.setColour(rel == 0.0 ? juce::Colours::white.withAlpha(0.35f) : juce::Colours::white.withAlpha(0.07f));
        theme::drawTick(g, y, plot.getX(), plot.getRight());
        // Short tick in the scale column, joining the label to its grid line.
        g.setColour(rel == 0.0 ? text : textDim);
        theme::drawTick(g, y, scale.getRight() - 4.0f, plot.getX());
        const auto label = meterOptions().unit == LoudnessUnit::Relative
                               ? scaleLabel(standard.targetLufs + rel, standard.targetLufs)
                               : theme::formatLevel(standard.targetLufs + rel,
                                                    std::abs(standard.targetLufs - std::round(standard.targetLufs)) > 0.01 ? 1 : 0);
        theme::drawTickLabel(g, label, y, scale.getX(), scale.getRight() - 6.0f, juce::Justification::centredRight);
    }
}

/// Short-term upper (overs) and lower (unders) limits as dashed lines.
void drawLimitLines(juce::Graphics& g, juce::Rectangle<float> plot, const loudness::LoudnessStandard& standard,
                    const std::function<float(double)>& yFor)
{
    if (!meterOptions().showShortTermLimits)
        return;
    for (const auto& [limit, colour] : {std::pair{standard.maxShortTermLufs, bandOver}, std::pair{standard.minShortTermLufs, bandLow}}) {
        if (!limit || *limit - standard.targetLufs <= kMinRel || *limit - standard.targetLufs >= kMaxRel)
            continue;
        juce::Path line, dashed;
        line.startNewSubPath(plot.getX(), yFor(*limit));
        line.lineTo(plot.getRight(), yFor(*limit));
        const float dashes[] = {theme::px(5.0f), theme::px(4.0f)};
        juce::PathStrokeType(1.2f).createDashedStroke(dashed, line, dashes, 2);
        g.setColour(colour.withAlpha(0.85f));
        g.fillPath(dashed);
    }
}

void drawIdle(juce::Graphics& g, juce::Rectangle<float> area, const juce::String& text)
{
    if (text.isEmpty())
        return;
    g.setColour(textDim);
    g.setFont(theme::font(theme::type::control));
    g.drawFittedText(text, area.reduced(20.0f).toNearestInt(), juce::Justification::centred, 3);
}

} // namespace

juce::String mainViewName(MainView view)
{
    switch (view) {
    case MainView::Radar: return TRANS("Radar");
    case MainView::History: return TRANS("Loudness history");
    case MainView::Bars: return TRANS("Bar meters");
    case MainView::Histogram: return TRANS("Loudness distribution");
    case MainView::Spectrum: return TRANS("Spectrum analyser");
    case MainView::Vectorscope: return TRANS("Vectorscope");
    }
    return {};
}

juce::String mainViewDescription(MainView view)
{
    switch (view) {
    case MainView::Radar: return TRANS("Short-term loudness on a circular history, momentary loudness on the outer dial");
    case MainView::History: return TRANS("Short-term and momentary loudness over time, with the target and its tolerance");
    case MainView::Bars: return TRANS("Momentary, short-term and integrated loudness bars and the maximum true peak");
    case MainView::Histogram: return TRANS("Share of time at each loudness, loudness range and time within tolerance");
    case MainView::Spectrum: return TRANS("Real-time analyser in 1/3-octave or octave bands, with peak hold");
    case MainView::Vectorscope: return TRANS("Stereo image: mono on the vertical axis, out-of-phase on the horizontal axis");
    }
    return {};
}

//==============================================================================
void HistoryView::setStandard(const loudness::LoudnessStandard& standard)
{
    standard_ = standard;
    repaint();
}

void HistoryView::setSpanSeconds(double seconds)
{
    spanSeconds_ = juce::jlimit(10.0, 86400.0, seconds);
    while (points_.size() > static_cast<size_t>(spanSeconds_ * 10.0))
        points_.pop_front();
}

void HistoryView::push(float momentary, float shortTerm)
{
    item_ = nullptr;
    points_.push_back({momentary, shortTerm});
    while (points_.size() > static_cast<size_t>(spanSeconds_ * 10.0))
        points_.pop_front();
}

void HistoryView::setIntegrated(double lufs) { integrated_ = lufs; }

void HistoryView::clear()
{
    points_.clear();
    item_ = nullptr;
    integrated_ = std::numeric_limits<double>::quiet_NaN();
    repaint();
}

void HistoryView::setFile(media::ItemPtr item, int cursorStep)
{
    item_ = std::move(item);
    cursorStep_ = cursorStep;
    repaint();
}

void HistoryView::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat().reduced(theme::px(10.0f));
    g.setColour(text);
    g.setFont(theme::font(theme::type::control));
    auto title = area.removeFromTop(theme::px(22.0f));
    g.drawText(TRANS("Loudness history"), title, juce::Justification::centredLeft, false);

    // Legend, right-aligned, each entry as wide as its text; dropped when the
    // title would not fit.
    const auto legendFont = theme::font(theme::type::small);
    g.setFont(legendFont);
    const std::pair<juce::Colour, juce::String> entries[] = {
        {shortTerm, TRANS("Short-term")}, {momentary, TRANS("Momentary")}, {text.withAlpha(0.8f), TRANS("Integrated")}};
    const float swatch = theme::px(14.0f), gap = theme::px(12.0f);
    float legendWidth = 0.0f;
    for (const auto& e : entries)
        legendWidth += swatch + 4.0f + juce::TextLayout::getStringWidth(legendFont, e.second) + gap;
    const float titleWidth = juce::TextLayout::getStringWidth(theme::font(theme::type::control), TRANS("Loudness history"));
    if (legendWidth + titleWidth + gap < title.getWidth()) {
        auto legend = title.removeFromRight(legendWidth);
        for (const auto& [colour, label] : entries) {
            auto r = legend.removeFromLeft(swatch + 4.0f + juce::TextLayout::getStringWidth(legendFont, label) + gap);
            g.setColour(colour);
            g.fillRoundedRectangle(r.removeFromLeft(swatch).withSizeKeepingCentre(swatch, 3.0f), 1.5f);
            g.setColour(textDim);
            g.drawText(label, r.withTrimmedLeft(4.0f), juce::Justification::centredLeft, false);
        }
    }

    auto ruler = area.removeFromBottom(theme::px(16.0f));
    auto scale = area.removeFromLeft(theme::px(38.0f));
    ruler.removeFromLeft(scale.getWidth());
    theme::drawWell(g, area, theme::px(8.0f));
    auto plot = area.reduced(2.0f);

    auto yFor = [&](double lufs) {
        const double rel = juce::jlimit(kMinRel, kMaxRel, std::isfinite(lufs) ? lufs - standard_.targetLufs : kMinRel);
        return plot.getBottom() - static_cast<float>((rel - kMinRel) / (kMaxRel - kMinRel)) * plot.getHeight();
    };
    g.setColour(pass.withAlpha(0.10f));
    g.fillRect(plot.withTop(yFor(standard_.targetLufs + standard_.toleranceAboveLu))
                   .withBottom(yFor(standard_.targetLufs - standard_.toleranceBelowLu)));
    drawLoudnessScale(g, scale, plot, standard_, yFor);
    drawLimitLines(g, plot, standard_, yFor);

    // Data: either the file (whole duration) or the live points (newest right).
    std::vector<Point> data;
    double seconds = spanSeconds_;
    int cursor = -1;
    double integrated = integrated_;
    if (item_ != nullptr) {
        const auto& steps = item_->result.steps;
        data.reserve(steps.size());
        for (const auto& s : steps)
            data.push_back({s.momentaryLufs, s.shortTermLufs});
        seconds = juce::jmax(item_->result.durationSeconds, static_cast<double>(steps.size()) / 10.0, 0.1);
        cursor = cursorStep_;
        const auto stats = media::statsUpTo(steps, cursor >= 0 ? cursor : static_cast<int>(steps.size()) - 1);
        integrated = stats.integrated;
    } else {
        data.assign(points_.begin(), points_.end());
    }
    const double capacity = seconds * 10.0;
    const float xStep = plot.getWidth() / static_cast<float>(juce::jmax(1.0, capacity));
    const float x0 = item_ != nullptr ? plot.getX() : plot.getRight() - xStep * static_cast<float>(data.size());

    auto curve = [&](bool useShort) {
        juce::Path p;
        bool started = false;
        // One vertex per pixel column at most.
        const int stride = juce::jmax(1, static_cast<int>(1.0f / juce::jmax(xStep, 1.0e-6f)));
        for (size_t i = 0; i < data.size(); i += static_cast<size_t>(stride)) {
            float v = useShort ? data[i].shortTerm : data[i].momentary;
            if (stride > 1)
                for (size_t k = i + 1; k < std::min(data.size(), i + static_cast<size_t>(stride)); ++k)
                    v = std::max(v, useShort ? data[k].shortTerm : data[k].momentary);
            if (!std::isfinite(v) || v - standard_.targetLufs < kMinRel) {
                started = false;
                continue;
            }
            const float x = x0 + xStep * static_cast<float>(i);
            if (!started) {
                p.startNewSubPath(x, yFor(v));
                started = true;
            } else {
                p.lineTo(x, yFor(v));
            }
        }
        return p;
    };
    g.saveState();
    g.reduceClipRegion(plot.toNearestInt());
    g.setColour(momentary.withAlpha(0.45f));
    g.strokePath(curve(false), juce::PathStrokeType(1.0f));
    g.setColour(shortTerm);
    g.strokePath(curve(true), juce::PathStrokeType(juce::jmax(1.6f, theme::px(2.0f)), juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    if (std::isfinite(integrated)) {
        juce::Path line;
        line.startNewSubPath(plot.getX(), yFor(integrated));
        line.lineTo(plot.getRight(), yFor(integrated));
        juce::Path dashed;
        const float dashes[] = {6.0f, 4.0f};
        juce::PathStrokeType(1.2f).createDashedStroke(dashed, line, dashes, 2);
        g.setColour(text.withAlpha(0.8f));
        g.fillPath(dashed);
    }
    if (cursor >= 0) {
        const float x = plot.getX() + xStep * static_cast<float>(cursor);
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.fillRect(plot.withLeft(x));
        g.setColour(accent);
        g.drawVerticalLine(juce::roundToInt(x), plot.getY(), plot.getBottom());
    }
    g.restoreState();

    // Time ruler.
    g.setColour(textDim);
    g.setFont(theme::font(theme::type::micro));
    for (int k = 0; k <= 4; ++k) {
        const float x = plot.getX() + plot.getWidth() * static_cast<float>(k) / 4.0f; // same x as the data
        const double t = item_ != nullptr ? seconds * k / 4.0 : -(seconds * (4 - k) / 4.0);
        const auto label = item_ != nullptr ? theme::formatDuration(t)
                                            : (k == 4 ? TRANS("now") : "-" + theme::formatDuration(-t));
        // First and last labels end at the plot edges (inside the view); the
        // others are centred on their time.
        const float w = theme::px(80.0f);
        const float left = k == 0 ? x : (k == 4 ? x - w : x - w * 0.5f);
        g.drawText(label, juce::Rectangle<float>(left, ruler.getY(), w, ruler.getHeight()),
                   k == 0 ? juce::Justification::centredLeft : (k == 4 ? juce::Justification::centredRight : juce::Justification::centred),
                   false);
    }
}

//==============================================================================
void BarsView::setStandard(const loudness::LoudnessStandard& standard)
{
    standard_ = standard;
    repaint();
}

void BarsView::setValues(double momentary, double shortTerm, double integrated, double loudnessRange, double truePeakDb)
{
    m_ = momentary;
    s_ = shortTerm;
    i_ = integrated;
    lra_ = loudnessRange;
    tp_ = truePeakDb;
    repaint();
}

void BarsView::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat().reduced(theme::px(12.0f));
    g.setColour(text);
    g.setFont(theme::font(theme::type::control));
    g.drawText(TRANS("Bar meters"), area.removeFromTop(theme::px(22.0f)), juce::Justification::centredLeft, false);
    area.removeFromTop(theme::px(6.0f));

    auto labels = area.removeFromBottom(theme::px(54.0f));
    auto scale = area.removeFromLeft(theme::px(40.0f));
    auto tpArea = area.removeFromRight(juce::jmax(theme::px(90.0f), area.getWidth() * 0.18f));
    auto tpScale = tpArea.removeFromRight(theme::px(34.0f));

    auto yFor = [&](double lufs) {
        const double rel = juce::jlimit(kMinRel, kMaxRel, std::isfinite(lufs) ? lufs - standard_.targetLufs : kMinRel);
        return area.getBottom() - static_cast<float>((rel - kMinRel) / (kMaxRel - kMinRel)) * area.getHeight();
    };
    g.setColour(pass.withAlpha(0.10f));
    g.fillRect(area.withTop(yFor(standard_.targetLufs + standard_.toleranceAboveLu))
                   .withBottom(yFor(standard_.targetLufs - standard_.toleranceBelowLu)));
    drawLoudnessScale(g, scale, area, standard_, yFor);

    struct Bar {
        juce::String name;
        double value;
        juce::String extra;
    };
    const Bar bars[] = {{TRANS("Momentary"), m_, {}},
                        {TRANS("Short-term"), s_, {}},
                        {TRANS("Integrated"), i_, "LRA " + theme::formatLevel(lra_) + " LU"}};
    const float slot = area.getWidth() / 3.0f;
    for (int b = 0; b < 3; ++b) {
        const auto& bar = bars[b];
        auto column = juce::Rectangle<float>(area.getX() + slot * static_cast<float>(b), area.getY(), slot, area.getHeight())
                          .reduced(slot * 0.22f, 0.0f);
        theme::drawWell(g, column, theme::px(6.0f));
        if (std::isfinite(bar.value) && bar.value - standard_.targetLufs > kMinRel) {
            const float top = yFor(bar.value);
            // Colour bands below the value.
            const double bandEdges[] = {kMinRel, -24.0, -12.0, -standard_.toleranceBelowLu - 2.0,
                                        standard_.toleranceAboveLu, standard_.toleranceAboveLu + 6.0, kMaxRel};
            const juce::Colour bandColours[] = {bandLow, bandTeal, bandGreen, bandBright, bandHigh, bandOver};
            for (int k = 0; k < 6; ++k) {
                const float yLow = yFor(standard_.targetLufs + bandEdges[k]);
                const float yHigh = juce::jmax(top, yFor(standard_.targetLufs + bandEdges[k + 1]));
                if (yHigh >= yLow)
                    continue;
                auto seg = column.reduced(3.0f, 0.0f).withTop(yHigh).withBottom(yLow);
                g.setGradientFill(juce::ColourGradient(bandColours[k].brighter(0.15f), seg.getX(), 0.0f,
                                                       bandColours[k].darker(0.25f), seg.getRight(), 0.0f, false));
                g.fillRect(seg);
            }
            g.setColour(juce::Colours::white.withAlpha(0.85f));
            g.fillRect(column.reduced(3.0f, 0.0f).withY(top - 1.0f).withHeight(2.0f));
        }
        auto lab = juce::Rectangle<float>(area.getX() + slot * static_cast<float>(b), labels.getY(), slot, labels.getHeight());
        g.setColour(value);
        g.setFont(theme::font(theme::type::display));
        g.drawText(formatLoudness(bar.value, standard_.targetLufs), lab.removeFromTop(lab.getHeight() * 0.5f), juce::Justification::centredBottom, false);
        g.setColour(textDim);
        g.setFont(theme::font(theme::type::small));
        g.drawText(bar.name + (bar.extra.isNotEmpty() ? "  |  " + bar.extra : juce::String()), lab,
                   juce::Justification::centredTop, false);
    }

    // True peak: -30 .. +3 dBTP.
    auto tpY = [&](double db) {
        const double v = juce::jlimit(-30.0, 3.0, std::isfinite(db) ? db : -30.0);
        return area.getBottom() - static_cast<float>((v + 30.0) / 33.0) * area.getHeight();
    };
    auto column = tpArea.reduced(tpArea.getWidth() * 0.22f, 0.0f);
    theme::drawWell(g, column, theme::px(6.0f));
    const double limit = standard_.maxTruePeakDbtp.value_or(-1.0);
    if (std::isfinite(tp_) && tp_ > -30.0) {
        const float top = tpY(tp_);
        const float limitY = tpY(limit);
        g.setColour(value);
        g.fillRect(column.reduced(3.0f, 0.0f).withTop(juce::jmax(top, limitY)).withBottom(column.getBottom()));
        if (top < limitY) {
            g.setColour(fail);
            g.fillRect(column.reduced(3.0f, 0.0f).withTop(top).withBottom(limitY));
        }
    }
    g.setFont(theme::font(theme::type::caption));
    for (double db : {3.0, 0.0, -6.0, -12.0, -18.0, -24.0, -30.0}) {
        const float y = tpY(db);
        g.setColour(db == 0.0 ? juce::Colours::white.withAlpha(0.35f) : juce::Colours::white.withAlpha(0.07f));
        theme::drawTick(g, y, column.getX(), column.getRight());
        g.setColour(db == 0.0 ? text : textDim);
        theme::drawTick(g, y, column.getRight(), column.getRight() + 4.0f);
        theme::drawTickLabel(g, db > 0.0 ? "+" + juce::String(juce::roundToInt(db)) : juce::String(juce::roundToInt(db)), y,
                             column.getRight() + 6.0f, tpScale.getRight(), juce::Justification::centredLeft);
    }
    g.setColour(fail.withAlpha(0.8f));
    theme::drawTick(g, tpY(limit), column.getX(), column.getRight());
    auto lab = labels.withX(tpArea.getX()).withWidth(tpArea.getWidth() + tpScale.getWidth());
    g.setColour(tp_ > limit ? fail : value);
    g.setFont(theme::font(theme::type::display));
    g.drawText(theme::formatLevel(tp_), lab.removeFromTop(lab.getHeight() * 0.5f), juce::Justification::centredBottom, false);
    g.setColour(textDim);
    g.setFont(theme::font(theme::type::small));
    g.drawText(TRANS("True peak (dBTP)"), lab, juce::Justification::centredTop, false);
}

//==============================================================================
namespace {
constexpr double kHistMin = -80.0;
constexpr int kHistClasses = 86; // -80 .. +5 LUFS
} // namespace

void HistogramView::setStandard(const loudness::LoudnessStandard& standard)
{
    standard_ = standard;
    repaint();
}

void HistogramView::add(float shortTerm)
{
    if (item_ != nullptr) {
        item_ = nullptr;
        clear();
    }
    if (counts_.empty())
        counts_.assign(kHistClasses, 0.0);
    if (!std::isfinite(shortTerm) || shortTerm < kHistMin)
        return;
    const int k = juce::jlimit(0, kHistClasses - 1, static_cast<int>(std::floor(shortTerm - kHistMin)));
    counts_[static_cast<size_t>(k)] += 1.0;
    total_ += 1.0;
}

void HistogramView::setLoudnessRange(double lu)
{
    if (item_ == nullptr)
        loudnessRange_ = lu;
}

void HistogramView::clear()
{
    counts_.assign(kHistClasses, 0.0);
    total_ = 0.0;
    loudnessRange_ = std::numeric_limits<double>::quiet_NaN();
    builtFrom_ = nullptr;
    builtCursor_ = -2;
    repaint();
}

void HistogramView::setFile(media::ItemPtr item, int cursorStep)
{
    item_ = std::move(item);
    cursorStep_ = cursorStep;
    rebuildFromFile();
    repaint();
}

void HistogramView::rebuildFromFile()
{
    if (item_ == nullptr)
        return;
    const auto& steps = item_->result.steps;
    if (builtFrom_ == steps.data() && builtSize_ == steps.size() && builtCursor_ == cursorStep_)
        return;
    builtFrom_ = steps.data();
    builtSize_ = steps.size();
    builtCursor_ = cursorStep_;
    counts_.assign(kHistClasses, 0.0);
    total_ = 0.0;
    const size_t n = cursorStep_ >= 0 ? std::min(steps.size(), static_cast<size_t>(cursorStep_) + 1) : steps.size();
    loudnessRange_ = cursorStep_ >= 0 ? media::statsUpTo(steps, cursorStep_).loudnessRange
                                      : item_->result.readings.loudnessRangeLu;
    // Short-term values count from the first full 3 s window, as in the meter.
    for (size_t i = media::kFirstFullShortTermStep; i < n; ++i) {
        const float v = steps[i].shortTermLufs;
        if (!std::isfinite(v) || v < kHistMin)
            continue;
        counts_[static_cast<size_t>(juce::jlimit(0, kHistClasses - 1, static_cast<int>(std::floor(v - kHistMin))))] += 1.0;
        total_ += 1.0;
    }
}

void HistogramView::paint(juce::Graphics& g)
{
    if (counts_.empty())
        counts_.assign(kHistClasses, 0.0);
    auto area = getLocalBounds().toFloat().reduced(theme::px(12.0f));
    g.setColour(text);
    g.setFont(theme::font(theme::type::control));
    auto title = area.removeFromTop(theme::px(22.0f));
    g.drawText(TRANS("Loudness distribution"), title, juce::Justification::centredLeft, false);

    // Time within tolerance and loudness range from the classes.
    double inTol = 0.0;
    for (int k = 0; k < kHistClasses; ++k) {
        const double centre = kHistMin + k + 0.5;
        if (centre >= standard_.targetLufs - standard_.toleranceBelowLu && centre <= standard_.targetLufs + standard_.toleranceAboveLu)
            inTol += counts_[static_cast<size_t>(k)];
    }
    // Relative gate -20 LU (EBU Tech 3342) on the class energies.
    double sumE = 0.0, sumN = 0.0;
    for (int k = 0; k < kHistClasses; ++k) {
        const double centre = kHistMin + k + 0.5;
        if (centre > -70.0) {
            sumE += counts_[static_cast<size_t>(k)] * std::pow(10.0, centre / 10.0);
            sumN += counts_[static_cast<size_t>(k)];
        }
    }
    double low = std::numeric_limits<double>::quiet_NaN(), high = low;
    if (sumN > 0.0) {
        const double gate = 10.0 * std::log10(sumE / sumN) - 20.0;
        double n = 0.0;
        for (int k = 0; k < kHistClasses; ++k)
            if (kHistMin + k + 0.5 >= gate)
                n += counts_[static_cast<size_t>(k)];
        double acc = 0.0;
        for (int k = 0; k < kHistClasses && n > 0.0; ++k) {
            if (kHistMin + k + 0.5 < gate)
                continue;
            const double before = acc;
            acc += counts_[static_cast<size_t>(k)];
            if (std::isnan(low) && acc >= 0.10 * n && before < 0.10 * n)
                low = kHistMin + k + 0.5;
            if (std::isnan(high) && acc >= 0.95 * n && before < 0.95 * n)
                high = kHistMin + k + 0.5;
        }
    }
    g.setFont(theme::font(theme::type::small));
    g.setColour(textDim);
    juce::String summary;
    if (total_ > 0.0)
        summary << TRANS("Within tolerance") << ": " << juce::String(100.0 * inTol / total_, 0) << " %   LRA "
                << theme::formatLevel(loudnessRange_) << " LU";
    g.drawText(summary, title, juce::Justification::centredRight, false);
    area.removeFromTop(theme::px(6.0f));

    auto scale = area.removeFromLeft(theme::px(40.0f));
    theme::drawWell(g, area, theme::px(8.0f));
    auto plot = area.reduced(4.0f);
    auto yFor = [&](double lufs) {
        const double rel = juce::jlimit(kMinRel, kMaxRel, lufs - standard_.targetLufs);
        return plot.getBottom() - static_cast<float>((rel - kMinRel) / (kMaxRel - kMinRel)) * plot.getHeight();
    };
    g.setColour(pass.withAlpha(0.10f));
    g.fillRect(plot.withTop(yFor(standard_.targetLufs + standard_.toleranceAboveLu))
                   .withBottom(yFor(standard_.targetLufs - standard_.toleranceBelowLu)));
    if (!std::isnan(low) && !std::isnan(high)) {
        g.setColour(accent.withAlpha(0.10f));
        g.fillRect(plot.withTop(yFor(high + 0.5)).withBottom(yFor(low - 0.5)));
        g.setColour(accent.withAlpha(0.6f));
        g.setFont(theme::font(theme::type::caption));
        g.drawText("LRA", plot.withTop(yFor(high + 0.5)).withHeight(16.0f).reduced(6.0f, 0.0f), juce::Justification::centredRight, false);
    }
    drawLoudnessScale(g, scale, plot, standard_, yFor);
    drawLimitLines(g, plot, standard_, yFor);

    double peak = 0.0;
    for (double c : counts_)
        peak = std::max(peak, c);
    if (peak <= 0.0) {
        drawIdle(g, plot, TRANS("Waiting for audio"));
        return;
    }
    for (int k = 0; k < kHistClasses; ++k) {
        const double c = counts_[static_cast<size_t>(k)];
        if (c <= 0.0)
            continue;
        const double lufs = kHistMin + k;
        const double rel = lufs - standard_.targetLufs;
        if (rel + 1.0 < kMinRel || rel > kMaxRel)
            continue;
        const float y0 = yFor(lufs + 1.0), y1 = yFor(lufs);
        const float w = static_cast<float>(c / peak) * plot.getWidth() * 0.92f;
        const auto bar = juce::Rectangle<float>(plot.getX(), y0 + 0.5f, w, juce::jmax(1.0f, y1 - y0 - 1.0f));
        const auto colour = theme::bandColour(lufs + 0.5, standard_);
        g.setGradientFill(juce::ColourGradient(colour.withAlpha(0.55f), bar.getX(), 0.0f, colour, bar.getRight(), 0.0f, false));
        g.fillRoundedRectangle(bar, juce::jmin(2.0f, bar.getHeight() * 0.5f));
    }
}

//==============================================================================
SpectrumView::SpectrumView()
{
    fifo_.assign(kSize, 0.0f);
    work_.assign(kSize * 2, 0.0f);
    reset();
}

void SpectrumView::reset()
{
    current_.fill(-120.0f);
    level_.fill(-120.0f);
    hold_.fill(-120.0f);
    holdAge_.fill(0.0f);
    fifoFill_ = 0;
    std::fill(fifo_.begin(), fifo_.end(), 0.0f);
    repaint();
}

void SpectrumView::applyOptions()
{
    if (bands_ != meterOptions().spectrumBands) {
        bands_ = meterOptions().spectrumBands;
        hold_.fill(-120.0f);
    }
    if (!meterOptions().spectrumPeakHold)
        hold_.fill(-120.0f);
    repaint();
}

int SpectrumView::bandCount() const noexcept { return bands_ == 10 ? 10 : kBands; }

/// Third-octave levels, or octave levels (sum of the three thirds around
/// 31.5 Hz, 63 Hz ... 16 kHz).
float SpectrumView::bandLevel(const std::array<float, 31>& thirds, int band) const
{
    if (bands_ != 10)
        return thirds[static_cast<size_t>(band)];
    const int centre = 2 + 3 * band;
    double e = 0.0;
    for (int k = centre - 1; k <= centre + 1; ++k)
        if (k >= 0 && k < kBands)
            e += std::pow(10.0, thirds[static_cast<size_t>(k)] / 10.0);
    return static_cast<float>(10.0 * std::log10(e + 1.0e-12));
}

juce::String SpectrumView::bandName(int band) const
{
    const double fc = bands_ == 10 ? 1000.0 * std::pow(2.0, band - 5) : 1000.0 * std::pow(2.0, (band - 17) / 3.0);
    // Nominal values (IEC 61260).
    static const double nominal[] = {20, 25, 31.5, 40, 50, 63, 80, 100, 125, 160, 200, 250, 315, 400, 500, 630, 800,
                                     1000, 1250, 1600, 2000, 2500, 3150, 4000, 5000, 6300, 8000, 10000, 12500, 16000, 20000};
    double best = nominal[0];
    for (double n : nominal)
        if (std::abs(std::log(n / fc)) < std::abs(std::log(best / fc)))
            best = n;
    return best >= 1000.0 ? juce::String(best / 1000.0, best >= 10000.0 || std::fmod(best, 1000.0) == 0.0 ? 0 : 1) + " kHz"
                          : juce::String(best, std::fmod(best, 1.0) == 0.0 ? 0 : 1) + " Hz";
}

void SpectrumView::setIdleText(juce::String text)
{
    if (text != idleText_) {
        idleText_ = std::move(text);
        repaint();
    }
}

void SpectrumView::push(const float* left, const float* right, int frames, double sampleRate)
{
    if (frames <= 0)
        return;
    lastInputMs_ = nowMs();
    for (int i = 0; i < frames; ++i) {
        // Sliding buffer of the last kSize samples of (L + R) / 2.
        if (fifoFill_ == kSize) {
            std::copy(fifo_.begin() + kSize / 2, fifo_.end(), fifo_.begin());
            fifoFill_ = kSize / 2;
        }
        fifo_[static_cast<size_t>(fifoFill_++)] = 0.5f * (left[i] + right[i]);
        if (++sinceLast_ >= kSize / 2 && fifoFill_ == kSize) {
            sinceLast_ = 0;
            analyse(sampleRate);
        }
    }
}

void SpectrumView::analyse(double sampleRate)
{
    std::copy(fifo_.begin(), fifo_.end(), work_.begin());
    std::fill(work_.begin() + kSize, work_.end(), 0.0f);
    window_.multiplyWithWindowingTable(work_.data(), kSize);
    fft_.performFrequencyOnlyForwardTransform(work_.data(), true);
    // work_[k] = |X(k)|; a full-scale sine gives 0 dB in its band.
    const double norm = 32.0 / (3.0 * static_cast<double>(kSize) * static_cast<double>(kSize));
    const double binHz = sampleRate / kSize;
    for (int b = 0; b < kBands; ++b) {
        const double fc = 1000.0 * std::pow(2.0, (b - 17) / 3.0);
        const double lo = fc * std::pow(2.0, -1.0 / 6.0), hi = fc * std::pow(2.0, 1.0 / 6.0);
        int k0 = static_cast<int>(std::ceil(lo / binHz));
        int k1 = static_cast<int>(std::floor(hi / binHz));
        k0 = juce::jlimit(1, kSize / 2 - 1, k0);
        k1 = juce::jlimit(k0, kSize / 2 - 1, k1);
        double sum = 0.0;
        for (int k = k0; k <= k1; ++k)
            sum += static_cast<double>(work_[static_cast<size_t>(k)]) * work_[static_cast<size_t>(k)];
        current_[static_cast<size_t>(b)] = static_cast<float>(10.0 * std::log10(sum * norm + 1.0e-12));
    }
}

void SpectrumView::tick(double dt)
{
    // Ballistics on the band levels: slow (1 s), fast (125 ms) or impulse
    // (35 ms rise, 1.5 s fall).
    const int mode = meterOptions().spectrumBallistics;
    const double attack = mode == 0 ? 1.0 : (mode == 1 ? 0.125 : 0.035);
    const double release = mode == 0 ? 1.0 : (mode == 1 ? 0.125 : 1.5);
    const auto aUp = static_cast<float>(1.0 - std::exp(-dt / attack));
    const auto aDown = static_cast<float>(1.0 - std::exp(-dt / release));
    const bool idle = nowMs() - lastInputMs_ > 600.0;
    const auto fall = static_cast<float>(30.0 * dt);
    for (int b = 0; b < kBands; ++b) {
        const auto i = static_cast<size_t>(b);
        const float target = idle ? -120.0f : current_[i];
        level_[i] += (target > level_[i] ? aUp : aDown) * (target - level_[i]);
        holdAge_[i] += static_cast<float>(dt);
        if (holdAge_[i] > 1.5f)
            hold_[i] = std::max(-120.0f, hold_[i] - fall);
    }
    if (meterOptions().spectrumPeakHold) {
        for (int b = 0; b < bandCount(); ++b) {
            const float v = bandLevel(level_, b);
            if (v >= hold_[static_cast<size_t>(b)]) {
                hold_[static_cast<size_t>(b)] = v;
                holdAge_[static_cast<size_t>(b)] = 0.0f;
            }
        }
    }
    repaint();
}

void SpectrumView::mouseMove(const juce::MouseEvent& e)
{
    hoverX_ = e.position.x;
    repaint();
}

void SpectrumView::mouseExit(const juce::MouseEvent&)
{
    hoverX_ = -1.0f;
    repaint();
}

void SpectrumView::paint(juce::Graphics& g)
{
    const auto& o = meterOptions();
    auto area = getLocalBounds().toFloat().reduced(theme::px(12.0f));
    g.setColour(text);
    g.setFont(theme::font(theme::type::control));
    auto title = area.removeFromTop(theme::px(22.0f));
    g.drawText(bands_ == 10 ? TRANS("Spectrum (octave)") : TRANS("Spectrum (1/3 octave)"), title,
               juce::Justification::centredLeft, false);
    area.removeFromTop(theme::px(6.0f));
    auto ruler = area.removeFromBottom(theme::px(18.0f));
    auto scale = area.removeFromLeft(theme::px(40.0f));
    ruler.removeFromLeft(scale.getWidth());
    theme::drawWell(g, area, theme::px(8.0f));
    auto plot = area.reduced(4.0f);
    plot_ = plot;
    const int count = bandCount();

    // Scale: manual top, or the highest band rounded up to 6 dB (slowly).
    float top = static_cast<float>(o.spectrumTopDb);
    if (o.spectrumAutoTop) {
        float highest = -120.0f;
        for (int b = 0; b < count; ++b)
            highest = std::max({highest, bandLevel(level_, b), hold_[static_cast<size_t>(b)]});
        const float wanted = juce::jlimit(-48.0f, 0.0f, 6.0f * std::ceil((highest + 3.0f) / 6.0f));
        autoTop_ = wanted > autoTop_ ? wanted : autoTop_ + 0.05f * (wanted - autoTop_);
        top = 6.0f * std::round(autoTop_ / 6.0f);
    }
    const float bottom = top - static_cast<float>(o.spectrumRangeDb);
    auto yFor = [&](float db) { return plot.getY() + (top - juce::jlimit(bottom, top, db)) / (top - bottom) * plot.getHeight(); };
    g.setFont(theme::font(theme::type::caption));
    const float step = o.spectrumRangeDb > 72.0 ? 12.0f : 6.0f;
    for (float db = top; db >= bottom - 0.01f; db -= step) {
        g.setColour(juce::Colours::white.withAlpha(0.07f));
        theme::drawTick(g, yFor(db), plot.getX(), plot.getRight());
        g.setColour(textDim);
        theme::drawTick(g, yFor(db), scale.getRight() - 4.0f, plot.getX());
        theme::drawTickLabel(g, juce::String(juce::roundToInt(db)), yFor(db), scale.getX(), scale.getRight() - 6.0f,
                             juce::Justification::centredRight);
    }

    const float slot = plot.getWidth() / static_cast<float>(count);
    const int hover = hoverX_ >= plot.getX() && hoverX_ < plot.getRight()
                          ? juce::jlimit(0, count - 1, static_cast<int>((hoverX_ - plot.getX()) / slot))
                          : -1;
    for (int b = 0; b < count; ++b) {
        const float x = plot.getX() + slot * static_cast<float>(b);
        const auto column = juce::Rectangle<float>(x + slot * 0.12f, plot.getY(), slot * 0.76f, plot.getHeight());
        if (b == hover) {
            g.setColour(juce::Colours::white.withAlpha(0.06f));
            g.fillRect(column.expanded(slot * 0.1f, 0.0f));
        }
        const float lv = bandLevel(level_, b);
        if (lv > bottom) {
            const auto bar = column.withTop(yFor(lv));
            juce::ColourGradient full(fail, 0.0f, yFor(0.0f), bandTeal, 0.0f, yFor(-84.0f), false);
            full.addColour(0.06, warning);
            full.addColour(0.3, bandBright);
            g.setGradientFill(full);
            g.fillRoundedRectangle(bar, juce::jmin(2.0f, slot * 0.2f));
        }
        const float h = hold_[static_cast<size_t>(b)];
        if (o.spectrumPeakHold && h > bottom) {
            g.setColour(text.withAlpha(0.85f));
            g.fillRect(column.withY(yFor(h) - 1.0f).withHeight(2.0f));
        }
    }

    g.setColour(textDim);
    g.setFont(theme::font(theme::type::micro));
    if (count == 10) {
        const char* labels[] = {"31", "63", "125", "250", "500", "1k", "2k", "4k", "8k", "16k"};
        for (int i = 0; i < 10; ++i) {
            const float cx = plot.getX() + slot * (static_cast<float>(i) + 0.5f);
            g.drawText(labels[i], juce::Rectangle<float>(cx - 20.0f, ruler.getY(), 40.0f, ruler.getHeight()), juce::Justification::centred, false);
        }
    } else {
        const char* labels[] = {"31", "63", "125", "250", "500", "1k", "2k", "4k", "8k", "16k"};
        const int bands[] = {2, 5, 8, 11, 14, 17, 20, 23, 26, 29};
        for (int i = 0; i < 10; ++i) {
            const float cx = plot.getX() + slot * (static_cast<float>(bands[i]) + 0.5f);
            g.drawText(labels[i], juce::Rectangle<float>(cx - 20.0f, ruler.getY(), 40.0f, ruler.getHeight()), juce::Justification::centred, false);
        }
    }
    if (nowMs() - lastInputMs_ > 600.0) {
        drawIdle(g, plot, idleText_);
    } else if (hover >= 0) {
        // Band cursor: frequency, level and hold.
        juce::String info = bandName(hover) + "   " + theme::formatLevel(bandLevel(level_, hover)) + " dB";
        if (o.spectrumPeakHold)
            info << "   (" << TRANS("hold") << " " << theme::formatLevel(hold_[static_cast<size_t>(hover)]) << " dB)";
        g.setColour(value);
        g.setFont(theme::font(theme::type::small));
        g.drawText(info, title, juce::Justification::centredRight, false);
    }
}

//==============================================================================
VectorscopeView::VectorscopeView()
{
    l_.assign(kPoints, 0.0f);
    r_.assign(kPoints, 0.0f);
}

void VectorscopeView::reset()
{
    std::fill(l_.begin(), l_.end(), 0.0f);
    std::fill(r_.begin(), r_.end(), 0.0f);
    repaint();
}

void VectorscopeView::setIdleText(juce::String text)
{
    if (text != idleText_) {
        idleText_ = std::move(text);
        repaint();
    }
}

void VectorscopeView::push(const float* left, const float* right, int frames)
{
    if (frames <= 0)
        return;
    lastInputMs_ = nowMs();
    for (int i = 0; i < frames; ++i) {
        l_[static_cast<size_t>(head_)] = left[i];
        r_[static_cast<size_t>(head_)] = right[i];
        head_ = (head_ + 1) % kPoints;
    }
}

void VectorscopeView::tick(double) { repaint(); }

void VectorscopeView::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat().reduced(theme::px(12.0f));
    g.setColour(text);
    g.setFont(theme::font(theme::type::control));
    g.drawText(TRANS("Vectorscope"), area.removeFromTop(theme::px(22.0f)), juce::Justification::centredLeft, false);
    area.removeFromTop(theme::px(6.0f));

    const float size = juce::jmin(area.getWidth(), area.getHeight());
    auto box = area.withSizeKeepingCentre(size, size);
    theme::drawWell(g, box, size * 0.5f);
    const auto c = box.getCentre();
    const float radius = size * 0.46f;

    // Guides: circle, L / R diagonals, M / S axes.
    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.drawEllipse(c.x - radius, c.y - radius, radius * 2.0f, radius * 2.0f, 1.0f);
    g.drawEllipse(c.x - radius * 0.5f, c.y - radius * 0.5f, radius, radius, 1.0f);
    g.drawLine(c.x, c.y - radius, c.x, c.y + radius, 1.0f);
    g.drawLine(c.x - radius, c.y, c.x + radius, c.y, 1.0f);
    const float d = radius * 0.7071f;
    g.drawLine(c.x - d, c.y - d, c.x + d, c.y + d, 1.0f);
    g.drawLine(c.x + d, c.y - d, c.x - d, c.y + d, 1.0f);
    g.setColour(textDim);
    g.setFont(theme::font(theme::type::small));
    g.drawText("M", juce::Rectangle<float>(20.0f, 16.0f).withCentre({c.x, c.y - radius - 8.0f}), juce::Justification::centred, false);
    g.drawText("L", juce::Rectangle<float>(20.0f, 16.0f).withCentre({c.x - d - 10.0f, c.y - d - 8.0f}), juce::Justification::centred, false);
    g.drawText("R", juce::Rectangle<float>(20.0f, 16.0f).withCentre({c.x + d + 10.0f, c.y - d - 8.0f}), juce::Justification::centred, false);
    g.drawText("+S", juce::Rectangle<float>(24.0f, 16.0f).withCentre({c.x + radius + 4.0f, c.y + 10.0f}), juce::Justification::centred, false);
    g.drawText("-S", juce::Rectangle<float>(24.0f, 16.0f).withCentre({c.x - radius - 4.0f, c.y + 10.0f}), juce::Justification::centred, false);

    if (nowMs() - lastInputMs_ > 600.0) {
        drawIdle(g, box, idleText_);
        return;
    }
    // Automatic gain (slow or fast) so quiet programmes still fill the scope,
    // or a fixed scale whose edge is the chosen level.
    const auto& o = meterOptions();
    if (o.vectorscopeAutoGain == 0) {
        gain_ = static_cast<float>(std::pow(10.0, -o.vectorscopeScaleDb / 20.0));
    } else {
        double sum = 0.0;
        for (int i = 0; i < kPoints; ++i)
            sum += 0.5 * (static_cast<double>(l_[static_cast<size_t>(i)]) * l_[static_cast<size_t>(i)] +
                          static_cast<double>(r_[static_cast<size_t>(i)]) * r_[static_cast<size_t>(i)]);
        const double rms = std::sqrt(sum / kPoints);
        const float wanted = rms > 1.0e-5 ? static_cast<float>(juce::jlimit(1.0, 30.0, 0.3 / rms)) : gain_;
        gain_ += (o.vectorscopeAutoGain == 1 ? 0.03f : 0.2f) * (wanted - gain_);
    }
    g.setColour(textDim);
    g.setFont(theme::font(theme::type::caption));
    g.drawText(o.vectorscopeAutoGain == 0 ? juce::String(juce::roundToInt(o.vectorscopeScaleDb)) + " dBFS"
                                          : TRANS("Auto") + " +" + juce::String(juce::roundToInt(20.0 * std::log10(gain_))) + " dB",
               box.removeFromBottom(theme::px(18.0f)).withTrimmedRight(theme::px(6.0f)), juce::Justification::centredRight, false);

    const float dot = juce::jmax(1.2f, size / 400.0f);
    g.setColour(accent.withAlpha(0.45f));
    for (int i = 0; i < kPoints; ++i) {
        const float l = l_[static_cast<size_t>(i)] * gain_, r = r_[static_cast<size_t>(i)] * gain_;
        float x = (r - l) * 0.7071f, y = (l + r) * 0.7071f;
        const float len = std::sqrt(x * x + y * y);
        if (len > 1.0f) {
            x /= len;
            y /= len;
        }
        g.fillRect(c.x + x * radius - dot * 0.5f, c.y - y * radius - dot * 0.5f, dot, dot);
    }
}

} // namespace lm::ui
