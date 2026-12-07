// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>

#include "loudness/Standards.hpp"

namespace lm::theme {

// Design tokens. Every colour and text size of the interface comes from here;
// docs/DESIGN.md lists them. Fonts are open source (SIL OFL 1.1) and embedded:
// Inter for text, Fira Code for numeric readouts.

namespace colours {
// Backdrop (behind the glass).
inline const juce::Colour background{0xff0e0f11};
inline const juce::Colour backdropTop{0xff1a1c20};
inline const juce::Colour backdropBottom{0xff0c0d0f};

// Glass surfaces: translucent white over the backdrop.
inline const juce::Colour surface{0xd9111215};     // header / footer bars
inline const juce::Colour panel{0x14ffffff};       // list rows, wells
inline const juce::Colour panelRaised{0x22ffffff}; // controls
inline const juce::Colour well{0xb3070809};        // dark inset areas (graphs)
inline const juce::Colour outline{0x26ffffff};
inline const juce::Colour grid{0x2ec8ccd2};

// Opaque surfaces for windows that cannot be translucent (menus, tooltips).
inline const juce::Colour popup{0xf6191b1f};
inline const juce::Colour field{0xff111722};     // text entry fields
inline const juce::Colour knobShade{0xffc9d6e6}; // lower half of slider knobs

inline const juce::Colour text{0xffeef2f7};
inline const juce::Colour textDim{0xff9aa4b2};
inline const juce::Colour textFaint{0xff657080};
inline const juce::Colour value{0xffffd23f}; // big numeric readouts
inline const juce::Colour accent{0xff6a9fc8};

// Loudness bands (radar and meters), from low to high.
inline const juce::Colour bandLow{0xff2f6fd6};     // far below target
inline const juce::Colour bandTeal{0xff1fa9a0};    // below target
inline const juce::Colour bandGreen{0xff22c55e};   // approaching target
inline const juce::Colour bandBright{0xff4ade80};  // at target
inline const juce::Colour bandHigh{0xfffacc15};    // above target
inline const juce::Colour bandOver{0xffef4444};    // well above / over limit

inline const juce::Colour pass{0xff22c55e};
inline const juce::Colour warning{0xfffbbf24};
inline const juce::Colour fail{0xffef4444};
inline const juce::Colour momentary{0xff8fb8d8};
inline const juce::Colour shortTerm{0xffffd23f};

// Recording (Log button on) and the waveform overview of file mode.
inline const juce::Colour recording{0xffb91c1c};
inline const juce::Colour waveTop{0xff8ea6ba};
inline const juce::Colour waveBottom{0xff3b4a57};

// Downmix deviation bars: quieter / louder than the programme.
inline const juce::Colour deviationBelow{0xff22d3ee};
inline const juce::Colour deviationAbove{0xfff97316};

// Radar dial: rings, labels and lamps.
inline const juce::Colour ringMajor{0x90c8ccd2};
inline const juce::Colour ringMinor{0x40606870};
inline const juce::Colour ringSpoke{0x35606870};
inline const juce::Colour ringTarget{0x70c8ccd2};
inline const juce::Colour ringLabel{0xb0e2e5ea};
inline const juce::Colour ringLabelTarget{0xffc8ccd2};
inline const juce::Colour dialSegmentOff{0xff2b2f36};
inline const juce::Colour dialSegmentOn{0xff9aa3ad};
inline const juce::Colour lampOff{0x803a1416};

// Window title bar (standalone application).
inline const juce::Colour titleBar{0xff121418};
inline const juce::Colour titleBarInactive{0xff0e0f11};
inline const juce::Colour closeHover{0xffc42b1c};
} // namespace colours

/// Text sizes, in reference pixels (scaled with the interface by font()).
namespace type {
inline constexpr float micro = 10.0f;    // scale ticks, units in small meters
inline constexpr float caption = 11.0f;  // captions, secondary labels, footnotes
inline constexpr float small = 12.0f;    // list rows, status texts
inline constexpr float body = 13.0f;     // body text, tooltips, descriptions
inline constexpr float control = 14.0f;  // buttons, lists, settings labels
inline constexpr float emphasis = 15.0f; // panel headings, tabs
inline constexpr float title = 18.0f;    // titles (bold)
inline constexpr float display = 22.0f;  // large figures outside the readouts
} // namespace type

juce::Colour verdictColour(loudness::Verdict verdict);

/// Colour of a loudness value relative to the target (radar bands).
juce::Colour bandColour(double lufs, const loudness::LoudnessStandard& standard);

/// Scale helpers shared by every meter, so ticks, labels, bars and markers use
/// the same position. A tick for value y is the pixel row floor(y); its label
/// is centred on that row (tickCentre), never on a rounded copy of y.
[[nodiscard]] inline float tickRow(float y) { return std::floor(y); }
[[nodiscard]] inline float tickCentre(float y) { return std::floor(y) + 0.5f; }
/// One-pixel horizontal tick or grid line at value position y.
inline void drawTick(juce::Graphics& g, float y, float x0, float x1)
{
    g.fillRect(juce::Rectangle<float>(x0, tickRow(y), x1 - x0, 1.0f));
}
/// Text centred vertically on the tick of value position y.
void drawTickLabel(juce::Graphics& g, const juce::String& text, float y, float x0, float x1,
                   juce::Justification justification);

juce::String formatLevel(double value, int decimals = 1);
juce::String formatDuration(double seconds);

/// Interface scale (1 = reference window of 1180 x 700). Set by the editor
/// from its size; fixed sizes in the interface are multiplied by it.
void setUiScale(float scale);
[[nodiscard]] float uiScale();
/// A length in reference pixels, scaled.
[[nodiscard]] inline float px(float referencePixels) { return referencePixels * uiScale(); }
[[nodiscard]] inline int ipx(float referencePixels) { return juce::roundToInt(referencePixels * uiScale()); }

/// Font of `height` reference pixels (scaled with the interface).
juce::Font font(float height, bool bold = false);
/// Font of exactly `height` pixels (sizes already derived from geometry).
juce::Font fontPx(float height, bool bold = false);
/// Numeric readouts (fixed-width digits, so values do not jitter), in pixels.
juce::Font numericPx(float height);
/// Embedded text typefaces (Inter regular / semibold), for the look and feel.
juce::Typeface::Ptr sansTypeface(bool bold);

/// Backdrop of the main window: deep gradient with soft colour glows, the
/// "light" seen through the glass panels. Cached per size.
void drawBackdrop(juce::Graphics& g, juce::Rectangle<int> area);

/// Frosted glass panel: soft shadow, translucent body, specular sheen on the
/// upper part and a light rim brighter at the top.
void drawGlass(juce::Graphics& g, juce::Rectangle<float> area, float radius = 14.0f,
               juce::Colour tint = juce::Colours::transparentBlack);

/// Standard panel (glass).
void drawPanel(juce::Graphics& g, juce::Rectangle<float> area, float radius = 14.0f);

/// Dark inset area for graphs, inside a glass panel.
void drawWell(juce::Graphics& g, juce::Rectangle<float> area, float radius = 8.0f);

/// Product logo (radar ring, sweep and needle), fitted in `area`.
void drawLogo(juce::Graphics& g, juce::Rectangle<float> area, bool active = true);
/// The logo as a square image with a transparent background (tray icon).
juce::Image renderLogo(int size);

/// Glass control (button, combo box) background.
void drawGlassControl(juce::Graphics& g, juce::Rectangle<float> area, bool on, bool highlighted, bool down,
                      bool enabled = true);

class LookAndFeel final : public juce::LookAndFeel_V4 {
public:
    LookAndFeel();

