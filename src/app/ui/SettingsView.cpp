// SPDX-License-Identifier: AGPL-3.0-or-later
#include "SettingsView.h"

#include "../AppSettings.h"
#include "../Localisation.h"
#include "../Log.h"
#include "../Reports.h"
#include "../media/AdmRenderer.h"
#include "../media/MediaPool.h"
#include "MeterOptions.h"
#include "Theme.h"
#include "Widgets.h"

namespace lm::ui {

using namespace theme::colours;

namespace {
const std::array<std::pair<double, const char*>, 6> kRadarSpeeds{
    {{60.0, "1 min"}, {300.0, "5 min"}, {900.0, "15 min"}, {3600.0, "1 h"}, {14400.0, "4 h"}, {86400.0, "24 h"}}};

constexpr int kLabelWidth = 340;
constexpr int kRowGap = 8;

void styleLabel(juce::Label& l, bool dim = false)
{
    l.setFont(theme::fontPx(theme::type::control));
    l.setColour(juce::Label::textColourId, dim ? textDim : text);
}

/// Changes one field of the display options and stores them.
void editOptions(const std::function<void(MeterOptions&)>& change)
{
    auto o = meterOptions();
    change(o);
    setMeterOptions(o);
}

void editCustom(const std::function<void(loudness::LoudnessStandard&)>& change)
{
    auto s = customStandard();
    change(s);
    setCustomStandard(s);
}

std::unique_ptr<ListComboBox> makeCombo(const juce::StringArray& items, int selectedIndex,
                                          std::function<void(int)> onChange)
{
    auto box = std::make_unique<ListComboBox>();
    for (int i = 0; i < items.size(); ++i)
        box->addItem(items[i], i + 1);
    box->setSelectedId(selectedIndex + 1, juce::dontSendNotification);
    auto* raw = box.get();
    box->onChange = [raw, cb = std::move(onChange)] {
        if (raw->getSelectedId() > 0)
            cb(raw->getSelectedId() - 1);
    };
    return box;
}

std::unique_ptr<juce::Slider> makeSlider(double min, double max, double step, double value, const juce::String& suffix,
                                         std::function<void(double)> onChange)
{
    auto s = std::make_unique<juce::Slider>(juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight);
    s->setTextBoxStyle(juce::Slider::TextBoxRight, false, 78, 22);
    s->setRange(min, max, step);
    s->setTextValueSuffix(suffix);
    s->setValue(value, juce::dontSendNotification);
    auto* raw = s.get();
    s->onValueChange = [raw, cb = std::move(onChange)] { cb(raw->getValue()); };
    return s;
}

std::unique_ptr<juce::ToggleButton> makeToggle(const juce::String& text, bool state, std::function<void(bool)> onChange)
{
    auto t = std::make_unique<juce::ToggleButton>(text);
    t->setToggleState(state, juce::dontSendNotification);
    auto* raw = t.get();
    t->onClick = [raw, cb = std::move(onChange)] { cb(raw->getToggleState()); };
    return t;
}

/// Index of `value` in `choices` (nearest).
int indexOf(const std::vector<double>& choices, double value)
{
    int best = 0;
    for (size_t i = 0; i < choices.size(); ++i)
        if (std::abs(choices[i] - value) < std::abs(choices[static_cast<size_t>(best)] - value))
            best = static_cast<int>(i);
    return best;
}

juce::StringArray secondsLabels(const std::vector<double>& choices, const juce::String& zero)
{
    juce::StringArray out;
    for (double v : choices)
        out.add(v < 0.0 ? TRANS("Until reset") : (v == 0.0 ? zero : juce::String(v, v < 1.0 ? 1 : 0) + " s"));
    return out;
}
} // namespace

//==============================================================================
void FormPage::addRow(const juce::String& label, std::vector<juce::Component*> controls, std::vector<int> widths,
                      const juce::String& help)
{
    Row row;
    row.label = std::make_unique<juce::Label>();
    row.label->setText(label, juce::dontSendNotification);
    styleLabel(*row.label);
    addAndMakeVisible(*row.label);
    row.controls = std::move(controls);
    row.widths = std::move(widths);
    for (auto* c : row.controls)
        addAndMakeVisible(c);
    if (help.isNotEmpty()) {
        row.help = std::make_unique<HelpBadge>(help);
        addAndMakeVisible(*row.help);
    }
    rows_.push_back(std::move(row));
}

void FormPage::addSpacer(int height)
{
    Row row;
    row.height = height;
    rows_.push_back(std::move(row));
}

void FormPage::addFooter(juce::Component& c, int height)
{
    Row row;
    row.height = height;
    row.footer = &c;
    addAndMakeVisible(c);
    rows_.push_back(std::move(row));
}

int FormPage::preferredHeight() const
{
    int h = 28;
    for (const auto& r : rows_)
        h += r.height + kRowGap;
    return h;
}

void FormPage::resized()
{
    auto area = getLocalBounds().reduced(16, 14);
    for (auto& row : rows_) {
        auto r = area.removeFromTop(row.height);
        area.removeFromTop(kRowGap);
        if (row.footer != nullptr) {
            row.footer->setBounds(r);
            continue;
        }
        if (row.label == nullptr)
            continue;
        auto labelArea = r.removeFromLeft(kLabelWidth);
        row.label->setBounds(labelArea);
        if (row.help != nullptr) {
            // The "(?)" sits right after the label text.
            const auto textWidth = juce::roundToInt(
                juce::TextLayout::getStringWidth(row.label->getFont(), row.label->getText()) + 10.0f);
            row.help->setBounds(labelArea.getX() + juce::jmin(textWidth, labelArea.getWidth() - 26),
                                r.getCentreY() - 11, 22, 22);
        }
        for (size_t i = 0; i < row.controls.size(); ++i) {
            const int w = i < row.widths.size() ? row.widths[i] : 0;
            if (w > 0) {
                row.controls[i]->setBounds(r.removeFromLeft(juce::jmin(w, r.getWidth())));
            } else {
                // The rest of the row, minus the fixed controls that follow.
                int after = 0;
                for (size_t k = i + 1; k < row.controls.size(); ++k)
                    after += (k < row.widths.size() ? row.widths[k] : 0) + 8;
                row.controls[i]->setBounds(r.removeFromLeft(juce::jmax(0, r.getWidth() - after)));
            }
            r.removeFromLeft(8);
        }
    }
}

//==============================================================================
SettingsView::SettingsView(Callbacks callbacks) : callbacks_(std::move(callbacks))
{
    lookAndFeel_.setFixedScale(1.0f); // fixed-size dialog
    setLookAndFeel(&lookAndFeel_);
    tabs_.setTabBarDepth(36);
    tabs_.setOutline(0);
    tabs_.setIndent(0);
    addAndMakeVisible(tabs_);

    restoreButton_.setButtonText(TRANS("Restore defaults"));
    restoreButton_.setTooltip(TRANS("Put every option of this dialog back to its default value. The language, the "
                                    "audio device, the custom standard and the saved standards are kept."));
    restoreButton_.onClick = [this] { restoreDefaults(); };
    addAndMakeVisible(restoreButton_);

    const juce::SharedResourcePointer<AppSettings> settings;
    buildPages(static_cast<int>(settings->getDouble(prefs::settingsTab, 0.0)));
    tabs_.onTabChanged = [](int index) {
        const juce::SharedResourcePointer<AppSettings> s;
        s->set(prefs::settingsTab, index);
    };
}

void SettingsView::buildPages(int currentTab)
{
    tabs_.clearTabs();
    customRefreshers_.clear();
    refreshSavedList_ = nullptr;
    const auto tabColour = juce::Colours::transparentBlack;

    struct PageDef {
        juce::String name;
        void (SettingsView::*build)(FormPage&);
    };
    const PageDef pages[] = {{TRANS("General"), &SettingsView::buildGeneral},
                             {TRANS("Meters"), &SettingsView::buildMeters},
                             {TRANS("Readouts"), &SettingsView::buildReadouts},
                             {TRANS("Custom standard"), &SettingsView::buildCustomStandard},
                             {TRANS("Downmix"), &SettingsView::buildDownmix},
                             {TRANS("Analysers"), &SettingsView::buildAnalysers}};
    int height = 0;
    for (const auto& p : pages) {
        auto* page = new FormPage();
        (this->*p.build)(*page);
        height = juce::jmax(height, page->preferredHeight());
        tabs_.addTab(p.name, tabColour, page, true);
    }
    tabs_.setCurrentTabIndex(juce::jlimit(0, tabs_.getNumTabs() - 1, currentTab), false);
    setSize(760, juce::jmax(460, height + 36 + 24 + 48));
}

void SettingsView::restoreDefaults()
{
    juce::Component::SafePointer<SettingsView> safe(this);
    juce::AlertWindow::showOkCancelBox(
        juce::MessageBoxIconType::QuestionIcon, TRANS("Restore defaults"),
        TRANS("Put every option back to its default value?") + "\n\n" +
            TRANS("The language, the audio device, the custom standard and the saved standards are kept."),
        TRANS("Restore defaults"), TRANS("Cancel"), this, juce::ModalCallbackFunction::create([safe](int result) {
            if (result == 0 || safe == nullptr)
                return;
            setMeterOptions(MeterOptions{});
            const juce::SharedResourcePointer<AppSettings> s;
            s->set(prefs::radarSeconds, 300.0);
            s->set(prefs::loudOffsetLu, 8.0);
            if (safe->callbacks_.onRadarChanged)
                safe->callbacks_.onRadarChanged();
            safe->buildPages(safe->tabs_.getCurrentTabIndex());
        }));
}

SettingsView::~SettingsView() { setLookAndFeel(nullptr); }

void SettingsView::buildGeneral(FormPage& page)
{
    const juce::SharedResourcePointer<AppSettings> settings;

    // Language.
    {
        juce::StringArray names;
        int selected = 0;
        for (size_t i = 0; i < i18n::languages().size(); ++i) {
            names.add(juce::String::fromUTF8(i18n::languages()[i].nativeName));
            if (i18n::current() == i18n::languages()[i].code)
                selected = static_cast<int>(i);
        }
        auto& box = page.own(makeCombo(names, selected, [this](int index) {
            const juce::String code = i18n::languages()[static_cast<size_t>(index)].code;
            i18n::apply(code);
            const juce::SharedResourcePointer<AppSettings> s;
            s->setLanguage(code);
            if (callbacks_.onLanguageChanged)
                callbacks_.onLanguageChanged();
        }));
        page.addRow(TRANS("Language"), {&box}, {0});
    }

    // Audio device.
    {
        auto& button = page.own(std::make_unique<juce::TextButton>(TRANS("Audio device settings...")));
        button.setEnabled(static_cast<bool>(callbacks_.openAudioSettings));
        button.setTooltip(callbacks_.openAudioSettings ? TRANS("Interface, driver (WASAPI, ASIO, ...), channels and "
                                                               "buffer size; virtual and loopback devices included")
                                                       : TRANS("In a plug-in, audio comes from the host track"));
        button.onClick = [this] {
            if (callbacks_.openAudioSettings)
                callbacks_.openAudioSettings();
        };
        page.addRow(TRANS("Audio input and output (live mode)"), {&button}, {240});
    }

    // ADM rendering layout.
    {
        juce::StringArray names;
        int selected = 0;
        const auto current = media::admRenderLayout();
        int i = 0;
        for (const auto& l : media::admLayouts()) {
            names.add(juce::String(l.label) + "  (BS.2051 " + l.id + ")");
            if (current == l.id)
                selected = i;
            ++i;
        }
        auto& box = page.own(makeCombo(names, selected, [](int index) {
            const juce::String id = media::admLayouts()[static_cast<size_t>(index)].id;
            media::setAdmRenderLayout(id);
            const juce::SharedResourcePointer<AppSettings> s;
            s->set(prefs::admLayout, id);
        }));
        box.setEnabled(media::admRenderingAvailable());
        box.setTooltip(TRANS("Loudspeaker layout used to render object-based ADM files (ITU-R BS.2127) "
                             "before they are measured"));
        page.addRow(TRANS("ADM files: render to"), {&box}, {260},
                    TRANS("ADM (Audio Definition Model, ITU-R BS.2076) describes immersive audio inside BWF/WAV "
                          "files. Object-based programmes have no fixed channels, so they cannot be measured "
                          "directly: they are first rendered (ITU-R BS.2127) to the loudspeaker layout chosen "
                          "here (ITU-R BS.2051), then measured like any multichannel file. Choose the layout of "
                          "your delivery: 2.0 stereo, 5.1, 5.1.4, 7.1.4, 9.1.4 or 22.2. Ordinary channel-based "
                          "files are not affected."));
    }

    // Live measurement log (CSV) and file reports.
    {
        const std::vector<double> choices{0.1, 1.0, 10.0};
        auto& box = page.own(makeCombo({"100 ms", "1 s", "10 s"}, indexOf(choices, meterOptions().logIntervalSeconds),
                                       [choices](int i) {
                                           editOptions([&](MeterOptions& m) { m.logIntervalSeconds = choices[static_cast<size_t>(i)]; });
                                       }));
        page.addRow(TRANS("Measurement log: one row every"), {&box}, {110},
                    TRANS("The Log button (bottom bar, live mode) records the readings in a CSV file while it is on: "
                          "time, momentary, short-term, integrated, loudness range, true-peak max, sliding loudness, "
                          "downmix deviation, overs and unders. File reports (Export, file mode) go to "
                          "Documents\\LOUDNA by default. Nothing is sent anywhere."));

        auto& path = page.own(std::make_unique<juce::Label>());
        styleLabel(path, true);
        path.setMinimumHorizontalScale(1.0f);
        auto showPath = [safe = juce::Component::SafePointer<juce::Label>(&path)] {
            if (safe == nullptr)
                return; // the dialog was closed while the folder chooser was open
            const auto dir = report::logFolder();
            // The end of the path matters most: long paths are cut at the start.
            auto shown = dir.getFullPathName();
            if (shown.length() > 60)
                shown = juce::String(juce::CharPointer_UTF8("\xe2\x80\xa6")) + shown.getLastCharacters(59);
            safe->setText(shown, juce::dontSendNotification);
            safe->setTooltip(dir.getFullPathName());
        };
        showPath();
        auto& choose = page.own(std::make_unique<juce::TextButton>(TRANS("Choose...")));
        choose.setTooltip(TRANS("Choose the folder where the measurement logs are saved"));
        choose.onClick = [this, showPath] {
            chooser_ = std::make_unique<juce::FileChooser>(TRANS("Folder for the measurement logs"), report::logFolder());
            chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                  [showPath](const juce::FileChooser& fc) {
                                      const auto dir = fc.getResult();
                                      if (dir == juce::File())
                                          return;
                                      editOptions([&](MeterOptions& m) { m.logFolder = dir.getFullPathName(); });
                                      showPath();
                                  });
        };
        auto& reset = page.own(std::make_unique<juce::TextButton>(TRANS("Default")));
        reset.setTooltip(TRANS("Back to Documents\\LOUDNA\\Logs"));
        reset.onClick = [showPath] {
            editOptions([](MeterOptions& m) { m.logFolder = {}; });
            showPath();
        };
        auto& open = page.own(std::make_unique<juce::TextButton>(TRANS("Open")));
        open.setTooltip(TRANS("Open the folder"));
        open.onClick = [] {
            const auto dir = report::logFolder();
            dir.createDirectory();
            dir.startAsProcess();
        };
        page.addRow(TRANS("Measurement log folder"), {&choose, &reset, &open}, {120, 100, 90},
                    TRANS("Where the Log button saves its CSV files. By default: Documents\\LOUDNA\\Logs. "
                          "The folder is created when the first log starts."));
        page.addRow({}, {&path}, {0});
    }

