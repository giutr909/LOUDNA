// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Widgets.h"

#include "Theme.h"

#include <cmath>

namespace lm::ui {

using namespace theme::colours;

//==============================================================================
IconButton::IconButton(Icon icon, juce::String text) : juce::Button(text), icon_(icon)
{
    setTooltip(text);
}

void IconButton::setIcon(Icon icon)
{
    icon_ = icon;
    repaint();
}

void IconButton::paintButton(juce::Graphics& g, bool highlighted, bool down)
{
    auto bounds = getLocalBounds().toFloat().reduced(1.0f);
    theme::drawGlassControl(g, bounds, getToggleState(), highlighted, down, isEnabled());

    const bool hasText = getButtonText().isNotEmpty() && bounds.getWidth() > bounds.getHeight() * 1.8f;
    // Icon and text form one group, centred in the button.
    const float iconSize = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto textFont = theme::fontPx(juce::jmax(11.0f, juce::jmin(theme::px(theme::type::control), bounds.getHeight() * 0.52f)));
    const float gap = iconSize * 0.7f;
    float textW = 0.0f;
    juce::Rectangle<float> textArea;
    if (hasText) {
        const float room = bounds.getWidth() - iconSize - gap - bounds.getHeight() * 0.5f;
        textW = juce::jmin(juce::TextLayout::getStringWidth(textFont, getButtonText()) + 1.0f, juce::jmax(0.0f, room));
    }
    const float groupW = hasText ? iconSize + gap + textW : iconSize;
    const float gx = bounds.getCentreX() - groupW * 0.5f;
    auto iconArea = juce::Rectangle<float>(gx, bounds.getCentreY() - iconSize * 0.5f, iconSize, iconSize);
    if (hasText)
        textArea = juce::Rectangle<float>(iconArea.getRight() + gap, bounds.getY(), textW, bounds.getHeight());

    const auto colour = isEnabled() ? theme::colours::text : theme::colours::textFaint;
    g.setColour(colour);
    const float x = iconArea.getX(), y = iconArea.getY(), w = iconArea.getWidth(), h = iconArea.getHeight();
    juce::Path p;
    const juce::PathStrokeType stroke(juce::jmax(1.5f, w * 0.12f), juce::PathStrokeType::curved,
                                      juce::PathStrokeType::rounded);

    switch (icon_) {
    case Icon::Gear: {
        const auto c = iconArea.getCentre();
        const float ro = w * 0.5f, ri = w * 0.36f;
        for (int k = 0; k < 16; ++k) {
            const float a = juce::MathConstants<float>::twoPi * static_cast<float>(k) / 16.0f;
            const float r = (k % 2 == 0) ? ro : ri;
            const auto pt = c + juce::Point<float>(std::sin(a), -std::cos(a)) * r;
            if (k == 0)
                p.startNewSubPath(pt);
            else
                p.lineTo(pt);
        }
        p.closeSubPath();
        p.addEllipse(c.x - w * 0.15f, c.y - w * 0.15f, w * 0.3f, w * 0.3f);
        p.setUsingNonZeroWinding(false);
        g.fillPath(p);
        break;
    }
    case Icon::Plus:
        p.startNewSubPath(x + w * 0.5f, y);
        p.lineTo(x + w * 0.5f, y + h);
        p.startNewSubPath(x, y + h * 0.5f);
        p.lineTo(x + w, y + h * 0.5f);
        g.strokePath(p, stroke);
        break;
    case Icon::Trash:
        p.startNewSubPath(x, y + h * 0.2f);
        p.lineTo(x + w, y + h * 0.2f);
        p.startNewSubPath(x + w * 0.35f, y + h * 0.2f);
        p.lineTo(x + w * 0.4f, y);
        p.lineTo(x + w * 0.6f, y);
        p.lineTo(x + w * 0.65f, y + h * 0.2f);
        p.startNewSubPath(x + w * 0.15f, y + h * 0.3f);
        p.lineTo(x + w * 0.22f, y + h);
        p.lineTo(x + w * 0.78f, y + h);
        p.lineTo(x + w * 0.85f, y + h * 0.3f);
        g.strokePath(p, stroke);
        break;
    case Icon::Clear:
        p.startNewSubPath(x, y);
        p.lineTo(x + w, y + h);
        p.startNewSubPath(x + w, y);
        p.lineTo(x, y + h);
        g.strokePath(p, stroke);
        break;
    case Icon::Refresh:
    case Icon::Reset: {
        p.addCentredArc(x + w * 0.5f, y + h * 0.5f, w * 0.45f, h * 0.45f, 0.0f, 0.5f, 5.6f, true);
        g.strokePath(p, stroke);
        juce::Path head;
        head.addTriangle(x + w * 0.5f, y - h * 0.08f, x + w * 0.5f, y + h * 0.3f, x + w * 0.78f, y + h * 0.1f);
        g.fillPath(head);
        break;
    }
    case Icon::Pause:
        g.fillRect(juce::Rectangle<float>(x + w * 0.15f, y, w * 0.25f, h));
        g.fillRect(juce::Rectangle<float>(x + w * 0.6f, y, w * 0.25f, h));
        break;
    case Icon::Play:
        p.addTriangle(x + w * 0.15f, y, x + w * 0.15f, y + h, x + w, y + h * 0.5f);
        g.fillPath(p);
        break;
    case Icon::Stop:
        g.fillRect(iconArea.reduced(w * 0.1f));
        break;
    case Icon::Speaker:
    case Icon::SpeakerOff: {
        p.startNewSubPath(x, y + h * 0.35f);
        p.lineTo(x + w * 0.25f, y + h * 0.35f);
        p.lineTo(x + w * 0.55f, y + h * 0.05f);
        p.lineTo(x + w * 0.55f, y + h * 0.95f);
        p.lineTo(x + w * 0.25f, y + h * 0.65f);
        p.lineTo(x, y + h * 0.65f);
        p.closeSubPath();
        g.fillPath(p);
        juce::Path q;
        if (icon_ == Icon::Speaker) {
            q.addCentredArc(x + w * 0.55f, y + h * 0.5f, w * 0.22f, h * 0.25f, 0.0f, 0.6f, 2.55f, true);
            q.addCentredArc(x + w * 0.55f, y + h * 0.5f, w * 0.40f, h * 0.45f, 0.0f, 0.6f, 2.55f, true);
        } else {
            q.startNewSubPath(x + w * 0.70f, y + h * 0.32f);
            q.lineTo(x + w, y + h * 0.68f);
            q.startNewSubPath(x + w, y + h * 0.32f);
            q.lineTo(x + w * 0.70f, y + h * 0.68f);
        }
        g.strokePath(q, stroke);
        break;
    }
    case Icon::Export: // arrow down into a tray
        p.startNewSubPath(x + w * 0.5f, y);
        p.lineTo(x + w * 0.5f, y + h * 0.62f);
        p.startNewSubPath(x + w * 0.24f, y + h * 0.36f);
        p.lineTo(x + w * 0.5f, y + h * 0.62f);
        p.lineTo(x + w * 0.76f, y + h * 0.36f);
        p.startNewSubPath(x, y + h * 0.66f);
        p.lineTo(x, y + h);
        p.lineTo(x + w, y + h);
        p.lineTo(x + w, y + h * 0.66f);
        g.strokePath(p, stroke);
        break;
    case Icon::Folder:
        p.startNewSubPath(x, y + h * 0.15f);
        p.lineTo(x + w * 0.38f, y + h * 0.15f);
        p.lineTo(x + w * 0.5f, y + h * 0.3f);
        p.lineTo(x + w, y + h * 0.3f);
        p.lineTo(x + w, y + h * 0.9f);
        p.lineTo(x, y + h * 0.9f);
        p.closeSubPath();
        g.strokePath(p, stroke);
        break;
    }

    if (hasText) {
        g.setColour(colour);
        g.setFont(textFont);
        g.drawFittedText(getButtonText(), textArea.toNearestInt().withWidth(juce::roundToInt(textW) + 2),
                         juce::Justification::centredLeft, 1, 0.8f);
    }
}

//==============================================================================
void ReadoutColumn::setRows(std::vector<Row> rows)
{
    bool same = rows.size() == rows_.size();
    for (size_t i = 0; same && i < rows.size(); ++i)
        same = rows[i].value == rows_[i].value && rows[i].caption == rows_[i].caption &&
               rows[i].valueColour == rows_[i].valueColour && rows[i].markerColour == rows_[i].markerColour;
    if (same)
        return;
    rows_ = std::move(rows);
    repaint();
}

void ReadoutColumn::paint(juce::Graphics& g)
{
    if (rows_.empty())
        return;
    auto area = getLocalBounds().toFloat();
    const float rowHeight = area.getHeight() / static_cast<float>(rows_.size());

    // One value size for every row, from the row height and the width, so the
    // column stays balanced at any window size.
    const float valueSize = juce::jlimit(14.0f, 120.0f, juce::jmin(rowHeight * 0.58f, area.getWidth() * 0.2f));
    const float captionSize = juce::jlimit(11.0f, 24.0f, juce::jmin(rowHeight * 0.2f, valueSize * 0.42f));
    const float unitSize = juce::jlimit(10.0f, 28.0f, valueSize * 0.3f);
    const auto valueFont = theme::numericPx(valueSize);
    const auto unitFont = theme::fontPx(unitSize);
    const float unitWidth = juce::jmax(juce::TextLayout::getStringWidth(unitFont, "LUFS"), juce::TextLayout::getStringWidth(unitFont, "dBTP")) + 8.0f;

    for (size_t i = 0; i < rows_.size(); ++i) {
        const auto& row = rows_[i];
        auto r = area.removeFromTop(rowHeight).reduced(6.0f, 3.0f);
        // Caption and value form one block, centred in the row when it is taller
        // than needed (tall windows), so the caption stays next to its value.
        const float block = captionSize * 1.35f + valueFont.getHeight() * 1.05f;
        if (r.getHeight() > block)
            r = r.withSizeKeepingCentre(r.getWidth(), block);
        auto captionArea = r.removeFromTop(captionSize * 1.35f);

        g.setColour(textDim.brighter(0.25f));
        g.setFont(theme::fontPx(captionSize));
        g.drawFittedText(row.caption, captionArea.withTrimmedRight(16.0f).toNearestInt(), juce::Justification::centredLeft,
                         1, 0.8f);

        if (!row.markerColour.isTransparent()) {
            const float d = juce::jmax(7.0f, captionSize * 0.55f);
            const auto dot = juce::Rectangle<float>(d, d).withCentre({captionArea.getRight() - d, captionArea.getCentreY()});
            g.setColour(row.markerColour.withAlpha(0.3f));
            g.fillEllipse(dot.expanded(3.0f));
            g.setColour(row.markerColour);
            g.fillEllipse(dot);
        }

        // Value and unit share one baseline at the bottom of the row.
        const float baseline = r.getBottom() - valueFont.getDescent() * 0.6f;
        auto unitArea = r.removeFromRight(unitWidth);
        g.setColour(row.valueColour);
        g.setFont(valueFont);
        const auto valueRect = juce::Rectangle<float>(r.getX(), baseline - valueFont.getAscent(), r.getWidth(),
                                                      valueFont.getHeight());
        g.drawFittedText(row.value, valueRect.toNearestInt(), juce::Justification::centredRight, 1, 0.6f);
        g.setColour(textDim);
        g.setFont(unitFont);
        g.drawText(row.unit,
                   juce::Rectangle<float>(unitArea.getX() + 6.0f, baseline - unitFont.getAscent(), unitArea.getWidth() - 6.0f,
                                          unitFont.getHeight()),
                   juce::Justification::centredLeft, false);

        if (i + 1 < rows_.size()) {
            g.setColour(juce::Colours::white.withAlpha(0.08f));
            g.drawHorizontalLine(static_cast<int>(area.getY()), area.getX() + 6.0f, area.getRight() - 6.0f);
        }
    }
}

//==============================================================================
void SegmentedPeakMeter::setChannels(const juce::StringArray& labels)
{
    labels_ = labels;
    channels_.clear();
    for (int i = 0; i < labels.size(); ++i)
        channels_.push_back({labels[i], static_cast<size_t>(i)});
    if (filmOrder_) {
        // Film order: fronts left to right, then surrounds, then LFE; other
        // channels (heights...) keep their order after them.
        static const juce::StringArray kFilm{"L", "C", "R", "Lss", "Rss", "Ls", "Rs", "Lrs", "Rrs", "LFE", "LFE1"};
        auto rank = [](const juce::String& label) {
            const int k = kFilm.indexOf(label);
            return k >= 0 ? k : kFilm.size();
        };
        std::stable_sort(channels_.begin(), channels_.end(),
                         [&](const Channel& a, const Channel& b) { return rank(a.label) < rank(b.label); });
    }
    repaint();
}

void SegmentedPeakMeter::setFilmOrder(bool film)
{
    if (film == filmOrder_)
        return;
    filmOrder_ = film;
    setChannels(labels_);
}

void SegmentedPeakMeter::setLimitDbtp(std::optional<double> limit)
{
    limit_ = limit;
    repaint();
}

void SegmentedPeakMeter::update(const loudness::Readings& r)
{
    for (auto& c : channels_) {
        const size_t i = c.source;
        if (i >= static_cast<size_t>(r.numChannels) || i >= loudness::kMaxChannels)
            continue;
        const double db = loudness::linearToDb(r.channelTruePeak[i]);
        c.level = juce::jmax(c.level, db);
        if (db >= c.hold) {
            c.hold = db;
            c.holdAge = 0.0;
        }
        c.max = loudness::linearToDb(r.channelTruePeakMax[i]);
    }
}

void SegmentedPeakMeter::tick(double dt)
{
    for (auto& c : channels_) {
        c.level = juce::jmax(-100.0, c.level - 20.0 * dt);
        c.holdAge += dt;
        if (holdSeconds_ == 0.0)
            c.hold = c.level;
        else if (holdSeconds_ > 0.0 && c.holdAge > holdSeconds_)
            c.hold = juce::jmax(-100.0, c.hold - 20.0 * dt);
    }
    repaint();
}

void SegmentedPeakMeter::resetHolds()
{
    for (auto& c : channels_)
        c.level = c.hold = c.max = -100.0;
    repaint();
}

float SegmentedPeakMeter::position(double db)
{
    // +3 .. -30 dB on the upper 78 %, -30 .. -60 dB on the lower 22 %.
    db = juce::jlimit(-60.0, 3.0, db);
    if (db >= -30.0)
        return static_cast<float>(0.22 + 0.78 * (db + 30.0) / 33.0);
    return static_cast<float>(0.22 * (db + 60.0) / 30.0);
}

void SegmentedPeakMeter::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat().reduced(theme::px(4.0f));
    auto header = area.removeFromTop(theme::px(18.0f));
    auto maxRow = area.removeFromTop(theme::px(14.0f));
    area.removeFromBottom(theme::px(4.0f));
    auto scale = area.removeFromLeft(theme::px(30.0f));

