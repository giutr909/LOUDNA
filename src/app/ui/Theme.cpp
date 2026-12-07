// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Theme.h"

#include <BinaryData.h>

#include <array>
#include <cmath>

namespace lm::theme {

namespace {
float gScale = 1.0f;

const juce::Colour kWhite = juce::Colours::white;
} // namespace

juce::Colour verdictColour(loudness::Verdict verdict)
{
    switch (verdict) {
    case loudness::Verdict::Pass: return colours::pass;
    case loudness::Verdict::Warning: return colours::warning;
    case loudness::Verdict::Fail: return colours::fail;
    case loudness::Verdict::NotAvailable: break;
    }
    return colours::textFaint;
}

juce::Colour bandColour(double lufs, const loudness::LoudnessStandard& standard)
{
    if (!std::isfinite(lufs))
        return colours::bandLow;
    const double rel = lufs - standard.targetLufs;
    if (rel > standard.toleranceAboveLu + 6.0)
        return colours::bandOver;
    if (rel > standard.toleranceAboveLu)
        return colours::bandHigh;
    if (rel >= -standard.toleranceBelowLu - 2.0)
        return colours::bandBright;
    if (rel >= -12.0)
        return colours::bandGreen;
    if (rel >= -24.0)
        return colours::bandTeal;
    return colours::bandLow;
}

void drawTickLabel(juce::Graphics& g, const juce::String& text, float y, float x0, float x1,
                   juce::Justification justification)
{
    // Box twice the font height, centred on the tick row (digits are centred in
    // the line box to within a few per cent of the font height).
    const float h = g.getCurrentFont().getHeight() * 2.0f;
    const float c = tickCentre(y);
    g.drawText(text, juce::Rectangle<float>(x0, c - h * 0.5f, x1 - x0, h), justification, false);
}

juce::String formatLevel(double value, int decimals)
{
    if (std::isnan(value) || (std::isinf(value) && value < 0.0) || value < -99.9)
        return juce::String(juce::CharPointer_UTF8("\xe2\x80\x94"));
    return juce::String(value, decimals);
}

juce::String formatDuration(double seconds)
{
    const auto total = static_cast<long long>(std::max(0.0, seconds));
    return juce::String::formatted("%02lld:%02lld:%02lld", total / 3600, (total / 60) % 60, total % 60);
}

void setUiScale(float scale) { gScale = juce::jlimit(0.6f, 3.0f, scale); }
float uiScale() { return gScale; }

juce::Font font(float height, bool bold) { return fontPx(height * gScale, bold); }

namespace {
struct Faces {
    juce::Typeface::Ptr sans, sansBold, mono;
};

const Faces& faces()
{
    static const Faces f{
        juce::Typeface::createSystemTypefaceFor(LmResources::InterRegular_ttf,
                                                static_cast<size_t>(LmResources::InterRegular_ttfSize)),
        juce::Typeface::createSystemTypefaceFor(LmResources::InterSemiBold_ttf,
                                                static_cast<size_t>(LmResources::InterSemiBold_ttfSize)),
        juce::Typeface::createSystemTypefaceFor(LmResources::FiraCodeMedium_ttf,
                                                static_cast<size_t>(LmResources::FiraCodeMedium_ttfSize))};
    return f;
}

juce::Font fromFace(const juce::Typeface::Ptr& face, float height, bool boldFallback)
{
    const float h = juce::jmax(6.0f, height);
    if (face == nullptr) // embedded font could not be loaded: system font
        return juce::Font(juce::FontOptions(h, boldFallback ? juce::Font::bold : juce::Font::plain));
    // Glyphs missing from the embedded font (CJK, Arabic, emoji...) come from
    // the system fonts.
    return juce::Font(juce::FontOptions(face).withHeight(h).withFallbackEnabled(true));
}
} // namespace

juce::Typeface::Ptr sansTypeface(bool bold) { return bold ? faces().sansBold : faces().sans; }

juce::Font fontPx(float height, bool bold) { return fromFace(sansTypeface(bold), height, bold); }

juce::Font numericPx(float height) { return fromFace(faces().mono, height, false); }

//==============================================================================
void drawBackdrop(juce::Graphics& g, juce::Rectangle<int> area)
{
    // A few sizes are cached (main window, settings dialog, ...).
    static std::array<juce::Image, 3> caches;
    static size_t nextSlot = 0;
    juce::Image* found = nullptr;
    for (auto& c : caches)
        if (c.isValid() && c.getWidth() == juce::jmax(1, area.getWidth()) && c.getHeight() == juce::jmax(1, area.getHeight()))
            found = &c;
    if (found == nullptr) {
        auto& cache = caches[nextSlot];
        nextSlot = (nextSlot + 1) % caches.size();
        found = &cache;
        const int w = juce::jmax(1, area.getWidth());
        const int h = juce::jmax(1, area.getHeight());
        cache = juce::Image(juce::Image::RGB, w, h, false);
        juce::Graphics ig(cache);
        const auto fw = static_cast<float>(w), fh = static_cast<float>(h);
        ig.setGradientFill(juce::ColourGradient(colours::backdropTop, 0.0f, 0.0f, colours::backdropBottom, 0.0f, fh,
                                                false));
        ig.fillAll();
        // Graphite: one soft neutral light from the top and a slight vignette,
        // no colour (the meters carry the colour).
        const float big = std::max(fw, fh);
        juce::ColourGradient light(kWhite.withAlpha(0.045f), fw * 0.5f, -fh * 0.2f, kWhite.withAlpha(0.0f), fw * 0.5f,
                                   -fh * 0.2f + big * 0.9f, true);
        ig.setGradientFill(light);
        ig.fillAll();
        juce::ColourGradient vignette(juce::Colours::black.withAlpha(0.0f), fw * 0.5f, fh * 0.45f,
                                      juce::Colours::black.withAlpha(0.35f), fw * 0.5f + big * 0.75f, fh * 0.45f, true);
        ig.setGradientFill(vignette);
        ig.fillAll();
    }
    g.drawImageAt(*found, area.getX(), area.getY());
}

// "Liquid glass": light bends at the edge of the pane, so a thin inner line
// is brightest at the top-left and bottom-right corners and fades in between,
// and the lower edge gathers a soft caustic shadow. Drawn inside the rim.
static void drawLiquidEdge(juce::Graphics& g, juce::Rectangle<float> area, float radius, float strength)
{
    if (area.getWidth() < 8.0f || area.getHeight() < 8.0f)
        return;
    const auto inner = area.reduced(1.5f);
    const float r = juce::jmax(0.0f, radius - 1.5f);
    juce::ColourGradient lens(kWhite.withAlpha(0.20f * strength), inner.getX(), inner.getY(),
                              kWhite.withAlpha(0.10f * strength), inner.getRight(), inner.getBottom(), false);
    lens.addColour(0.30, kWhite.withAlpha(0.0f));
    lens.addColour(0.72, kWhite.withAlpha(0.0f));
    g.setGradientFill(lens);
    g.drawRoundedRectangle(inner, r, 1.0f);

    const float shadeH = juce::jmin(area.getHeight() * 0.18f, 26.0f);
    juce::ColourGradient caustic(juce::Colours::black.withAlpha(0.0f), 0.0f, area.getBottom() - shadeH,
                                 juce::Colours::black.withAlpha(0.16f * strength), 0.0f, area.getBottom(), false);
    g.setGradientFill(caustic);
    juce::Path clip;
    clip.addRoundedRectangle(area.reduced(1.0f), juce::jmax(0.0f, radius - 1.0f));
    juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(clip);
    g.fillRect(area.withTop(area.getBottom() - shadeH));
}

void drawGlass(juce::Graphics& g, juce::Rectangle<float> area, float radius, juce::Colour tint)
{
    if (area.isEmpty())
        return;
    radius = juce::jmin(radius, area.getHeight() * 0.5f, area.getWidth() * 0.5f);

    // Soft shadow under the pane.
    for (int i = 3; i >= 1; --i) {
        const float e = static_cast<float>(i) * 2.0f;
        g.setColour(juce::Colours::black.withAlpha(0.07f));
        g.fillRoundedRectangle(area.expanded(e * 0.5f).translated(0.0f, e), radius + e * 0.5f);
    }

    // Body: translucent, a little brighter at the top.
    g.setGradientFill(juce::ColourGradient(kWhite.withAlpha(0.055f), 0.0f, area.getY(), kWhite.withAlpha(0.03f),
                                           0.0f, area.getBottom(), false));
    g.fillRoundedRectangle(area, radius);
    if (!tint.isTransparent()) {
        g.setColour(tint);
        g.fillRoundedRectangle(area, radius);
    }

    // Specular sheen over the upper part.
    const float sheenH = juce::jmin(area.getHeight() * 0.42f, 140.0f);
    juce::ColourGradient sheen(kWhite.withAlpha(0.03f), 0.0f, area.getY(), kWhite.withAlpha(0.0f), 0.0f,
                               area.getY() + sheenH, false);
    g.setGradientFill(sheen);
    g.fillRoundedRectangle(area.withHeight(sheenH), radius);

    // Rim: bright at the top edge, fading downwards.
    juce::ColourGradient rim(kWhite.withAlpha(0.16f), 0.0f, area.getY(), kWhite.withAlpha(0.06f), 0.0f,
                             area.getBottom(), false);
    rim.addColour(0.25, kWhite.withAlpha(0.09f));
    g.setGradientFill(rim);
    g.drawRoundedRectangle(area.reduced(0.5f), radius, 1.0f);

    drawLiquidEdge(g, area, radius, 1.0f);
}

void drawPanel(juce::Graphics& g, juce::Rectangle<float> area, float radius) { drawGlass(g, area, radius); }

void drawWell(juce::Graphics& g, juce::Rectangle<float> area, float radius)
{
    g.setColour(colours::well);
    g.fillRoundedRectangle(area, radius);
    g.setGradientFill(juce::ColourGradient(juce::Colours::black.withAlpha(0.35f), 0.0f, area.getY(),
                                           juce::Colours::transparentBlack, 0.0f, area.getY() + 10.0f, false));
    {
        // Inner top shadow, clipped to the well (works for round wells too).
        juce::Path shape;
        shape.addRoundedRectangle(area, radius);
        const juce::Graphics::ScopedSaveState state(g);
        g.reduceClipRegion(shape);
        g.fillRect(area.withHeight(juce::jmin(10.0f, area.getHeight())));
    }
    g.setColour(kWhite.withAlpha(0.07f));
    g.drawRoundedRectangle(area.reduced(0.5f), radius, 1.0f);
}

void drawGlassControl(juce::Graphics& g, juce::Rectangle<float> area, bool on, bool highlighted, bool down,
                      bool enabled)
{
    const float radius = juce::jmin(area.getHeight() * 0.5f, 10.0f * gScale);
    const float alpha = enabled ? 1.0f : 0.5f;
    if (on) {
        // Accent glass with a faint glow.
        g.setColour(colours::accent.withAlpha(0.16f * alpha));
        g.fillRoundedRectangle(area.expanded(2.0f), radius + 2.0f);
        g.setGradientFill(juce::ColourGradient(colours::accent.withAlpha(0.42f * alpha), 0.0f, area.getY(),
                                               colours::accent.withAlpha(0.18f * alpha), 0.0f, area.getBottom(),
                                               false));
    } else {
        const float top = (down ? 0.16f : highlighted ? 0.13f : 0.09f) * alpha;
        g.setGradientFill(juce::ColourGradient(kWhite.withAlpha(top), 0.0f, area.getY(), kWhite.withAlpha(top * 0.45f),
                                               0.0f, area.getBottom(), false));
    }
    g.fillRoundedRectangle(area, radius);

    juce::ColourGradient sheen(kWhite.withAlpha(0.10f * alpha), 0.0f, area.getY(), kWhite.withAlpha(0.0f), 0.0f,
                               area.getCentreY(), false);
    g.setGradientFill(sheen);
    g.fillRoundedRectangle(area.withHeight(area.getHeight() * 0.5f), radius);

    juce::ColourGradient rim(on ? colours::accent.withAlpha(0.95f * alpha) : kWhite.withAlpha(0.30f * alpha), 0.0f,
                             area.getY(), on ? colours::accent.withAlpha(0.45f * alpha) : kWhite.withAlpha(0.07f * alpha),
                             0.0f, area.getBottom(), false);
    g.setGradientFill(rim);
    g.drawRoundedRectangle(area.reduced(0.5f), radius, 1.0f);

    // Specular line just under the top edge, and the liquid edge.
    if (area.getHeight() > 12.0f) {
        g.setColour(kWhite.withAlpha((on ? 0.26f : 0.16f) * alpha));
        g.fillRect(juce::Rectangle<float>(area.getX() + radius, area.getY() + 1.5f, area.getWidth() - 2.0f * radius, 1.0f));
        drawLiquidEdge(g, area, radius, 0.8f * alpha);
    }
}

//==============================================================================
LookAndFeel::LookAndFeel()
{
    using namespace colours;
    setColourScheme({background, popup, popup, outline, text, accent, text, popup, text});
    setColour(juce::ResizableWindow::backgroundColourId, background);
    setColour(juce::DocumentWindow::backgroundColourId, background);
    setColour(juce::TextButton::buttonColourId, panelRaised);
    setColour(juce::TextButton::buttonOnColourId, accent.withAlpha(0.25f));
    setColour(juce::TextButton::textColourOffId, text);
    setColour(juce::TextButton::textColourOnId, text);
    setColour(juce::ComboBox::backgroundColourId, panelRaised);
    setColour(juce::ComboBox::outlineColourId, outline);
    setColour(juce::ComboBox::textColourId, text);
    setColour(juce::ComboBox::arrowColourId, textDim);
    setColour(juce::PopupMenu::backgroundColourId, popup);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, accent.withAlpha(0.28f));
    setColour(juce::PopupMenu::textColourId, text);
    setColour(juce::PopupMenu::highlightedTextColourId, text);
    setColour(juce::PopupMenu::headerTextColourId, accent);
    setColour(juce::Label::textColourId, text);
    setColour(juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
    setColour(juce::ScrollBar::thumbColourId, juce::Colours::white.withAlpha(0.25f));
    setColour(juce::AlertWindow::backgroundColourId, popup);
    setColour(juce::AlertWindow::textColourId, text);
    setColour(juce::AlertWindow::outlineColourId, outline);
    setColour(juce::ToggleButton::textColourId, text);
    setColour(juce::ToggleButton::tickColourId, accent);
    setColour(juce::Slider::thumbColourId, accent);
    setColour(juce::Slider::trackColourId, accent.withAlpha(0.5f));
    setColour(juce::Slider::backgroundColourId, panelRaised);
    setColour(juce::Slider::textBoxTextColourId, text);
    setColour(juce::Slider::textBoxOutlineColourId, outline);
    setColour(juce::TooltipWindow::backgroundColourId, popup);
    setColour(juce::TooltipWindow::textColourId, text);
    setColour(juce::TooltipWindow::outlineColourId, outline);
    setColour(juce::TextEditor::backgroundColourId, field);
    setColour(juce::TextEditor::outlineColourId, outline);
    setColour(juce::TextEditor::textColourId, text);
}

void LookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                       bool highlighted, bool down)
{
    drawGlassControl(g, button.getLocalBounds().toFloat().reduced(1.0f), button.getToggleState(), highlighted, down,
                     button.isEnabled());
}

void LookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    g.setFont(getTextButtonFont(button, button.getHeight()));
    g.setColour(button.findColour(button.getToggleState() ? juce::TextButton::textColourOnId
                                                          : juce::TextButton::textColourOffId)
                    .withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.4f));
    g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(6, 2), juce::Justification::centred, 1,
                     0.8f);
}

void LookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool down, int, int, int, int,
                               juce::ComboBox& box)
{
    const auto bounds =
        juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(1.0f);
    drawGlassControl(g, bounds, false, box.isMouseOver(true), down, box.isEnabled());

    juce::Path arrow;
    const float a = juce::jlimit(3.0f, 6.0f, static_cast<float>(height) * 0.12f);
    const float cx = static_cast<float>(width) - static_cast<float>(height) * 0.45f;
    const float cy = static_cast<float>(height) * 0.5f;
    arrow.startNewSubPath(cx - a, cy - a * 0.5f);
    arrow.lineTo(cx, cy + a * 0.6f);
    arrow.lineTo(cx + a, cy - a * 0.5f);
    g.setColour(box.findColour(juce::ComboBox::arrowColourId));
    g.strokePath(arrow, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void LookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label)
{
    // Text centred in the box: the same margin on both sides as the arrow
    // area takes on the right.
    const int margin = juce::roundToInt(static_cast<float>(box.getHeight()) * 0.85f);
    label.setBounds(margin, 1, juce::jmax(0, box.getWidth() - 2 * margin), box.getHeight() - 2);
    label.setJustificationType(juce::Justification::centred);
    label.setMinimumHorizontalScale(0.85f);
    label.setFont(getComboBoxFont(box));
}

namespace {
/// Text of buttons and lists: the control size of the type scale, smaller only
/// when the control is too short for it.
juce::Font controlFont(int controlHeight, float scale)
{
    return fontPx(juce::jmax(11.0f, juce::jmin(type::control * scale, static_cast<float>(controlHeight) * 0.52f)));
}
} // namespace

juce::Font LookAndFeel::getComboBoxFont(juce::ComboBox& box) { return controlFont(box.getHeight(), scale()); }

juce::Font LookAndFeel::getTextButtonFont(juce::TextButton&, int h) { return controlFont(h, scale()); }

// Grows with the interface, but not without limit: a maximised window must
// not turn menus into giant rows.
juce::Font LookAndFeel::getPopupMenuFont() { return fontPx(juce::jlimit(14.0f, 19.0f, type::control * scale())); }

int LookAndFeel::getTabButtonBestWidth(juce::TabBarButton& button, int tabDepth)
{
    const auto f = fontPx(juce::jmin(15.0f, tabDepth * 0.46f), true);
    return juce::roundToInt(juce::TextLayout::getStringWidth(f, button.getButtonText().trim())) + tabDepth;
}

void LookAndFeel::drawTabButton(juce::TabBarButton& button, juce::Graphics& g, bool over, bool down)
{
    const bool front = button.isFrontTab();
    auto area = button.getActiveArea().toFloat().reduced(2.0f, 3.0f);
    drawGlassControl(g, area, front, over, down, button.isEnabled());
    if (front) {
        // Accent bar under the current tab, so the open section is obvious.
        g.setColour(colours::accent);
        g.fillRoundedRectangle(area.withTop(area.getBottom() - 3.0f).reduced(area.getWidth() * 0.2f, 0.0f), 1.5f);
    }
    g.setColour(front ? colours::text : (over ? colours::text.withAlpha(0.85f) : colours::textDim));
    g.setFont(fontPx(juce::jmin(15.0f, area.getHeight() * 0.48f), front));
    g.drawFittedText(button.getButtonText().trim(), area.reduced(6.0f, 0.0f).toNearestInt(),
                     juce::Justification::centred, 1, 0.8f);
}

void LookAndFeel::drawTabbedButtonBarBackground(juce::TabbedButtonBar& bar, juce::Graphics& g)
{
    // A well behind the tab buttons.
    g.setColour(juce::Colours::black.withAlpha(0.22f));
    g.fillRoundedRectangle(bar.getLocalBounds().toFloat().reduced(0.0f, 1.0f), 10.0f);
}

void LookAndFeel::drawTabAreaBehindFrontButton(juce::TabbedButtonBar&, juce::Graphics&, int, int) {}

void LookAndFeel::drawScrollbar(juce::Graphics& g, juce::ScrollBar&, int x, int y, int width, int height,
                                bool vertical, int thumbStart, int thumbSize, bool over, bool down)
{
    auto track = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(vertical ? 2.0f : 1.0f, vertical ? 1.0f : 2.0f);
    const float r = juce::jmin(track.getWidth(), track.getHeight()) * 0.5f;
    g.setColour(juce::Colours::white.withAlpha(0.05f));
    g.fillRoundedRectangle(track, r);
    if (thumbSize <= 0)
        return;
    auto thumb = vertical ? track.withY(static_cast<float>(thumbStart)).withHeight(static_cast<float>(thumbSize))
                          : track.withX(static_cast<float>(thumbStart)).withWidth(static_cast<float>(thumbSize));
    thumb = thumb.reduced(vertical ? 0.0f : 1.0f, vertical ? 1.0f : 0.0f);
    const float alpha = down ? 0.75f : (over ? 0.6f : 0.42f);
    g.setGradientFill(juce::ColourGradient(colours::accent.brighter(0.3f).withAlpha(alpha), thumb.getX(), thumb.getY(),
                                           colours::accent.withAlpha(alpha * 0.8f), thumb.getRight(), thumb.getBottom(),
                                           false));
    g.fillRoundedRectangle(thumb, r);
    g.setColour(juce::Colours::white.withAlpha(0.18f));
    g.drawRoundedRectangle(thumb.reduced(0.5f), r, 0.8f);
}

void LookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    g.fillAll(colours::popup);
    g.setColour(colours::outline);
    g.drawRect(0, 0, width, height);
}

void LookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool)
{
    auto area = button.getLocalBounds().toFloat();
    auto box = area.removeFromLeft(area.getHeight()).reduced(4.0f);
    drawGlassControl(g, box, button.getToggleState(), highlighted, false, button.isEnabled());
    if (button.getToggleState()) {
        juce::Path tick;
        tick.startNewSubPath(box.getX() + box.getWidth() * 0.22f, box.getCentreY());
        tick.lineTo(box.getX() + box.getWidth() * 0.43f, box.getBottom() - box.getHeight() * 0.25f);
        tick.lineTo(box.getRight() - box.getWidth() * 0.2f, box.getY() + box.getHeight() * 0.25f);
        g.setColour(colours::text);
        g.strokePath(tick, juce::PathStrokeType(2.0f));
    }
    g.setColour(colours::text);
    g.setFont(fontPx(type::control * scale()));
    g.drawText(button.getButtonText(), area.withTrimmedLeft(4.0f), juce::Justification::centredLeft, true);
}

void LookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height, float pos, float, float,
                                   juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style != juce::Slider::LinearHorizontal) {
        LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, pos, 0, 0, style, slider);
        return;
    }
    const float th = juce::jmax(3.0f, 4.0f * gScale);
    const auto track = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y) + static_cast<float>(height) * 0.5f - th * 0.5f,
                                              static_cast<float>(width), th);
    g.setColour(juce::Colours::white.withAlpha(0.14f));
    g.fillRoundedRectangle(track, th * 0.5f);
    g.setGradientFill(juce::ColourGradient(colours::accent.withAlpha(0.6f), track.getX(), 0.0f, colours::accent,
                                           pos, 0.0f, false));
    g.fillRoundedRectangle(track.withRight(pos), th * 0.5f);
    const float knob = juce::jmax(10.0f, 14.0f * gScale);
    const auto k = juce::Rectangle<float>(knob, knob).withCentre({pos, track.getCentreY()});
    g.setColour(juce::Colours::black.withAlpha(0.3f));
    g.fillEllipse(k.translated(0.0f, 1.5f));
    g.setGradientFill(juce::ColourGradient(juce::Colours::white, 0.0f, k.getY(), colours::knobShade, 0.0f,
                                           k.getBottom(), false));
    g.fillEllipse(k);
    g.setColour(slider.isEnabled() ? colours::accent : colours::outline);
    g.drawEllipse(k.reduced(0.5f), 1.0f);
}