    // File mode: files analysed at the same time.
    {
        juce::StringArray counts;
        for (int i = 1; i <= media::MediaPool::kMaxWorkers; ++i)
            counts.add(juce::String(i));
        auto& box = page.own(makeCombo(counts, meterOptions().maxAnalyses - 1, [](int i) {
            editOptions([i](MeterOptions& m) { m.maxAnalyses = i + 1; });
        }));
        box.setTooltip(TRANS("How many files of the media pool are analysed at the same time"));
        page.addRow(TRANS("File mode: simultaneous analyses"), {&box}, {80},
                    TRANS("Number of files of the media pool analysed at the same time. More analyses finish a long "
                          "list sooner but use more processor cores, memory and disk; on a laptop or while recording, "
                          "keep 1 or 2."));
    }

    // Standalone application: notification area and closing the window.
    if (juce::JUCEApplicationBase::isStandaloneApp()) {
        auto& tray = page.own(makeToggle(TRANS("Show"), meterOptions().trayIcon || meterOptions().closeToTray, [](bool) {}));
        page.addRow(TRANS("Icon in the notification area"), {&tray}, {120},
                    TRANS("An icon next to the clock: click it to show the window; right-click for the menu "
                          "(show, quit)."));
        auto& background = page.own(makeToggle(TRANS("Keep running in the background"), meterOptions().closeToTray,
                                               [](bool) {}));
        // Keep the two switches consistent on screen.
        auto* trayPtr = &tray;
        auto* backgroundPtr = &background;
        tray.onClick = [trayPtr, backgroundPtr] {
            const bool on = trayPtr->getToggleState();
            editOptions([on](MeterOptions& m) {
                m.trayIcon = on;
                if (!on)
                    m.closeToTray = false;
            });
            if (!on)
                backgroundPtr->setToggleState(false, juce::dontSendNotification);
        };
        background.onClick = [trayPtr, backgroundPtr] {
            const bool on = backgroundPtr->getToggleState();
            editOptions([on](MeterOptions& m) {
                m.closeToTray = on;
                if (on)
                    m.trayIcon = true;
            });
            if (on)
                trayPtr->setToggleState(true, juce::dontSendNotification);
        };
        page.addRow(TRANS("When the window is closed"), {&background}, {260},
                    TRANS("Closing the window hides it and the measurement goes on: live input, measurement log and "
                          "file analyses. Show it again from the notification area icon; choose Quit there to end "
                          "the application. When this is off, closing the window ends the application."));
    }