    /// Windows with fixed-size text (settings dialog) use a fixed scale for the
    /// text of controls, menus and tooltips; by default it follows uiScale().
    void setFixedScale(float scale) { fixedScale_ = scale; }
    [[nodiscard]] float scale() const { return fixedScale_ > 0.0f ? fixedScale_ : uiScale(); }

    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted,
                              bool down) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
    void drawComboBox(juce::Graphics&, int width, int height, bool down, int bx, int by, int bw, int bh,
                      juce::ComboBox&) override;
    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuBackground(juce::Graphics&, int width, int height) override;
    // Tabs (settings dialog): glass buttons, the current one in accent.
    int getTabButtonBestWidth(juce::TabBarButton&, int tabDepth) override;
    void drawTabButton(juce::TabBarButton&, juce::Graphics&, bool isMouseOver, bool isMouseDown) override;
    void drawTabbedButtonBarBackground(juce::TabbedButtonBar&, juce::Graphics&) override;
    void drawTabAreaBehindFrontButton(juce::TabbedButtonBar&, juce::Graphics&, int w, int h) override;
    void drawScrollbar(juce::Graphics&, juce::ScrollBar&, int x, int y, int width, int height, bool vertical,
                       int thumbStart, int thumbSize, bool over, bool down) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawLinearSlider(juce::Graphics&, int x, int y, int width, int height, float pos, float min, float max,
                          juce::Slider::SliderStyle, juce::Slider&) override;
    void drawTooltip(juce::Graphics&, const juce::String& text, int width, int height) override;
    /// Measured with the same (scaled) font and wrapping as drawTooltip, so
    /// the text is never cut, at any interface scale.
    juce::Rectangle<int> getTooltipBounds(const juce::String& text, juce::Point<int> screenPos,
                                          juce::Rectangle<int> parentArea) override;
    /// Every default-font text (dialogs, labels, editors) uses the embedded Inter.
    juce::Typeface::Ptr getTypefaceForFont(const juce::Font&) override;

    // Window title bar of the standalone application.
    void drawDocumentWindowTitleBar(juce::DocumentWindow&, juce::Graphics&, int w, int h, int titleSpaceX,
                                    int titleSpaceW, const juce::Image* icon, bool drawTitleTextOnLeft) override;
    juce::Button* createDocumentWindowButton(int buttonType) override;
    void positionDocumentWindowButtons(juce::DocumentWindow&, int titleBarX, int titleBarY, int titleBarW,
                                       int titleBarH, juce::Button* minimiseButton, juce::Button* maximiseButton,
                                       juce::Button* closeButton, bool positionTitleBarButtonsOnLeft) override;
private:
    float fixedScale_ = 0.0f;
};

} // namespace lm::theme