namespace {
juce::TextLayout tooltipLayout(const juce::String& tip, float maxWidth, float scale)
{
    juce::AttributedString text;
    text.setJustification(juce::Justification::topLeft);
    text.setWordWrap(juce::AttributedString::byWord);
    text.append(tip, fontPx(type::body * scale), colours::text);
    juce::TextLayout layout;
    layout.createLayout(text, maxWidth);
    return layout;
}
float tooltipPadX(float scale) { return 9.0f * scale; }
float tooltipPadY(float scale) { return 6.0f * scale; }
} // namespace

juce::Rectangle<int> LookAndFeel::getTooltipBounds(const juce::String& tip, juce::Point<int> screenPos,
                                                   juce::Rectangle<int> parentArea)
{
    const float maxWidth = juce::jmin(420.0f * scale(), static_cast<float>(parentArea.getWidth()) - 2.0f * tooltipPadX(scale()) - 8.0f);
    const auto layout = tooltipLayout(tip, juce::jmax(80.0f, maxWidth), scale());
    const int w = static_cast<int>(std::ceil(layout.getWidth() + 2.0f * tooltipPadX(scale()))) + 2;
    const int h = static_cast<int>(std::ceil(layout.getHeight() + 2.0f * tooltipPadY(scale()))) + 2;
    const int offset = ipx(12.0f);
    // Below and right of the pointer; flipped when it would leave the screen.
    int x = screenPos.x > parentArea.getCentreX() ? screenPos.x - (w + offset) : screenPos.x + offset;
    int y = screenPos.y > parentArea.getCentreY() ? screenPos.y - (h + offset / 2) : screenPos.y + offset;
    return juce::Rectangle<int>(x, y, w, h).constrainedWithin(parentArea);
}