    // Diagnostic log.
    {
        auto& button = page.own(std::make_unique<juce::TextButton>(TRANS("Open log folder")));
        button.onClick = [] {
            const auto dir = log::directory();
            dir.createDirectory();
            dir.startAsProcess();
        };
        page.addRow(TRANS("Diagnostic log"), {&button}, {160});
    }

    page.addSpacer(10);
    auto& about = page.own(std::make_unique<juce::Label>());
    styleLabel(about, true);
    about.setJustificationType(juce::Justification::topLeft);
    about.setText(juce::String(LM_PRODUCT_NAME) + " " + LM_VERSION_STRING + "\n" +
                      TRANS("Free software under the GNU AGPL v3 or later. No data is collected or transmitted."),
                  juce::dontSendNotification);
    page.addFooter(about, 48);

    auto& licence = page.own(std::make_unique<juce::TextButton>(TRANS("Licence and terms")));
    licence.onClick = [] {
        const auto exeDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
        const auto legal = exeDir.getChildFile("legal");
        if (legal.isDirectory())
            legal.startAsProcess();
        else
            juce::URL("https://www.gnu.org/licenses/agpl-3.0.html").launchInDefaultBrowser();
    };
    struct Holder final : juce::Component {
        juce::Component* child = nullptr;
        void resized() override { child->setBounds(getLocalBounds().removeFromLeft(180)); }
    };
    auto& holder = page.own(std::make_unique<Holder>());
    holder.child = &licence;
    holder.addAndMakeVisible(licence);
    page.addFooter(holder, 30);
}

