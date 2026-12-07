// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Custom standalone application (JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1).
// Differences from the default JUCE wrapper:
//  - audio input is NOT muted by default (a meter must hear its input; the
//    user can still enable muting in Options > Audio/MIDI settings);
//  - the device's xrun counter is connected to the processor so dropouts are
//    shown in the status bar and written to the log;
//  - a crash handler writes a stack trace to the local log;
//  - the window title bar is drawn by the interface theme (Windows snap
//    layouts, Aero Snap and double-click to maximise are kept);
//  - optional icon in the notification area, and closing the window can keep
//    the application running in the background (Settings > General).

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>

#include "Log.h"
#include "LoopbackInput.h"
#include "PluginProcessor.h"
#include "UiSnapshot.h"
#include "ui/MeterOptions.h"
#include "ui/Theme.h"

#include <cstdio>

#if JucePlugin_Build_Standalone

namespace lm {

/// Main window: closing it either ends the application or, when the user
/// allows it, only hides it (the measurement goes on).
class MainWindow final : public juce::StandaloneFilterWindow {
public:
    using juce::StandaloneFilterWindow::StandaloneFilterWindow;

    void closeButtonPressed() override
    {
        if (ui::meterOptions().closeToTray) {
            pluginHolder->savePluginState();
            setVisible(false);
            log::info("window closed: running in the background");
            return;
        }
        juce::StandaloneFilterWindow::closeButtonPressed();
    }

    void showAgain()
    {
        setVisible(true);
        if (isMinimised())
            setMinimised(false);
        toFront(true);
    }
};

/// Icon in the notification area: click to show the window, right-click for the menu.
class TrayIcon final : public juce::SystemTrayIconComponent {
public:
    explicit TrayIcon(MainWindow& window) : window_(window)
    {
        const auto image = theme::renderLogo(64);
        setIconImage(image, image);
        setIconTooltip(LM_PRODUCT_NAME);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (!e.mods.isPopupMenu()) {
            window_.showAgain();
            return;
        }
        juce::Process::makeForegroundProcess();
        juce::PopupMenu menu;
        menu.setLookAndFeel(&window_.getLookAndFeel()); // themed like the window
        menu.addItem(1, TRANS("Show") + " " + LM_PRODUCT_NAME);
        menu.addSeparator();
        menu.addItem(2, TRANS("Quit"));
        juce::Component::SafePointer<TrayIcon> safe(this);
        menu.showMenuAsync(juce::PopupMenu::Options(), [safe](int result) {
            if (safe == nullptr)
                return;
            if (result == 1)
                safe->window_.showAgain();
            else if (result == 2)
                juce::JUCEApplicationBase::getInstance()->systemRequestedQuit();
        });
    }

private:
    MainWindow& window_;
};

class StandaloneApp final : public juce::JUCEApplication, private juce::Timer {
public:
    StandaloneApp()
    {
        juce::PropertiesFile::Options options;
        options.applicationName = JucePlugin_Name;
        options.filenameSuffix = ".settings";
        options.osxLibrarySubFolder = "Application Support";
#if JUCE_LINUX || JUCE_BSD
        options.folderName = "~/.config/" JucePlugin_Name;
#else
        options.folderName = JucePlugin_Name;
#endif
        properties_.setStorageParameters(options);
    }

    const juce::String getApplicationName() override { return JucePlugin_Name; }
    const juce::String getApplicationVersion() override { return JucePlugin_VersionString; }
    bool moreThanOneInstanceAllowed() override { return true; }
    void anotherInstanceStarted(const juce::String&) override {}