void LookAndFeel::drawTooltip(juce::Graphics& g, const juce::String& tip, int width, int height)
{
    const auto bounds = juce::Rectangle<float>(static_cast<float>(width), static_cast<float>(height));
    g.setGradientFill(juce::ColourGradient(colours::popup.brighter(0.12f), 0.0f, 0.0f, colours::popup, 0.0f,
                                           bounds.getHeight(), false));
    g.fillAll();
    g.setColour(juce::Colours::white.withAlpha(0.10f));
    g.drawHorizontalLine(1, 1.0f, bounds.getWidth() - 1.0f); // specular top edge
    g.setColour(colours::outline);
    g.drawRect(bounds, 1.0f);
    const auto area = bounds.reduced(tooltipPadX(scale()), tooltipPadY(scale()));
    tooltipLayout(tip, area.getWidth() + 1.0f, scale()).draw(g, area);
}

//==============================================================================
// Logo: radar ring, sweep and needle. Same geometry as resources/icons/loudna.svg
// (unit square, angles clockwise from 12 o'clock).
namespace logo {
constexpr float ringRadius = 0.40f, ringStroke = 0.075f;
constexpr float innerRadius = 0.21f, innerStroke = 0.04f;
constexpr float needleAngle = 45.0f, sweepDegrees = 80.0f, needleStroke = 0.075f;
constexpr float hubRadius = 0.075f;
} // namespace logo