void SettingsView::buildMeters(FormPage& page)
{
    const juce::SharedResourcePointer<AppSettings> settings;
    const auto& o = meterOptions();

    {
        auto& box = page.own(makeCombo({"LUFS", "LKFS", TRANS("LU (relative to the target)")}, static_cast<int>(o.unit),
                                       [](int i) { editOptions([i](MeterOptions& m) { m.unit = static_cast<LoudnessUnit>(i); }); }));
        page.addRow(TRANS("Loudness unit"), {&box}, {240},
                    TRANS("LUFS (EBU) and LKFS (ITU / ATSC) are two names for the same measurement. LU shows every "
                          "loudness relative to the target of the standard: 0 LU is on target."));
    }
    {
        const double current = settings->getDouble(prefs::radarSeconds, 300.0);
        juce::StringArray names;
        std::vector<double> values;
        for (const auto& [seconds, name] : kRadarSpeeds) {
            names.add(name);
            values.push_back(seconds);
        }
        auto& box = page.own(makeCombo(names, indexOf(values, current), [this](int i) {
            const juce::SharedResourcePointer<AppSettings> s;
            s->set(prefs::radarSeconds, kRadarSpeeds[static_cast<size_t>(i)].first);
            if (callbacks_.onRadarChanged)
                callbacks_.onRadarChanged();
        }));
        page.addRow(TRANS("Radar: time per revolution"), {&box}, {140});
    }
    {
        auto& slider = page.own(makeSlider(3.0, 12.0, 1.0, o.radarResolutionLu, " LU", [](double v) {
            editOptions([v](MeterOptions& m) { m.radarResolutionLu = v; });
        }));
        page.addRow(TRANS("Radar: LU between rings"), {&slider}, {0},
                    TRANS("Distance between two rings of the radar. The radar shows 6 rings below the target and 2 "
                          "above it: 6 LU covers -36 to +12 LU, 3 LU zooms in on -18 to +6 LU."));
    }
    {
        auto& box = page.own(makeCombo({"+9 LU", "+18 LU"}, o.momentaryRangeLu < 13.5 ? 0 : 1, [](int i) {
            editOptions([i](MeterOptions& m) { m.momentaryRangeLu = i == 0 ? 9.0 : 18.0; });
        }));
        page.addRow(TRANS("Radar: momentary dial range"), {&box}, {140},
                    TRANS("Level at 3 o'clock on the outer dial (the target is at 12 o'clock). +9 LU spreads the "
                          "scale for programmes kept close to the target."));
    }
    {
        auto& slider = page.own(makeSlider(2.0, 15.0, 1.0, settings->getDouble(prefs::loudOffsetLu, 8.0), " LU", [this](double v) {
            const juce::SharedResourcePointer<AppSettings> s;
            s->set(prefs::loudOffsetLu, v);
            if (callbacks_.onRadarChanged)
                callbacks_.onRadarChanged();
        }));
        page.addRow(TRANS("\"Loud\" lamp: momentary above target by"), {&slider}, {0});
    }
    {
        auto& box = page.own(makeCombo({TRANS("Short-term (S)"), TRANS("Momentary (M)")}, o.loudnessMaxMomentary ? 1 : 0,
                                       [](int i) { editOptions([i](MeterOptions& m) { m.loudnessMaxMomentary = i == 1; }); }));
        page.addRow(TRANS("\"Loudness max\" readout"), {&box}, {200});
    }
    {
        auto& level = page.own(makeSlider(-12.0, 0.0, 0.5, o.peakAlertDbtp, " dBTP", [](double v) {
            editOptions([v](MeterOptions& m) { m.peakAlertDbtp = v; });
        }));
        level.setEnabled(o.peakAlert == PeakAlertMode::Level);
        auto* levelPtr = &level;
        auto& mode = page.own(makeCombo({TRANS("Standard limit"), TRANS("Level"), TRANS("Off")}, static_cast<int>(o.peakAlert),
                                        [levelPtr](int i) {
                                            levelPtr->setEnabled(i == 1);
                                            editOptions([i](MeterOptions& m) { m.peakAlert = static_cast<PeakAlertMode>(i); });
                                        }));
        page.addRow(TRANS("\"Peak\" lamp and peak meter mark"), {&mode, &level}, {150, 0},
                    TRANS("True-peak level that lights the Peak lamp and is marked on the peak meters: the limit of "
                          "the selected standard, a level of your choice, or off."));
    }
    {
        const std::vector<double> choices{0.0, 1.0, 2.0, 5.0, 10.0, -1.0};
        auto& box = page.own(makeCombo(secondsLabels(choices, TRANS("While over")), indexOf(choices, o.peakAlertHoldSeconds),
                                       [choices](int i) {
                                           editOptions([&](MeterOptions& m) { m.peakAlertHoldSeconds = choices[static_cast<size_t>(i)]; });
                                       }));
        page.addRow(TRANS("\"Peak\" lamp hold"), {&box}, {150});
    }
    {
        const std::vector<double> choices{0.0, 1.0, 2.0, 3.0, 5.0, 10.0, -1.0};
        auto& box = page.own(makeCombo(secondsLabels(choices, TRANS("Off")), indexOf(choices, o.peakHoldSeconds),
                                       [choices](int i) {
                                           editOptions([&](MeterOptions& m) { m.peakHoldSeconds = choices[static_cast<size_t>(i)]; });
                                       }));
        page.addRow(TRANS("Peak meters: hold time"), {&box}, {150});
    }
    {
        auto& toggle = page.own(makeToggle(TRANS("Show"), o.showShortTermLimits, [](bool on) {
            editOptions([on](MeterOptions& m) { m.showShortTermLimits = on; });
        }));
        page.addRow(TRANS("Short-term limits on the graphs"), {&toggle}, {120},
                    TRANS("Dashed lines at the short-term maximum and minimum of the standard (when it defines them), "
                          "and the parts of a file above or below them marked on the timeline. Each time the "
                          "short-term loudness crosses a limit it is counted in the \"Overs / unders\" readout."));
    }
}