    g.setFont(theme::font(theme::type::caption));
    g.setColour(textDim);
    g.drawText("dBTP", header.withWidth(scale.getWidth() + 6.0f), juce::Justification::centredLeft, false);

    auto yFor = [&](double db) { return area.getBottom() - position(db) * area.getHeight(); };

    // Scale marks in priority order; a mark is shown only where its label does
    // not touch an already placed one, so the numbers never crowd or overlap at
    // small sizes. 0 dBTP and the limit of the standard always come first.
    const double limit = limit_.value_or(-1.0);
    const float labelHeight = g.getCurrentFont().getHeight() + 2.0f;
    std::vector<double> marks;
    for (double v : {0.0, limit, -10.0, -20.0, -30.0, -60.0, -40.0, -50.0, 3.0, -5.0, -15.0, -25.0}) {
        bool free = true;
        for (double m : marks)
            free = free && std::abs(yFor(v) - yFor(m)) >= labelHeight && std::abs(v - m) > 0.01;
        if (free)
            marks.push_back(v);
    }
    for (double v : marks) {
        const float y = yFor(v);
        const bool isLimit = std::abs(v - limit) < 0.01;
        g.setColour(juce::Colours::white.withAlpha(v == 0.0 ? 0.22f : 0.08f));
        theme::drawTick(g, y, scale.getRight(), area.getRight());
        g.setColour(isLimit ? fail : (v == 0.0 ? text : textDim));
        theme::drawTick(g, y, scale.getRight() - 3.0f, scale.getRight());
        const auto label = v > 0.0 ? "+" + juce::String(v, 0) : juce::String(v, std::abs(v - std::round(v)) > 0.01 ? 1 : 0);
        theme::drawTickLabel(g, label, y, scale.getX(), scale.getRight() - 5.0f, juce::Justification::centredRight);
    }