void drawLogo(juce::Graphics& g, juce::Rectangle<float> area, bool active)
{
    const float d = juce::jmin(area.getWidth(), area.getHeight());
    const auto c = area.getCentre();
    const auto ringColour = active ? colours::accent : colours::textFaint;
    const auto needleColour = active ? colours::value : colours::textDim;
    const auto at = [&](float degrees, float radius) {
        const float a = juce::degreesToRadians(degrees);
        return c + juce::Point<float>(std::sin(a), -std::cos(a)) * (radius * d);
    };

    // Sweep behind the needle, fading out.
    juce::Path sweep;
    sweep.addPieSegment(juce::Rectangle<float>(d, d).withCentre(c).reduced(d * (0.5f - logo::ringRadius)),
                        juce::degreesToRadians(logo::needleAngle - logo::sweepDegrees),
                        juce::degreesToRadians(logo::needleAngle), 0.0f);
    const auto from = at(logo::needleAngle, logo::ringRadius * 0.7f);
    const auto to = at(logo::needleAngle - logo::sweepDegrees, logo::ringRadius * 0.7f);
    g.setGradientFill(juce::ColourGradient(ringColour.withAlpha(0.55f), from.x, from.y, ringColour.withAlpha(0.0f), to.x, to.y, false));
    g.fillPath(sweep);

    g.setColour(ringColour.withMultipliedAlpha(0.55f));
    g.drawEllipse(juce::Rectangle<float>(d, d).withCentre(c).reduced(d * (0.5f - logo::innerRadius)), d * logo::innerStroke);
    g.setColour(ringColour);
    g.drawEllipse(juce::Rectangle<float>(d, d).withCentre(c).reduced(d * (0.5f - logo::ringRadius)), d * logo::ringStroke);

    juce::Path needle;
    needle.startNewSubPath(c);
    needle.lineTo(at(logo::needleAngle, logo::ringRadius));
    g.setColour(needleColour);
    g.strokePath(needle, juce::PathStrokeType(d * logo::needleStroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.fillEllipse(juce::Rectangle<float>(2.0f * logo::hubRadius * d, 2.0f * logo::hubRadius * d).withCentre(c));
}

juce::Image renderLogo(int size)
{
    juce::Image image(juce::Image::ARGB, size, size, true);
    juce::Graphics g(image);
    drawLogo(g, juce::Rectangle<float>(static_cast<float>(size), static_cast<float>(size)), true);
    return image;
}

juce::Typeface::Ptr LookAndFeel::getTypefaceForFont(const juce::Font& f)
{
    const auto name = f.getTypefaceName();
    if (name == juce::Font::getDefaultSansSerifFontName() || name.isEmpty())
        if (auto face = sansTypeface(f.isBold()))
            return face;
    return LookAndFeel_V4::getTypefaceForFont(f);
}

//==============================================================================
// Window title bar (standalone application). Fixed sizes: it does not follow
// the interface scale of the editor below it.
namespace {
constexpr float kTitleButtonWidth = 46.0f;

class TitleBarButton final : public juce::Button {
public:
    TitleBarButton(const juce::String& name, int type) : juce::Button(name), type_(type)
    {
        setWantsKeyboardFocus(false);
    }

    void paintButton(juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat();
        const bool close = type_ == juce::DocumentWindow::closeButton;
        if (over || down) {
            g.setColour(close ? colours::closeHover.withAlpha(down ? 0.8f : 1.0f)
                              : kWhite.withAlpha(down ? 0.06f : 0.10f));
            g.fillRect(r);
        }
        bool active = true;
        if (auto* w = findParentComponentOfClass<juce::DocumentWindow>())
            active = w->isActiveWindow();
        g.setColour(close && over ? kWhite : (active ? colours::text : colours::textFaint));

        const float s = juce::jmin(10.0f, r.getHeight() * 0.3f);
        const auto c = r.getCentre();
        const auto box = juce::Rectangle<float>(s, s).withCentre(c);
        const float t = 1.0f;
        juce::Path p;
        switch (type_) {
        case juce::DocumentWindow::closeButton:
            p.startNewSubPath(box.getTopLeft());
            p.lineTo(box.getBottomRight());
            p.startNewSubPath(box.getTopRight());
            p.lineTo(box.getBottomLeft());
            g.strokePath(p, juce::PathStrokeType(t * 1.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            break;
        case juce::DocumentWindow::minimiseButton:
            g.fillRect(juce::Rectangle<float>(box.getX(), juce::roundToInt(c.y) - 0.5f, s, t));
            break;
        default: // maximise / restore
            if (getToggleState()) {
                const float o = s * 0.22f;
                const auto front = box.withTrimmedTop(o).withTrimmedRight(o);
                g.drawRoundedRectangle(front.reduced(t * 0.5f), 1.5f, t);
                juce::Path back;
                back.startNewSubPath(front.getX() + o, front.getY());
                back.lineTo(front.getX() + o, box.getY() + 0.5f);
                back.lineTo(box.getRight() - 0.5f, box.getY() + 0.5f);
                back.lineTo(box.getRight() - 0.5f, front.getBottom() - o);
                back.lineTo(front.getRight(), front.getBottom() - o);
                g.strokePath(back, juce::PathStrokeType(t));
            } else {
                g.drawRoundedRectangle(box.reduced(t * 0.5f), 1.5f, t);
            }
            break;
        }
    }

private:
    int type_;
};

} // namespace

void LookAndFeel::drawDocumentWindowTitleBar(juce::DocumentWindow& window, juce::Graphics& g, int w, int h,
                                             int titleSpaceX, int titleSpaceW, const juce::Image*, bool)
{
    const bool active = window.isActiveWindow();
    const auto bounds = juce::Rectangle<float>(static_cast<float>(w), static_cast<float>(h));
    const auto base = active ? colours::titleBar : colours::titleBarInactive;
    g.setGradientFill(juce::ColourGradient(base.brighter(0.08f), 0.0f, 0.0f, base, 0.0f, bounds.getBottom(), false));
    g.fillRect(bounds);
    g.setColour(kWhite.withAlpha(0.05f)); // specular top edge
    g.fillRect(bounds.withHeight(1.0f));
    g.setColour(colours::outline.withMultipliedAlpha(0.7f));
    g.fillRect(bounds.withTop(bounds.getBottom() - 1.0f));

    const float hf = static_cast<float>(h);
    auto area = juce::Rectangle<float>(static_cast<float>(titleSpaceX), 0.0f, static_cast<float>(titleSpaceW), hf);
    area.removeFromLeft(4.0f);
    drawLogo(g, area.removeFromLeft(hf * 0.56f).withSizeKeepingCentre(hf * 0.56f, hf * 0.56f), active);
    area.removeFromLeft(9.0f);
    g.setColour(active ? colours::text : colours::textDim);
    g.setFont(fontPx(juce::jlimit(12.0f, 15.0f, hf * 0.4f), true));
    g.drawText(window.getName(), area, juce::Justification::centredLeft, true);
}

juce::Button* LookAndFeel::createDocumentWindowButton(int buttonType)
{
    switch (buttonType) {
    case juce::DocumentWindow::closeButton: return new TitleBarButton("close", buttonType);
    case juce::DocumentWindow::minimiseButton: return new TitleBarButton("minimise", buttonType);
    case juce::DocumentWindow::maximiseButton: return new TitleBarButton("maximise", buttonType);
    default: break;
    }
    return nullptr;
}

void LookAndFeel::positionDocumentWindowButtons(juce::DocumentWindow&, int titleBarX, int titleBarY, int titleBarW,
                                                int titleBarH, juce::Button* minimiseButton,
                                                juce::Button* maximiseButton, juce::Button* closeButton, bool)
{
    // Right-hand side, full title-bar height, as Windows 11 places them.
    const int bw = juce::roundToInt(kTitleButtonWidth);
    int x = titleBarX + titleBarW;
    for (auto* b : {closeButton, maximiseButton, minimiseButton}) {
        if (b == nullptr)
            continue;
        x -= bw;
        b->setBounds(x, titleBarY, bw, titleBarH);
    }
}

} // namespace lm::theme