void SettingsView::buildReadouts(FormPage& page)
{
    juce::StringArray names;
    for (int k = 0; k < kReadoutIdCount; ++k)
        names.add(readoutName(static_cast<ReadoutId>(k)));
    const auto& o = meterOptions();
    for (int slot = 0; slot < kReadoutSlots; ++slot) {
        auto& box = page.own(makeCombo(names, static_cast<int>(o.slots[static_cast<size_t>(slot)]), [slot](int i) {
            editOptions([&](MeterOptions& m) { m.slots[static_cast<size_t>(slot)] = static_cast<ReadoutId>(i); });
        }));
        page.addRow(TRANS("Readout") + " " + juce::String(slot + 1), {&box}, {280},
                    slot == 0 ? TRANS("Values shown in the readout column, from top to bottom, in live and file mode. "
                                      "Gain to target: the gain that brings the programme loudness to the target. "
                                      "Downmix deviation: loudness of the stereo or mono downmix minus the source "
                                      "(Downmix tab). Overs / unders: times the short-term loudness rose above or "
                                      "fell below the limits of the standard.")
                              : juce::String());
    }
    auto& reset = page.own(std::make_unique<juce::TextButton>(TRANS("Restore the default readouts")));
    auto* pagePtr = &page;
    reset.onClick = [pagePtr] {
        editOptions([](MeterOptions& m) { m.slots = MeterOptions{}.slots; });
        int slot = 0;
        for (auto* child : pagePtr->getChildren())
            if (auto* box = dynamic_cast<juce::ComboBox*>(child); box != nullptr && slot < kReadoutSlots)
                box->setSelectedId(static_cast<int>(MeterOptions{}.slots[static_cast<size_t>(slot++)]) + 1,
                                   juce::dontSendNotification);
    };
    page.addSpacer(6);
    struct Holder final : juce::Component {
        juce::Component* child = nullptr;
        void resized() override { child->setBounds(getLocalBounds().removeFromLeft(260)); }
    };
    auto& holder = page.own(std::make_unique<Holder>());
    holder.child = &reset;
    holder.addAndMakeVisible(reset);
    page.addFooter(holder, 30);
}