    if (channels_.empty())
        return;

    const auto n = static_cast<float>(channels_.size());
    const float gap = juce::jlimit(2.0f, theme::px(10.0f), area.getWidth() / n * 0.3f);
    const float width = juce::jlimit(4.0f, theme::px(24.0f), (area.getWidth() - gap * (n + 1.0f)) / n);
    float x = area.getX() + gap;

    for (const auto& c : channels_) {
        const auto column = juce::Rectangle<float>(x, area.getY(), width, area.getHeight());
        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.fillRect(column);

        if (c.level > -60.0) {
            const float y = yFor(c.level);
            const float limitY = yFor(limit);
            g.setColour(value);
            g.fillRect(column.withTop(juce::jmax(y, limitY)));
            if (y < limitY) {
                g.setColour(fail);
                g.fillRect(column.withTop(y).withBottom(limitY));
            }
        }
        // Segment gaps (LED look), counted from the bottom so the gap pattern
        // does not move the visible top of the bar away from its level.
        g.setColour(theme::colours::well.withAlpha(0.85f));
        for (float sy = column.getBottom() - 3.0f; sy > column.getY(); sy -= 3.0f)
            g.fillRect(column.getX(), sy, column.getWidth(), 1.0f);

        if (c.hold > -60.0) {
            // Hold marker centred on its level (same position as the scale).
            g.setColour(c.hold > limit ? fail : value.brighter(0.4f));
            g.fillRect(column.getX(), yFor(c.hold) - 1.0f, column.getWidth(), 2.0f);
        }

        g.setColour(text);
        g.setFont(theme::font(theme::type::small));
        g.drawFittedText(c.label, header.withX(x - gap * 0.5f).withWidth(width + gap).toNearestInt(),
                         juce::Justification::centred, 1, 0.5f);
        g.setColour(c.max > limit ? fail : textDim);
        g.setFont(theme::font(theme::type::micro));
        g.drawFittedText(theme::formatLevel(c.max), maxRow.withX(x - gap * 0.5f).withWidth(width + gap).toNearestInt(),
                         juce::Justification::centred, 1, 0.5f);
        x += width + gap;
    }

