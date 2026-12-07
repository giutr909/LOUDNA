// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Radar.h"

#include "MeterOptions.h"
#include "Theme.h"

#include <cmath>
#include <limits>

namespace lm::ui {

using namespace theme::colours;

namespace {
constexpr float kTwoPi = juce::MathConstants<float>::twoPi;
constexpr float kPi = juce::MathConstants<float>::pi;
const juce::Colour kHoleColour{0xf0030406};
const juce::Colour kDataBackground{0xb0060a10};

struct Band {
    double fromRel, toRel;
    juce::Colour colour;
};

/// Same bands and colours as theme::bandColour (bars, histogram, dial), so a
/// level has one colour in every meter.
std::array<Band, 6> bandsFor(const loudness::LoudnessStandard& s)
{
    const double up = s.toleranceAboveLu;
    return {{{-1000.0, -24.0, bandLow},
             {-24.0, -12.0, bandTeal},
             {-12.0, -s.toleranceBelowLu - 2.0, bandGreen},
             {-s.toleranceBelowLu - 2.0, up, bandBright},
             {up, up + 6.0, bandHigh},
             {up + 6.0, 1000.0, bandOver}}};
}
} // namespace

Radar::Radar()
{
    setOpaque(false);
    standard_ = *loudness::findStandard("ebu-r128");
    setSlotCount(720);
}

void Radar::setSlotCount(int slots)
{
    slots_ = juce::jmax(60, slots);
    slotValues_.assign(static_cast<size_t>(slots_), -std::numeric_limits<float>::infinity());
    currentSlot_ = 0;
    layerValid_ = false;
}

void Radar::setStandard(const loudness::LoudnessStandard& standard)
{
    standard_ = standard;
    layerValid_ = false;
    repaint();
}

void Radar::setScale(double ringLu, double momentaryRangeLu)
{
    ringLu_ = juce::jlimit(3.0, 12.0, ringLu);
    minRel_ = -6.0 * ringLu_;
    maxRel_ = 2.0 * ringLu_;
    const double range = juce::jlimit(6.0, 24.0, momentaryRangeLu);
    dialRadPerLu_ = juce::MathConstants<double>::halfPi / range; // target at 12 o'clock, +range at 3 o'clock
    dialMinRel_ = -2.0 * range;                                  // 6 o'clock
    dialMaxRel_ = range * 4.0 / 3.0;                             // 4 o'clock
    dialLabelStep_ = range / 3.0;
    layerValid_ = false;
    repaint();
}

void Radar::setShortTermLimits(std::optional<double> maxLufs, std::optional<double> minLufs)
{
    limitMax_ = maxLufs;
    limitMin_ = minLufs;
    repaint();
}

/// Dial angle (clockwise from 12 o'clock): low values start at 6 o'clock and
/// rise through 9 o'clock to the target at 12 o'clock.
float Radar::dialAngle(double rel) const { return kPi + static_cast<float>((rel - dialMinRel_) * dialRadPerLu_); }

void Radar::setCaption(juce::String caption)
{
    caption_ = std::move(caption);
    repaint();
}

void Radar::setRevolutionSeconds(double seconds)
{
    if (std::abs(seconds - revolutionSeconds_) < 1.0e-6 && !fileMode_)
        return;
    revolutionSeconds_ = juce::jlimit(10.0, 86400.0, seconds);
    fileMode_ = false;
    setSlotCount(static_cast<int>(juce::jmin(720.0, revolutionSeconds_ * 10.0)));
    stepCounter_ = 0;
    repaint();
}

void Radar::clear()
{
    fileMode_ = false;
    fileData_ = nullptr;
    fileLimit_ = -1;
    setSlotCount(static_cast<int>(juce::jmin(720.0, revolutionSeconds_ * 10.0)));
    stepCounter_ = 0;
    momentary_ = maxMomentary_ = -1000.0;
    elapsed_ = 0.0;
    peakLamp_ = loudLamp_ = false;
    repaint();
}

void Radar::pushShortTerm(double lufs)
{
    if (fileMode_)
        clear();
    const double stepsPerSlot = revolutionSeconds_ * 10.0 / slots_;
    const int slot = static_cast<int>(std::fmod(static_cast<double>(stepCounter_) / stepsPerSlot, slots_));
    ++stepCounter_;

    auto& v = slotValues_[static_cast<size_t>(slot)];
    if (slot != currentSlot_) {
        currentSlot_ = slot;
        v = static_cast<float>(lufs);
        // Clear the slot just ahead of the sweep so old data reads as old.
        const int ahead = (slot + 1) % slots_;
        slotValues_[static_cast<size_t>(ahead)] = -std::numeric_limits<float>::infinity();
        dirtySlots_.push_back(ahead);
    } else {
        v = std::max(v, static_cast<float>(lufs));
    }
    dirtySlots_.push_back(slot);
}

void Radar::setMomentary(double lufs)
{
    momentary_ = lufs;
    if (std::isfinite(lufs))
        maxMomentary_ = std::max(maxMomentary_, lufs);
}

void Radar::setElapsed(double seconds) { elapsed_ = seconds; }

void Radar::setLamps(bool peak, bool loud)
{
    peakLamp_ = peak;
    loudLamp_ = loud;
}

void Radar::showFile(const std::vector<media::Step>& steps, double durationSeconds, double maxMomentary, int cursorStep)
{
    const int limit = cursorStep >= 0 ? juce::jmin(cursorStep + 1, static_cast<int>(steps.size()))
                                      : static_cast<int>(steps.size());
    if (fileMode_ && fileData_ == steps.data() && fileSize_ == steps.size() && fileLimit_ == limit &&
        std::abs(fileDuration_ - durationSeconds) < 1.0e-9)
        return;
    fileMode_ = true;
    fileData_ = steps.data();
    fileSize_ = steps.size();
    fileLimit_ = limit;
    fileDuration_ = durationSeconds;

    // The ring covers the whole (expected) duration, so a partial analysis
    // or a playback position fills it progressively.
    const auto total = std::max<size_t>({steps.size(), static_cast<size_t>(durationSeconds * 10.0), 1});
    slots_ = juce::jlimit(60, 720, static_cast<int>(total));
    slotValues_.assign(static_cast<size_t>(slots_), -std::numeric_limits<float>::infinity());
    double maxMom = -1000.0;
    for (int i = 0; i < limit; ++i) {
        const auto slot = std::min(static_cast<size_t>(slots_ - 1), static_cast<size_t>(i) * static_cast<size_t>(slots_) / total);
        slotValues_[slot] = std::max(slotValues_[slot], steps[static_cast<size_t>(i)].shortTermLufs);
        if (std::isfinite(steps[static_cast<size_t>(i)].momentaryLufs))
            maxMom = std::max(maxMom, static_cast<double>(steps[static_cast<size_t>(i)].momentaryLufs));
    }
    currentSlot_ = limit > 0 ? static_cast<int>(std::min(static_cast<size_t>(slots_ - 1),
                                                         static_cast<size_t>(limit - 1) * static_cast<size_t>(slots_) / total))
                             : 0;
    if (cursorStep >= 0 && limit > 0) {
        momentary_ = steps[static_cast<size_t>(limit - 1)].momentaryLufs;
        maxMomentary_ = maxMom;
        elapsed_ = limit / 10.0;
    } else {
        const bool partial = static_cast<size_t>(limit) + 15 < total; // analysis still running
        momentary_ = partial ? (limit > 0 ? steps[static_cast<size_t>(limit - 1)].momentaryLufs : -1000.0) : maxMomentary;
        maxMomentary_ = partial ? maxMom : maxMomentary;
        elapsed_ = partial ? limit / 10.0 : durationSeconds;
    }
    peakLamp_ = loudLamp_ = false;
    layerValid_ = false;
    repaint();
}

Radar::Geometry Radar::geometry() const
{
    auto area = getLocalBounds().toFloat();
    const float size = juce::jmin(area.getWidth(), area.getHeight());
    Geometry geo;
    geo.centre = area.getCentre();
    // In a near-square area the corner texts (lamps, time, caption) sit close to
    // the dial: shrink it a little there so they never overlap the scale.
    const float aspect = juce::jmax(area.getWidth(), area.getHeight()) / juce::jmax(1.0f, size);
    geo.dial = size * 0.5f * juce::jmap(juce::jlimit(1.0f, 1.3f, aspect), 1.0f, 1.3f, 0.70f, 0.80f);
    geo.data = geo.dial - size * 0.045f;
    geo.hole = geo.data * 0.17f;
    return geo;
}

float Radar::radiusFor(double lufs, const Geometry& geo) const
{
    const double rel = juce::jlimit(minRel_, maxRel_, lufs - standard_.targetLufs);
    return geo.hole + static_cast<float>((rel - minRel_) / (maxRel_ - minRel_)) * (geo.data - geo.hole);
}

void Radar::resized() { layerValid_ = false; }

void Radar::eraseSlot(juce::Graphics& g, int slot, const Geometry& geo) const
{
    const float a0 = kTwoPi * static_cast<float>(slot) / slots_;
    const float a1 = kTwoPi * static_cast<float>(slot + 1) / slots_ + 0.004f;
    juce::Path p;
    const float r = geo.data + 1.5f;
    p.addPieSegment(geo.centre.x - r, geo.centre.y - r, 2 * r, 2 * r, a0 - 0.002f, a1, 0.0f);
    g.setColour(kDataBackground);
    g.fillPath(p);
}

void Radar::drawSlot(juce::Graphics& g, int slot, const Geometry& geo) const
{
    const float slotLufs = slotValues_[static_cast<size_t>(slot)];
    if (!std::isfinite(slotLufs) || slotLufs - standard_.targetLufs <= minRel_)
        return;

    const float a0 = kTwoPi * static_cast<float>(slot) / slots_;
    const float a1 = kTwoPi * static_cast<float>(slot + 1) / slots_ + 0.003f;
    const double rel = slotLufs - standard_.targetLufs;

    for (const auto& band : bandsFor(standard_)) {
        if (rel <= band.fromRel)
            break;
        const float rIn = radiusFor(standard_.targetLufs + juce::jmax(band.fromRel, minRel_), geo);
        const float rOut = radiusFor(standard_.targetLufs + juce::jmin(band.toRel, rel), geo);
        if (rOut <= rIn)
            continue;
        juce::Path p;
        p.addPieSegment(geo.centre.x - rOut, geo.centre.y - rOut, 2 * rOut, 2 * rOut, a0, a1, rIn / rOut);
        g.setColour(band.colour);
        g.fillPath(p);
    }
}

void Radar::rebuildLayer()
{
    const auto scale = static_cast<float>(juce::Desktop::getInstance().getGlobalScaleFactor());
    juce::ignoreUnused(scale);
    const int w = juce::jmax(1, getWidth());
    const int h = juce::jmax(1, getHeight());
    layer_ = juce::Image(juce::Image::ARGB, w, h, true);
    juce::Graphics g(layer_);
    const auto geo = geometry();
    g.setColour(kDataBackground);
    g.fillEllipse(geo.centre.x - geo.data, geo.centre.y - geo.data, geo.data * 2, geo.data * 2);
    for (int s = 0; s < slots_; ++s)
        drawSlot(g, s, geo);
    dirtySlots_.clear();
    layerValid_ = true;
}

void Radar::paint(juce::Graphics& g)
{
    if (!layerValid_ || layer_.getWidth() != getWidth() || layer_.getHeight() != getHeight())
        rebuildLayer();

    const auto geo = geometry();
    if (!dirtySlots_.empty()) {
        juce::Graphics lg(layer_);
        for (int s : dirtySlots_) {
            eraseSlot(lg, s, geo);
            drawSlot(lg, s, geo);
        }
        dirtySlots_.clear();
    }

    g.drawImageAt(layer_, 0, 0);

    // Grid: one ring per resolution step, target ring highlighted, spokes every 30 deg.
    for (int k = -5; k <= 2; ++k) {
        const double rel = k * ringLu_;
        const float r = radiusFor(standard_.targetLufs + rel, geo);
        g.setColour(k == 0 ? theme::colours::ringMajor : theme::colours::ringMinor);
        g.drawEllipse(geo.centre.x - r, geo.centre.y - r, 2 * r, 2 * r, k == 0 ? 1.4f : 1.0f);
    }
    // Short-term limits (overs / unders), dashed.
    if (meterOptions().showShortTermLimits) {
        for (const auto& [limit, colour] : {std::pair{limitMax_, bandOver}, std::pair{limitMin_, bandLow}}) {
            if (!limit || *limit - standard_.targetLufs <= minRel_ || *limit - standard_.targetLufs >= maxRel_)
                continue;
            const float r = radiusFor(*limit, geo);
            juce::Path ring;
            ring.addEllipse(geo.centre.x - r, geo.centre.y - r, 2 * r, 2 * r);
            juce::Path dashed;
            const float dashes[] = {theme::px(5.0f), theme::px(4.0f)};
            juce::PathStrokeType(1.3f).createDashedStroke(dashed, ring, dashes, 2);
            g.setColour(colour.withAlpha(0.85f));
            g.fillPath(dashed);
        }
    }
    g.setColour(theme::colours::ringSpoke);
    for (int k = 0; k < 12; ++k) {
        const float a = kTwoPi * static_cast<float>(k) / 12.0f;
        const auto dir = juce::Point<float>(std::sin(a), -std::cos(a));
        g.drawLine({geo.centre + dir * geo.hole, geo.centre + dir * geo.data}, 1.0f);
    }
    g.setColour(theme::colours::ringTarget);
    g.drawEllipse(geo.centre.x - geo.data, geo.centre.y - geo.data, 2 * geo.data, 2 * geo.data, 1.2f);

    // Sweep line.
    {
        const float a = kTwoPi * static_cast<float>(currentSlot_ + 1) / slots_;
        const auto dir = juce::Point<float>(std::sin(a), -std::cos(a));
        g.setColour(theme::colours::ringLabel);
        g.drawLine({geo.centre + dir * geo.hole, geo.centre + dir * geo.data}, 1.4f);
    }

    // Centre hole.
    g.setColour(kHoleColour);
    g.fillEllipse(geo.centre.x - geo.hole, geo.centre.y - geo.hole, geo.hole * 2, geo.hole * 2);

    // Ring labels along the 12 o'clock spoke (target, -6, -12, -18 LU), centred
    // on their ring, on a dark backing so the ring visibly passes through the
    // number it belongs to.
    {
        const auto ringFont = theme::fontPx(juce::jmax(9.0f, geo.data * 0.06f));
        g.setFont(ringFont);
        const float h = ringFont.getHeight();
        // Label every ring when they are far enough apart, otherwise every
        // second or third one, so the numbers never overlap on a small radar.
        const float ringGap = radiusFor(standard_.targetLufs, geo) - radiusFor(standard_.targetLufs - ringLu_, geo);
        const double step = ringLu_ * std::ceil((h * 1.15f) / juce::jmax(1.0f, ringGap));
        for (double rel = 0.0; rel >= -3.0 * ringLu_ - 0.01; rel -= step) {
            const float r = radiusFor(standard_.targetLufs + rel, geo);
            if (r - h < geo.hole)
                break;
            const auto label = scaleLabel(standard_.targetLufs + rel, standard_.targetLufs);
            const float w = juce::TextLayout::getStringWidth(ringFont, label) + h * 0.5f;
            const auto box = juce::Rectangle<float>(w, h).withCentre({geo.centre.x, geo.centre.y - r});
            g.setColour(kHoleColour.withAlpha(0.85f));
            g.fillRoundedRectangle(box, h * 0.3f);
            g.setColour(rel == 0.0 ? theme::colours::ringLabelTarget : textDim);
            g.drawText(label, box, juce::Justification::centred, false);
        }
    }

    // Momentary dial: one tick per LU.
    const double momRel = momentary_ - standard_.targetLufs;
    const double maxRel = maxMomentary_ - standard_.targetLufs;
    const float tickIn = geo.dial - geo.data * 0.035f;
    const float tickOut = geo.dial + geo.data * 0.035f;
    for (double rel = dialMinRel_; rel <= dialMaxRel_; rel += 1.0) {
        const float a = dialAngle(rel);
        const auto dir = juce::Point<float>(std::sin(a), -std::cos(a));
        juce::Colour c = theme::colours::dialSegmentOff;
        if (std::isfinite(momentary_) && rel <= momRel + 0.5) { // the tick nearest to the value is the last one lit
            c = theme::bandColour(standard_.targetLufs + rel, standard_); // same colours as the ring and the bars
        } else if (std::isfinite(maxMomentary_) && std::abs(rel - std::round(maxRel)) < 0.5) {
            c = theme::colours::dialSegmentOn;
        }
        g.setColour(c);
        g.drawLine({geo.centre + dir * tickIn, geo.centre + dir * tickOut}, juce::jmax(2.0f, geo.dial * 0.018f));
    }

    // Dial labels every third of the range (6 LU at +18, 3 LU at +9).
    g.setFont(theme::fontPx(juce::jmax(10.0f, geo.dial * 0.065f)));
    for (double rel = dialMinRel_ + dialLabelStep_; rel <= dialMaxRel_ + 0.01; rel += dialLabelStep_) {
        const float a = dialAngle(rel);
        const auto dir = juce::Point<float>(std::sin(a), -std::cos(a));
        const auto pos = geo.centre + dir * (geo.dial + geo.dial * 0.14f);
        g.setColour(rel == 0.0 ? text : textDim);
        g.drawText(scaleLabel(standard_.targetLufs + rel, standard_.targetLufs),
                   juce::Rectangle<float>(geo.dial * 0.2f, geo.dial * 0.09f).withCentre(pos), juce::Justification::centred, false);
    }

    // Lamps and texts in the corners.
    auto area = getLocalBounds().toFloat().reduced(theme::px(8.0f));
    g.setFont(theme::font(theme::type::control));
    const float lampSize = theme::px(12.0f);
    auto lamp = [&](juce::Rectangle<float> r, bool on, const juce::String& label, bool left) {
        auto square = left ? r.removeFromLeft(lampSize + 2.0f) : r.removeFromRight(lampSize + 2.0f);
        square = square.withSizeKeepingCentre(lampSize, lampSize);
        if (on) {
            g.setColour(fail.withAlpha(0.35f));
            g.fillRoundedRectangle(square.expanded(3.0f), 4.0f);
        }
        g.setColour(on ? fail : theme::colours::lampOff);
        g.fillRoundedRectangle(square, 2.5f);
        g.setColour(text);
        g.drawText(label, left ? r.withTrimmedLeft(6.0f) : r.withTrimmedRight(6.0f),
                   left ? juce::Justification::centredLeft : juce::Justification::centredRight, false);
    };
    lamp(area.withHeight(theme::px(18.0f)).withWidth(theme::px(100.0f)), peakLamp_, TRANS("Peak"), true);
    lamp(area.withHeight(theme::px(18.0f)).withLeft(area.getRight() - theme::px(100.0f)), loudLamp_, TRANS("Loud"), false);

    auto bottom = area.removeFromBottom(juce::jmin(theme::px(54.0f), area.getHeight() * 0.16f));
    auto right = bottom.removeFromRight(bottom.getWidth() * 0.45f);
    g.setColour(textDim);
    g.setFont(theme::fontPx(right.getHeight() * 0.42f));
    g.drawText(loudnessUnitName(), right.removeFromTop(right.getHeight() * 0.5f), juce::Justification::bottomRight, false);
    g.setColour(text);
    g.setFont(theme::numericPx(right.getHeight() * 0.9f));
    g.drawText(theme::formatDuration(elapsed_), right, juce::Justification::topRight, false);

    if (caption_.isNotEmpty()) {
        g.setColour(textDim);
        g.setFont(theme::font(theme::type::small));
        g.drawText(fileMode_ ? TRANS("File") : TRANS("Preset") + ":", bottom.removeFromTop(bottom.getHeight() * 0.45f),
                   juce::Justification::bottomLeft, false);
        g.setColour(text);
        g.setFont(theme::font(theme::type::control));
        g.drawFittedText(caption_, bottom.toNearestInt(), juce::Justification::topLeft, 1, 0.7f);
    }
}

} // namespace lm::ui