void SettingsView::buildCustomStandard(FormPage& page)
{
    const auto s = customStandard();
    // Saved standards: load into the editor, save, rename, delete, import, export.
    {
        auto& list = page.own(std::make_unique<ListComboBox>());
        auto* listPtr = &list;
        refreshSavedList_ = [listPtr] {
            const int keep = listPtr->getSelectedId();
            listPtr->clear(juce::dontSendNotification);
            const auto saved = userStandards();
            for (size_t k = 0; k < saved.size(); ++k)
                listPtr->addItem(juce::String::fromUTF8(saved[k].name.c_str()), static_cast<int>(k) + 1);
            listPtr->setTextWhenNothingSelected(saved.empty() ? TRANS("(none saved)") : TRANS("Choose..."));
            if (keep > 0 && keep <= static_cast<int>(saved.size()))
                listPtr->setSelectedId(keep, juce::dontSendNotification);
        };
        refreshSavedList_();
        auto& actions = page.own(std::make_unique<juce::TextButton>(TRANS("Actions...")));
        auto* actionsPtr = &actions;
        actions.onClick = [this, listPtr, actionsPtr] {
            const int selected = listPtr->getSelectedId() - 1;
            juce::PopupMenu menu;
            menu.addItem(1, TRANS("Load into the editor"), selected >= 0);
            menu.addItem(2, TRANS("Save the editor as..."));
            menu.addItem(3, TRANS("Rename..."), selected >= 0);
            menu.addItem(4, TRANS("Delete"), selected >= 0);
            menu.addSeparator();
            menu.addItem(5, TRANS("Import..."));
            menu.addItem(6, TRANS("Export..."), selected >= 0);
            juce::Component::SafePointer<SettingsView> safe(this);
            menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(actionsPtr), [safe, selected](int action) {
                if (safe != nullptr && action > 0)
                    safe->savedStandardAction(action, selected);
            });
        };
        page.addRow(TRANS("Saved standards"), {&list, &actions}, {220, 110},
                    TRANS("Keep several standards of your own: \"Save the editor as...\" stores the values below "
                          "under a name; saved standards appear in the standard list of the main window. Import and "
                          "export use JSON files, to share them with colleagues."));
        page.addSpacer(2);
    }
    {
        auto& slider = page.own(makeSlider(-40.0, -5.0, 0.5, s.targetLufs, " LUFS", [](double v) {
            editCustom([v](loudness::LoudnessStandard& st) { st.targetLufs = v; });
        }));
        customRefreshers_.push_back([&slider] { slider.setValue(customStandard().targetLufs, juce::dontSendNotification); });
        page.addRow(TRANS("Target (programme loudness)"), {&slider}, {0},
                    TRANS("Your own delivery standard, for specifications that are not in the list. Choose "
                          "\"Custom\" in the standard list of the main window to use it."));
    }
    {
        auto& slider = page.own(makeSlider(0.0, 5.0, 0.1, s.toleranceAboveLu, " LU", [](double v) {
            editCustom([v](loudness::LoudnessStandard& st) { st.toleranceAboveLu = v; });
        }));
        customRefreshers_.push_back([&slider] { slider.setValue(customStandard().toleranceAboveLu, juce::dontSendNotification); });
        page.addRow(TRANS("Tolerance above the target"), {&slider}, {0});
    }
    {
        auto& slider = page.own(makeSlider(0.0, 5.0, 0.1, s.toleranceBelowLu, " LU", [](double v) {
            editCustom([v](loudness::LoudnessStandard& st) { st.toleranceBelowLu = v; });
        }));
        customRefreshers_.push_back([&slider] { slider.setValue(customStandard().toleranceBelowLu, juce::dontSendNotification); });
        page.addRow(TRANS("Tolerance below the target"), {&slider}, {0});
    }

    // Optional limits: a switch and a value.
    using Field = std::optional<double> loudness::LoudnessStandard::*;
    struct Optional {
        juce::String label;
        Field field;
        double min, max, step, fallback;
        juce::String suffix;
    };
    const Optional fields[] = {
        {TRANS("Maximum true peak"), &loudness::LoudnessStandard::maxTruePeakDbtp, -12.0, 0.0, 0.5, -1.0, " dBTP"},
        {TRANS("Maximum loudness range"), &loudness::LoudnessStandard::maxLoudnessRangeLu, 1.0, 30.0, 0.5, 15.0, " LU"},
        {TRANS("Short-term maximum (overs)"), &loudness::LoudnessStandard::maxShortTermLufs, -40.0, 0.0, 0.5, s.targetLufs + 5.0, " LUFS"},
        {TRANS("Short-term minimum (unders)"), &loudness::LoudnessStandard::minShortTermLufs, -60.0, -5.0, 0.5, s.targetLufs - 10.0, " LUFS"},
        {TRANS("Maximum momentary loudness"), &loudness::LoudnessStandard::maxMomentaryLufs, -40.0, 0.0, 0.5, s.targetLufs + 8.0, " LUFS"},
    };
    for (const auto& f : fields) {
        const auto value = s.*(f.field);
        auto& slider = page.own(makeSlider(f.min, f.max, f.step, value.value_or(f.fallback), f.suffix, [field = f.field](double v) {
            editCustom([&](loudness::LoudnessStandard& st) { st.*field = v; });
        }));
        slider.setEnabled(value.has_value());
        auto* sliderPtr = &slider;
        auto& toggle = page.own(makeToggle(TRANS("Check"), value.has_value(), [field = f.field, sliderPtr](bool on) {
            sliderPtr->setEnabled(on);
            const double v = sliderPtr->getValue();
            editCustom([&](loudness::LoudnessStandard& st) {
                if (on)
                    st.*field = v;
                else
                    st.*field = std::nullopt;
            });
        }));
        page.addRow(f.label, {&toggle, &slider}, {90, 0});
        customRefreshers_.push_back([&toggle, &slider, field = f.field, fallback = f.fallback] {
            const auto v = customStandard().*field;
            toggle.setToggleState(v.has_value(), juce::dontSendNotification);
            slider.setEnabled(v.has_value());
            slider.setValue(v.value_or(fallback), juce::dontSendNotification);
        });
    }
}