    g.setColour(fail.withAlpha(0.6f));
    theme::drawTick(g, yFor(limit), area.getX(), x);
}

//==============================================================================
void CorrelationMeter::setValue(float correlation)
{
    value_ = correlation;
    if (!std::isnan(correlation))
        smoothed_ += 0.35f * (correlation - smoothed_);
    repaint();
}

void CorrelationMeter::setSurround(bool present, float correlation)
{
    surroundPresent_ = present;
    surround_ = correlation;
    if (!std::isnan(correlation))
        surroundSmoothed_ += 0.35f * (correlation - surroundSmoothed_);
}

void CorrelationMeter::paintBar(juce::Graphics& g, juce::Rectangle<float> bar, float value, float smoothed) const
{
    constexpr int kSegments = 21;
    const float segW = bar.getWidth() / kSegments;
    const bool valid = !std::isnan(value);
    for (int i = 0; i < kSegments; ++i) {
        const float v = -1.0f + 2.0f * (static_cast<float>(i) + 0.5f) / kSegments;
        auto seg = juce::Rectangle<float>(bar.getX() + segW * i + 1.0f, bar.getY(), segW - 2.0f, bar.getHeight());
        juce::Colour c = juce::Colours::white.withAlpha(0.1f);
        if (valid) {
            const bool lit = smoothed >= 0.0f ? (v >= -0.05f && v <= smoothed + 0.05f)
                                              : (v <= 0.05f && v >= smoothed - 0.05f);
            if (lit)
                c = v < -0.05f ? theme::colours::deviationAbove : theme::colours::deviationBelow;
        }
        if (std::abs(v) < 0.05f)
            c = valid ? text : textDim;
        g.setColour(c);
        g.fillRect(seg);
    }
}

