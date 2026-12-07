// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "Theme.h"
#include "Widgets.h"

#include <functional>
#include <memory>
#include <vector>

namespace lm::ui {

/// Preference keys stored in AppSettings.
namespace prefs {
inline constexpr const char* radarSeconds = "radarSeconds";
inline constexpr const char* loudOffsetLu = "loudOffsetLu";
inline constexpr const char* viewMode = "viewMode"; // "live" | "file"
inline constexpr const char* admLayout = "admLayout"; // BS.2051 layout for ADM rendering
inline constexpr const char* liveInput = "liveInput"; // "" = audio device, "loopback:<output>", else OBS source name
inline constexpr const char* mainView = "mainView"; // ui::MainView index
inline constexpr const char* monitorVolume = "monitorVolume"; // 0..1
inline constexpr const char* settingsTab = "settingsTab"; // last tab opened in the settings dialog
} // namespace prefs

/// One tab of the settings dialog: rows of "label  [controls]  (?)".
class FormPage final : public juce::Component {
public:
    /// Takes ownership of a control and returns it.
    template <class C>
    C& own(std::unique_ptr<C> c)
    {
        auto& ref = *c;
        addAndMakeVisible(ref);
        owned_.push_back(std::move(c));
        return ref;
    }
    /// Adds a row. `widths` gives each control's width (0 = the rest of the row).
    void addRow(const juce::String& label, std::vector<juce::Component*> controls, std::vector<int> widths,
                const juce::String& help = {});
    void addSpacer(int height = 8);
    /// Free-form component under the rows (about text, buttons).
    void addFooter(juce::Component& c, int height);
    [[nodiscard]] int preferredHeight() const;
    void resized() override;

private:
    struct Row {
        std::unique_ptr<juce::Label> label;
        std::vector<juce::Component*> controls;
        std::vector<int> widths;
        std::unique_ptr<HelpBadge> help;
        int height = 30;
        juce::Component* footer = nullptr;
    };
    std::vector<std::unique_ptr<juce::Component>> owned_;
    std::vector<Row> rows_;
};

/// Settings panel shown in a dialog window.
class SettingsView final : public juce::Component {
public:
    struct Callbacks {
        std::function<void()> onLanguageChanged;
        std::function<void()> onRadarChanged;
        std::function<void()> openAudioSettings; ///< null in plug-ins
    };

    explicit SettingsView(Callbacks callbacks);
    ~SettingsView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    /// Tabs (used by the UI snapshot tool).
    [[nodiscard]] int numPages() const { return tabs_.getNumTabs(); }
    void showPage(int index) { tabs_.setCurrentTabIndex(index); }

private:
    void buildGeneral(FormPage& page);
    void buildMeters(FormPage& page);
    void buildReadouts(FormPage& page);
    void buildCustomStandard(FormPage& page);
    void buildDownmix(FormPage& page);
    void buildAnalysers(FormPage& page);
    void savedStandardAction(int action, int selected);
    /// (Re)creates every tab from the current settings.
    void buildPages(int currentTab);
    /// Asks, then puts every option back to its default value.
    void restoreDefaults();

    /// Tabbed pages that report the tab the user opens (it is remembered).
    class Tabs final : public juce::TabbedComponent {
    public:
        Tabs() : juce::TabbedComponent(juce::TabbedButtonBar::TabsAtTop) {}
        std::function<void(int)> onTabChanged;
        void currentTabChanged(int index, const juce::String&) override
        {
            if (onTabChanged)
                onTabChanged(index);
        }
    };

    theme::LookAndFeel lookAndFeel_;
    Callbacks callbacks_;
    juce::TooltipWindow tooltips_{this, 500}; // the dialog is its own window
    Tabs tabs_;
    juce::TextButton restoreButton_;
    std::vector<std::function<void()>> customRefreshers_; ///< reload the custom standard controls
    std::function<void()> refreshSavedList_;
    std::unique_ptr<juce::FileChooser> chooser_;
};

/// Opens the settings dialog (non-modal, one at a time).
void showSettingsDialog(juce::Component& parent, SettingsView::Callbacks callbacks);

} // namespace lm::ui