    void initialise(const juce::String& commandLine) override
    {
        log::open("standalone");
        juce::SystemStats::setApplicationCrashHandler(&StandaloneApp::onCrash);

        // Developer tool: render the UI to PNG files and exit (no audio device).
        if (commandLine.contains("--render-ui")) {
            runUiSnapshot(commandLine, [this](int code) {
                setApplicationReturnValue(code);
                quit();
            });
            return;
        }

        // Diagnostic: list every driver type, device and loopback output found on
        // this computer (stdout and the log), then exit.
        if (commandLine.contains("--list-devices")) {
            listDevices();
            quit();
            return;
        }

        auto* settings = properties_.getUserSettings();
        if (settings != nullptr && !settings->containsKey("shouldMuteInput"))
            settings->setValue("shouldMuteInput", false);

        if (juce::Desktop::getInstance().getDisplays().displays.isEmpty()) {
            log::error("no display available; the application cannot start");
            quit();
            return;
        }

        window_ = std::make_unique<MainWindow>(
            getApplicationName(), theme::colours::background,
            std::make_unique<juce::StandalonePluginHolder>(settings, false));

        // Title bar drawn by the theme, so it matches the interface. JUCE reports
        // the caption, the buttons and the borders to Windows, which keeps the
        // snap layouts on the maximise button, Aero Snap and double-click to
        // maximise. The window is resizable (the editor scales to any size).
        window_->setLookAndFeel(&lookAndFeel_);
        window_->setUsingNativeTitleBar(false);
        window_->setTitleBarButtonsRequired(juce::DocumentWindow::allButtons, false);
        window_->setTitleBarHeight(32);
        window_->setResizable(true, false);

        // One settings entry point only: the gear button of the editor (it opens the
        // audio device settings too), so the wrapper's "Options" title-bar button is hidden.
        for (auto* child : window_->getChildren())
            if (auto* button = dynamic_cast<juce::TextButton*>(child); button != nullptr && button->getName() == "Options")
                button->setVisible(false);

        auto* holder = window_->getPluginHolder();
        if (auto* processor = dynamic_cast<MeterProcessor*>(holder->processor.get())) {
            auto* deviceManager = &holder->deviceManager;
            processor->setXrunSource([deviceManager] {
                auto* device = deviceManager->getCurrentAudioDevice();
                return device != nullptr ? device->getXRunCount() : -1;
            });
            processor->setAudioSettingsLauncher([holder] { holder->showAudioSettingsDialog(); });
            processor->setDeviceManager(&holder->deviceManager); // the editor picks it up on its next tick
        }

        if (auto* device = holder->deviceManager.getCurrentAudioDevice())
            log::info("audio device: " + device->getTypeName() + " / " + device->getName() + ", " +
                      juce::String(device->getCurrentSampleRate(), 0) + " Hz, buffer " +
                      juce::String(device->getCurrentBufferSizeSamples()) + " samples, latency in/out " +
                      juce::String(device->getInputLatencyInSamples()) + "/" +
                      juce::String(device->getOutputLatencyInSamples()) + " samples");
        else
            log::warning("no audio device could be opened");

        window_->setVisible(true);
        updateTrayIcon();
        startTimer(500); // follows the notification-area options
    }

    void shutdown() override
    {
        stopTimer();
        tray_ = nullptr;
        if (window_ != nullptr)
            if (auto* processor = dynamic_cast<MeterProcessor*>(window_->getAudioProcessor()))
            {
                processor->setXrunSource({});
                processor->setAudioSettingsLauncher({});
                processor->setDeviceManager(nullptr);
            }
        if (window_ != nullptr)
            window_->setLookAndFeel(nullptr);
        window_ = nullptr;
        properties_.saveIfNeeded();
        log::info("application closed");
        log::close();
    }

    void systemRequestedQuit() override
    {
        if (window_ != nullptr)
            window_->pluginHolder->savePluginState();

        if (juce::ModalComponentManager::getInstance()->cancelAllModalComponents()) {
            juce::Timer::callAfterDelay(100, [] {
                if (auto* app = juce::JUCEApplicationBase::getInstance())
                    app->systemRequestedQuit();
            });
        } else {
            quit();
        }
    }

private:
    void timerCallback() override
    {
        if (const int generation = ui::meterOptionsGeneration(); generation != optionsGeneration_) {
            optionsGeneration_ = generation;
            updateTrayIcon();
        }
    }

    void updateTrayIcon()
    {
        const auto& o = ui::meterOptions();
        const bool wanted = window_ != nullptr && (o.trayIcon || o.closeToTray);
        if (wanted && tray_ == nullptr)
            tray_ = std::make_unique<TrayIcon>(*window_);
        else if (!wanted && tray_ != nullptr)
            tray_ = nullptr;
        // Never leave a hidden window without a way back.
        if (tray_ == nullptr && window_ != nullptr && !window_->isVisible())
            window_->showAgain();
    }

    static void listDevices()
    {
        juce::String out;
        juce::AudioDeviceManager manager;
        for (auto* type : manager.getAvailableDeviceTypes()) {
            type->scanForDevices();
            out << "[" << type->getTypeName() << "]\n";
            for (const auto& name : type->getDeviceNames(true))
                out << "  input:  " << name << "\n";
            for (const auto& name : type->getDeviceNames(false))
                out << "  output: " << name << "\n";
        }
        out << "[Loopback]\n";
        for (const auto& e : LoopbackInput::endpoints())
            out << "  output: " << e.name << (e.isDefault ? "  (default)" : "") << "\n";
        log::info("device list:\n" + out);
        std::fputs(out.toRawUTF8(), stdout);
        std::fflush(stdout);
    }

    static void onCrash(void*)
    {
        log::error("fatal error; stack trace:\n" + juce::SystemStats::getStackBacktrace());
    }

    juce::ApplicationProperties properties_;
    theme::LookAndFeel lookAndFeel_; // outlives the window
    std::unique_ptr<MainWindow> window_;
    std::unique_ptr<TrayIcon> tray_;
    int optionsGeneration_ = -1;
};

} // namespace lm

JUCE_CREATE_APPLICATION_DEFINE(lm::StandaloneApp)

#endif