void CorrelationMeter::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat().reduced(theme::px(4.0f), 2.0f);
    g.setColour(text);
    g.setFont(theme::font(theme::type::control));
    g.drawText(TRANS("Correlation"), area.removeFromTop(theme::px(18.0f)), juce::Justification::centred, false);

    auto scale = area.removeFromTop(theme::px(14.0f));
    g.setFont(theme::font(theme::type::caption));
    g.setColour(textDim);
    g.drawText("-1", scale, juce::Justification::centredLeft, false);
    g.drawText("0", scale, juce::Justification::centred, false);
    g.drawText("+1", scale, juce::Justification::centredRight, false);

    paintBar(g, area.removeFromTop(juce::jmin(theme::px(14.0f), area.getHeight())), value_, smoothed_);
    g.setColour(textDim);
    g.drawText("L/R", area.removeFromTop(theme::px(16.0f)), juce::Justification::centredRight, false);
    if (surroundPresent_ && area.getHeight() >= theme::px(20.0f)) {
        paintBar(g, area.removeFromTop(juce::jmin(theme::px(14.0f), area.getHeight())), surround_, surroundSmoothed_);
        g.setColour(textDim);
        g.drawText("Ls/Rs", area.removeFromTop(theme::px(16.0f)), juce::Justification::centredRight, false);
    }
}

//==============================================================================
void BalanceMeter::setValues(float balance, float midRatio, bool valid)
{
    balance_ += 0.3f * (juce::jlimit(-1.0f, 1.0f, balance) - balance_);
    midRatio_ += 0.3f * (juce::jlimit(0.0f, 1.0f, midRatio) - midRatio_);
    valid_ = valid;
    repaint();
}