void SettingsView::savedStandardAction(int action, int selected)
{
    auto saved = userStandards();
    const bool valid = selected >= 0 && selected < static_cast<int>(saved.size());
    auto refreshAll = [this] {
        if (refreshSavedList_)
            refreshSavedList_();
        for (auto& r : customRefreshers_)
            r();
    };
    auto askName = [this, refreshAll](const juce::String& title, const juce::String& initial,
                                      std::function<void(const juce::String&)> done) {
        auto* w = new juce::AlertWindow(title, TRANS("Name"), juce::MessageBoxIconType::NoIcon, this);
        w->addTextEditor("name", initial);
        w->addButton(TRANS("OK"), 1, juce::KeyPress(juce::KeyPress::returnKey));
        w->addButton(TRANS("Cancel"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
        w->enterModalState(true, juce::ModalCallbackFunction::create([w, done = std::move(done), refreshAll](int result) {
                               const auto name = w->getTextEditorContents("name").trim().removeCharacters(":");
                               if (result == 1 && name.isNotEmpty()) {
                                   done(name);
                                   refreshAll();
                               }
                           }),
                           true);
    };
    auto withName = [](loudness::LoudnessStandard s, const juce::String& name) {
        s.name = name.toStdString();
        s.id = (juce::String(kUserStandardPrefix) + name).toStdString();
        s.category = loudness::StandardCategory::Custom;
        return s;
    };
    switch (action) {
    case 1: // load into the editor
        if (valid) {
            auto s = saved[static_cast<size_t>(selected)];
            setCustomStandard(s);
            refreshAll();
        }
        break;
    case 2: // save the editor as
        askName(TRANS("Save the editor as..."), valid ? juce::String::fromUTF8(saved[static_cast<size_t>(selected)].name.c_str()) : juce::String(),
                [withName](const juce::String& name) {
                    auto list = userStandards();
                    auto s = withName(customStandard(), name);
                    auto it = std::find_if(list.begin(), list.end(), [&](const auto& x) { return x.id == s.id; });
                    if (it != list.end())
                        *it = s; // same name: replace
                    else
                        list.push_back(s);
                    setUserStandards(list);
                });
        break;
    case 3: // rename
        if (valid)
            askName(TRANS("Rename..."), juce::String::fromUTF8(saved[static_cast<size_t>(selected)].name.c_str()),
                    [withName, selected](const juce::String& name) {
                        auto list = userStandards();
                        if (selected < static_cast<int>(list.size())) {
                            list[static_cast<size_t>(selected)] = withName(list[static_cast<size_t>(selected)], name);
                            setUserStandards(list);
                        }
                    });
        break;
    case 4: // delete
        if (valid) {
            saved.erase(saved.begin() + selected);
            setUserStandards(saved);
            refreshAll();
        }
        break;
    case 5: { // import
        chooser_ = std::make_unique<juce::FileChooser>(TRANS("Import..."), juce::File{}, "*.json");
        chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [refreshAll](const juce::FileChooser& fc) {
                                  const auto file = fc.getResult();
                                  if (file == juce::File{})
                                      return;
                                  const auto parsed = juce::JSON::parse(file);
                                  juce::Array<juce::var> items;
                                  if (const auto* arr = parsed.getArray())
                                      items = *arr;
                                  else
                                      items.add(parsed);
                                  auto list = userStandards();
                                  int added = 0;
                                  for (const auto& v : items) {
                                      if (auto s = standardFromVar(v)) {
                                          auto it = std::find_if(list.begin(), list.end(), [&](const auto& x) { return x.id == s->id; });
                                          if (it != list.end())
                                              *it = *s;
                                          else
                                              list.push_back(*s);
                                          ++added;
                                      }
                                  }
                                  if (added == 0) {
                                      juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, TRANS("Import..."),
                                                                             TRANS("No standard was found in this file."));
                                      return;
                                  }
                                  setUserStandards(list);
                                  refreshAll();
                              });
        break;
    }
    case 6: // export
        if (valid) {
            const auto s = saved[static_cast<size_t>(selected)];
            chooser_ = std::make_unique<juce::FileChooser>(
                TRANS("Export..."),
                juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                    .getChildFile(juce::File::createLegalFileName(juce::String::fromUTF8(s.name.c_str())) + ".json"),
                "*.json");
            chooser_->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                                  [s](const juce::FileChooser& fc) {
                                      const auto file = fc.getResult();
                                      if (file != juce::File{})
                                          file.replaceWithText(juce::JSON::toString(standardToVar(s), false));
                                  });
        }
        break;
    default: break;
    }
}

void SettingsView::buildDownmix(FormPage& page)
{
    const auto& o = meterOptions();
    {
        auto& slider = page.own(makeSlider(-12.0, 0.0, 0.5, o.downmix.centreDb, " dB", [](double v) {
            editOptions([v](MeterOptions& m) { m.downmix.centreDb = v; });
        }));
        page.addRow(TRANS("Centre channel gain"), {&slider}, {0},
                    TRANS("The downmix deviation compares the loudness of the stereo downmix (multichannel sources) "
                          "or of the mono downmix (stereo sources) with the loudness of the source. A large "
                          "difference means the programme will sound louder or quieter on stereo or mono "
                          "equipment. Coefficients of ITU-R BS.775: -3 dB for the centre and the surrounds; LFE "
                          "not used. Files: analyse again after a change."));
    }
    {
        auto& slider = page.own(makeSlider(-12.0, 0.0, 0.5, o.downmix.surroundDb, " dB", [](double v) {
            editOptions([v](MeterOptions& m) { m.downmix.surroundDb = v; });
        }));
        page.addRow(TRANS("Surround channel gain"), {&slider}, {0});
    }
    {
        auto& box = page.own(makeCombo({TRANS("-3 dB per channel (equal loudness)"), TRANS("Plain sum (L + R)")},
                                       o.downmix.monoCompensated ? 0 : 1, [](int i) {
                                           editOptions([i](MeterOptions& m) { m.downmix.monoCompensated = i == 0; });
                                       }));
        page.addRow(TRANS("Stereo to mono"), {&box}, {280},
                    TRANS("-3 dB per channel: a programme with identical left and right reads 0 LU. Plain sum: "
                          "what a simple mono receiver does (identical channels read +3 LU)."));
    }
}