void BalanceMeter::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat().reduced(4.0f);
    g.setColour(textDim);
    g.setFont(theme::font(theme::type::body));
    g.drawText("Mid/Side", area.removeFromTop(theme::px(16.0f)), juce::Justification::centred, false);

    // Side labels go under the base line, so the arc can use the full width.
    const float radius = juce::jmax(4.0f, juce::jmin(area.getWidth() * 0.46f, (area.getHeight() - theme::px(18.0f)) * 0.95f));
    const juce::Point<float> base(area.getCentreX(), area.getY() + radius + 2.0f);

    juce::Path arc;
    arc.addCentredArc(base.x, base.y, radius, radius, 0.0f, -juce::MathConstants<float>::halfPi * 1.1f,
                      juce::MathConstants<float>::halfPi * 1.1f, true);
    g.setColour(outline.brighter(0.3f));
    g.strokePath(arc, juce::PathStrokeType(1.2f));
    g.drawHorizontalLine(static_cast<int>(base.y), base.x - radius, base.x + radius);

    g.setColour(textDim);
    g.setFont(theme::font(theme::type::caption));
    // Labels use the whole width (not only the arc), shrinking or abbreviating
    // in narrow columns.
    const auto labelRow = juce::Rectangle<float>(area.getX(), base.y + 2.0f, area.getWidth(), theme::px(14.0f));
    const auto font = theme::font(theme::type::caption);
    const bool fits = juce::TextLayout::getStringWidth(font, TRANS("Left")) + juce::TextLayout::getStringWidth(font, TRANS("Right")) + 8.0f
                      <= labelRow.getWidth();
    g.drawFittedText(fits ? TRANS("Left") : "L", labelRow.withWidth(labelRow.getWidth() * 0.5f).toNearestInt(),
                     juce::Justification::centredLeft, 1, 0.7f);
    g.drawFittedText(fits ? TRANS("Right") : "R",
                     labelRow.withTrimmedLeft(labelRow.getWidth() * 0.5f).toNearestInt(), juce::Justification::centredRight, 1, 0.7f);

    if (!valid_)
        return;
    const float apexX = base.x - balance_ * radius * 0.85f;
    const float apexY = base.y - juce::jmax(0.05f, midRatio_) * radius * 0.95f;
    const float halfBase = radius * (0.12f + 0.8f * (1.0f - midRatio_));
    juce::Path tri;
    tri.addTriangle(base.x - halfBase, base.y, base.x + halfBase, base.y, apexX, apexY);
    g.setColour(value);
    g.strokePath(tri, juce::PathStrokeType(2.0f));
}

//==============================================================================
namespace {
/// Wrapped text shown inside the call-out bubble of a HelpBadge.
class HelpText final : public juce::Component {
public:
    explicit HelpText(const juce::String& text)
    {
        juce::AttributedString a;
        a.append(text, theme::fontPx(theme::type::control), theme::colours::text);
        a.setWordWrap(juce::AttributedString::byWord);
        layout_.createLayout(a, kWidth - 2.0f * kPad);
        setSize(static_cast<int>(kWidth), static_cast<int>(std::ceil(layout_.getHeight() + 2.0f * kPad)));
    }
    void paint(juce::Graphics& g) override { layout_.draw(g, getLocalBounds().toFloat().reduced(kPad)); }

private:
    static constexpr float kWidth = 380.0f;
    static constexpr float kPad = 8.0f;
    juce::TextLayout layout_;
};
} // namespace

HelpBadge::HelpBadge(juce::String help) : juce::Button("?")
{
    setTooltip(help);
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void HelpBadge::setHelp(const juce::String& help) { setTooltip(help); }

void HelpBadge::paintButton(juce::Graphics& g, bool highlighted, bool down)
{
    const auto side = static_cast<float>(juce::jmin(getWidth(), getHeight())) - 2.0f;
    const auto circle = getLocalBounds().toFloat().withSizeKeepingCentre(side, side);
    const auto colour = highlighted || down ? accent : textDim;
    g.setColour(colour.withAlpha(down ? 0.30f : 0.14f));
    g.fillEllipse(circle);
    g.setColour(colour);
    g.drawEllipse(circle.reduced(0.75f), 1.5f);
    g.setFont(theme::fontPx(side * 0.68f, true));
    g.drawText("?", circle, juce::Justification::centred, false);
}

void HelpBadge::clicked()
{
    juce::CallOutBox::launchAsynchronously(std::make_unique<HelpText>(getTooltip()), getScreenBounds(), nullptr);
}

//==============================================================================
class ListComboBox::Popup final : public juce::Component,
                                  private juce::ListBoxModel,
                                  private juce::ComponentListener {
public:
    struct Entry {
        juce::String text;
        int id = 0;
        bool heading = false;
        bool separator = false;
        bool enabled = true;
    };

    Popup(ListComboBox& owner, juce::Component& parent, std::vector<Entry> entries)
        : owner_(owner), parent_(parent), entries_(std::move(entries))
    {
        setWantsKeyboardFocus(true);
        rowHeight_ = juce::jlimit(22, 34, theme::ipx(24.0f));
        list_.setModel(this);
        list_.setRowHeight(rowHeight_);
        list_.setMouseMoveSelectsRows(true);
        list_.setColour(juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
        list_.setColour(juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
        list_.getViewport()->setScrollBarThickness(juce::jlimit(8, 14, theme::ipx(10.0f)));
        addAndMakeVisible(list_);

        setBounds(parent_.getLocalBounds());
        parent_.addAndMakeVisible(this);
        parent_.addComponentListener(this);
        layoutPanel();

        const int current = owner_.getSelectedId();
        for (int r = 0; r < static_cast<int>(entries_.size()); ++r) {
            if (entries_[static_cast<size_t>(r)].id == current && current != 0) {
                list_.selectRow(r);
                list_.scrollToEnsureRowIsOnscreen(juce::jmax(0, r - visibleRows_ / 2));
                list_.scrollToEnsureRowIsOnscreen(r);
                last_ = r;
            }
        }
        toFront(true);
        list_.grabKeyboardFocus();
    }

    ~Popup() override
    {
        parent_.removeComponentListener(this);
        if (getParentComponent() != nullptr)
            getParentComponent()->removeChildComponent(this);
    }

    void paint(juce::Graphics& g) override
    {
        const auto area = panel_.toFloat();
        // Soft shadow, then an opaque glass panel (the window behind is busy).
        for (int i = 4; i > 0; --i) {
            g.setColour(juce::Colours::black.withAlpha(0.07f * static_cast<float>(i)));
            g.fillRoundedRectangle(area.expanded(static_cast<float>(5 - i) * 2.0f).translated(0.0f, 3.0f), 12.0f);
        }
        g.setColour(theme::colours::popup);
        g.fillRoundedRectangle(area, 10.0f);
        theme::drawGlass(g, area, 10.0f);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (!panel_.contains(e.getPosition()))
            owner_.closeList(0); // click outside the list
    }

    bool keyPressed(const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::escapeKey) {
            owner_.closeList(0);
            return true;
        }
        return false;
    }

    void resized() override { layoutPanel(); }

private:
    [[nodiscard]] bool selectable(int row) const
    {
        if (row < 0 || row >= static_cast<int>(entries_.size()))
            return false;
        const auto& e = entries_[static_cast<size_t>(row)];
        return !e.heading && !e.separator && e.enabled && e.id != 0;
    }

    void layoutPanel()
    {
        const auto box = parent_.getLocalArea(&owner_, owner_.getLocalBounds());
        const auto limits = getLocalBounds().reduced(6);
        const auto itemFont = theme::fontPx(juce::jmin(theme::font(theme::type::control).getHeight(), rowHeight_ * 0.62f));
        float widest = 0.0f;
        for (const auto& e : entries_)
            widest = juce::jmax(widest, juce::TextLayout::getStringWidth(itemFont, e.text));
        const int scrollW = list_.getViewport()->getScrollBarThickness();
        const int pad = 6;
        int w = juce::jmax(box.getWidth(), juce::roundToInt(widest) + rowHeight_ + 28 + scrollW);
        w = juce::jmin(w, limits.getWidth());

        const int wanted = static_cast<int>(entries_.size()) * rowHeight_ + 2 * pad;
        const int below = limits.getBottom() - box.getBottom() - 2;
        const int above = box.getY() - limits.getY() - 2;
        const int maxH = juce::jmin(18 * rowHeight_ + 2 * pad, juce::jmax(below, above));
        const int h = juce::jmax(rowHeight_ + 2 * pad, juce::jmin(wanted, maxH));
        const bool down = below >= juce::jmin(wanted, maxH) || below >= above;
        juce::Rectangle<int> r(box.getX(), down ? box.getBottom() + 2 : box.getY() - 2 - h, w, h);
        panel_ = r.constrainedWithin(limits);
        visibleRows_ = juce::jmax(1, (h - 2 * pad) / rowHeight_);
        list_.setBounds(panel_.reduced(pad));
        repaint();
    }

    int getNumRows() override { return static_cast<int>(entries_.size()); }

    void paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected) override
    {
        if (row < 0 || row >= static_cast<int>(entries_.size()))
            return;
        const auto& e = entries_[static_cast<size_t>(row)];
        auto area = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
        const float fontH = juce::jmin(theme::font(theme::type::control).getHeight(), static_cast<float>(height) * 0.62f);
        if (e.separator) {
            g.setColour(theme::colours::outline);
            g.fillRect(area.withSizeKeepingCentre(area.getWidth() - 12.0f, 1.0f));
            return;
        }
        if (e.heading) {
            g.setColour(theme::colours::accent);
            g.setFont(theme::fontPx(fontH * 0.86f, true));
            g.drawText(e.text, area.reduced(8.0f, 0.0f), juce::Justification::bottomLeft, true);
            return;
        }
        const bool ticked = e.id != 0 && e.id == owner_.getSelectedId();
        if (selected && selectable(row)) {
            g.setColour(theme::colours::accent.withAlpha(0.32f));
            g.fillRoundedRectangle(area.reduced(1.0f), 6.0f);
            g.setColour(theme::colours::accent.withAlpha(0.6f));
            g.drawRoundedRectangle(area.reduced(1.5f), 6.0f, 1.0f);
        }
        auto tick = area.removeFromLeft(area.getHeight());
        if (ticked) {
            juce::Path p;
            const auto t = tick.reduced(tick.getHeight() * 0.3f);
            p.startNewSubPath(t.getX(), t.getCentreY());
            p.lineTo(t.getX() + t.getWidth() * 0.38f, t.getBottom());
            p.lineTo(t.getRight(), t.getY());
            g.setColour(theme::colours::value);
            g.strokePath(p, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.setColour(!e.enabled ? theme::colours::textFaint : (ticked ? theme::colours::value : theme::colours::text));
        g.setFont(theme::fontPx(fontH));
        g.drawFittedText(e.text, area.reduced(2.0f, 0.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.85f);
    }

    void selectedRowsChanged(int row) override
    {
        if (row < 0 || selectable(row)) {
            if (row >= 0)
                last_ = row;
            return;
        }
        // Headings and separators are skipped (keyboard) or not highlighted (mouse).
        if (list_.isMouseOver(true)) {
            list_.deselectAllRows();
            return;
        }
        const int n = static_cast<int>(entries_.size());
        const int step = row > last_ ? 1 : -1;
        int r = row;
        while (r >= 0 && r < n && !selectable(r))
            r += step;
        if (r >= 0 && r < n)
            list_.selectRow(r);
        else if (last_ >= 0)
            list_.selectRow(last_);
        else
            list_.deselectAllRows();
    }

    void listBoxItemClicked(int row, const juce::MouseEvent&) override { choose(row); }
    void returnKeyPressed(int row) override { choose(row); }

    void choose(int row)
    {
        if (selectable(row))
            owner_.closeList(entries_[static_cast<size_t>(row)].id);
    }

    void componentMovedOrResized(juce::Component&, bool, bool resizedNow) override
    {
        if (resizedNow)
            owner_.closeList(0); // the window changed: the list would be misplaced
    }

    ListComboBox& owner_;
    juce::Component& parent_;
    std::vector<Entry> entries_;
    juce::ListBox list_;
    juce::Rectangle<int> panel_;
    int rowHeight_ = 24;
    int visibleRows_ = 1;
    int last_ = -1;
};

ListComboBox::ListComboBox() = default;

ListComboBox::~ListComboBox() { popup_.reset(); }

void ListComboBox::showPopup()
{
    if (!isEnabled() || popup_ != nullptr) {
        hidePopup();
        return;
    }
    if (onBeforePopup)
        onBeforePopup();
    auto* top = getTopLevelComponent();
    auto* menu = getRootMenu();
    if (top == nullptr || top == this || menu == nullptr) {
        hidePopup();
        return;
    }
    std::vector<Popup::Entry> entries;
    for (juce::PopupMenu::MenuItemIterator it(*menu, false); it.next();) {
        const auto& item = it.getItem();
        Popup::Entry e;
        e.text = item.text;
        e.id = item.itemID;
        e.heading = item.isSectionHeader;
        e.separator = item.isSeparator;
        e.enabled = item.isEnabled;
        entries.push_back(e);
    }
    if (entries.empty())
        entries.push_back({getTextWhenNoChoicesAvailable(), 0, false, false, false});
    popup_ = std::make_unique<Popup>(*this, *top, std::move(entries));
    repaint();
}

void ListComboBox::dismissList()
{
    popup_.reset();
    hidePopup();
}

void ListComboBox::closeList(int result)
{
    // Deleted later: this is usually called from inside the popup's own event.
    juce::Component::SafePointer<ListComboBox> safe(this);
    juce::MessageManager::callAsync([safe, result] {
        if (safe == nullptr)
            return;
        safe->popup_.reset();
        safe->hidePopup(); // clears ComboBox's "menu active" flag, or it never opens again
        if (result != 0) {
            if (safe->onItemChosen) {
                safe->setSelectedId(result, juce::dontSendNotification);
                if (safe->onItemChosen)
                    safe->onItemChosen(result);
            } else {
                safe->setSelectedId(result);
            }
        }
        if (safe != nullptr)
            safe->grabKeyboardFocus();
    });
}

} // namespace lm::ui