void SettingsView::buildAnalysers(FormPage& page)
{
    const auto& o = meterOptions();
    {
        auto& box = page.own(makeCombo({TRANS("31 bands (1/3 octave)"), TRANS("10 bands (octave)")}, o.spectrumBands == 10 ? 1 : 0,
                                       [](int i) { editOptions([i](MeterOptions& m) { m.spectrumBands = i == 1 ? 10 : 31; }); }));
        page.addRow(TRANS("Spectrum: bands"), {&box}, {240},
                    TRANS("The spectrum analyser shows the sum of the first two channels. Move the mouse over a band "
                          "to read its frequency and level."));
    }
    {
        auto& box = page.own(makeCombo({TRANS("Slow (1 s)"), TRANS("Fast (125 ms)"), TRANS("Impulse (35 ms rise, 1.5 s fall)")},
                                       o.spectrumBallistics, [](int i) {
                                           editOptions([i](MeterOptions& m) { m.spectrumBallistics = i; });
                                       }));
        page.addRow(TRANS("Spectrum: response"), {&box}, {280});
    }
    {
        auto& top = page.own(makeSlider(-24.0, 0.0, 6.0, o.spectrumTopDb, " dB", [](double v) {
            editOptions([v](MeterOptions& m) { m.spectrumTopDb = v; });
        }));
        top.setEnabled(!o.spectrumAutoTop);
        auto* topPtr = &top;
        auto& autoTop = page.own(makeToggle(TRANS("Auto"), o.spectrumAutoTop, [topPtr](bool on) {
            topPtr->setEnabled(!on);
            editOptions([on](MeterOptions& m) { m.spectrumAutoTop = on; });
        }));
        page.addRow(TRANS("Spectrum: top of the scale"), {&autoTop, &top}, {90, 0});
    }
    {
        const std::vector<double> ranges{48.0, 60.0, 72.0, 84.0, 96.0};
        juce::StringArray names;
        for (double r : ranges)
            names.add(juce::String(juce::roundToInt(r)) + " dB");
        auto& box = page.own(makeCombo(names, indexOf(ranges, o.spectrumRangeDb), [ranges](int i) {
            editOptions([&](MeterOptions& m) { m.spectrumRangeDb = ranges[static_cast<size_t>(i)]; });
        }));
        page.addRow(TRANS("Spectrum: range"), {&box}, {140});
    }
    {
        auto& toggle = page.own(makeToggle(TRANS("Show"), o.spectrumPeakHold, [](bool on) {
            editOptions([on](MeterOptions& m) { m.spectrumPeakHold = on; });
        }));
        page.addRow(TRANS("Spectrum: peak hold"), {&toggle}, {120});
    }
    page.addSpacer(4);
    {
        auto& scale = page.own(makeSlider(-24.0, 0.0, 6.0, o.vectorscopeScaleDb, " dBFS", [](double v) {
            editOptions([v](MeterOptions& m) { m.vectorscopeScaleDb = v; });
        }));
        scale.setEnabled(o.vectorscopeAutoGain == 0);
        auto* scalePtr = &scale;
        auto& mode = page.own(makeCombo({TRANS("Fixed scale"), TRANS("Auto gain (slow)"), TRANS("Auto gain (fast)")},
                                        o.vectorscopeAutoGain, [scalePtr](int i) {
                                            scalePtr->setEnabled(i == 0);
                                            editOptions([i](MeterOptions& m) { m.vectorscopeAutoGain = i; });
                                        }));
        page.addRow(TRANS("Vectorscope: scale"), {&mode, &scale}, {170, 0},
                    TRANS("Fixed scale: the edge of the circle is the chosen level (0 dBFS = full scale). Auto gain "
                          "enlarges quiet programmes so the image always fills the scope."));
    }
    {
        auto& box = page.own(makeCombo({TRANS("ITU (L R C LFE Ls Rs)"), TRANS("Film (L C R Ls Rs LFE)")},
                                       o.filmChannelOrder ? 1 : 0,
                                       [](int i) { editOptions([i](MeterOptions& m) { m.filmChannelOrder = i == 1; }); }));
        page.addRow(TRANS("Peak meters: channel order"), {&box}, {240},
                    TRANS("Order of the channels on the peak meters. The measurement is the same; only the display "
                          "changes."));
    }
}

void SettingsView::paint(juce::Graphics& g)
{
    theme::drawBackdrop(g, getLocalBounds());
    theme::drawGlass(g, getLocalBounds().toFloat().reduced(8.0f), 14.0f);
}

void SettingsView::resized()
{
    auto area = getLocalBounds().reduced(16, 14);
    auto bottom = area.removeFromBottom(32);
    restoreButton_.setBounds(bottom.removeFromLeft(juce::jmax(170, restoreButton_.getBestWidthForHeight(32) + 24)));
    area.removeFromBottom(10);
    tabs_.setBounds(area);
}

void showSettingsDialog(juce::Component& parent, SettingsView::Callbacks callbacks)
{
    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned(new SettingsView(std::move(callbacks)));
    options.dialogTitle = TRANS("Settings");
    options.dialogBackgroundColour = background;
    options.componentToCentreAround = &parent;
    options.escapeKeyTriggersCloseButton = true;
    options.useNativeTitleBar = true;
    options.resizable = false;
    options.launchAsync();
}

} // namespace lm::ui
