// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginEditor.h"

#include "AppSettings.h"
#include "Localisation.h"
#include "Log.h"
#include "media/AdmRenderer.h"
#include "ui/SettingsView.h"

#include <cmath>

namespace lm {

using namespace theme::colours;

namespace {
constexpr const char* kLoopbackPrefix = "loopback:"; ///< liveInput preference: loopback of this output

constexpr float kHeaderHeight = 54.0f;
constexpr float kFooterHeight = 54.0f;
constexpr float kMargin = 10.0f;
constexpr int kAnalyzerBlock = 16384;
constexpr int kCustomStandardItem = 10000; ///< standardBox_ id of the user's own standard

juce::String categoryName(loudness::StandardCategory c)
{
    switch (c) {
    case loudness::StandardCategory::Broadcast: return TRANS("Broadcast");
    case loudness::StandardCategory::Streaming: return TRANS("Streaming");
    case loudness::StandardCategory::AudioPlatform: return TRANS("Streaming platforms - audio");
    case loudness::StandardCategory::VideoPlatform: return TRANS("Streaming platforms - video");
    case loudness::StandardCategory::Music: return TRANS("Music");
    case loudness::StandardCategory::Cinema: return TRANS("Cinema");
    case loudness::StandardCategory::Custom: break;
    }
    return TRANS("Custom");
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

int px(float v) { return theme::ipx(v); }

} // namespace

MeterEditor::MeterEditor(MeterProcessor& p) : juce::AudioProcessorEditor(p), processor_(p)
{
    setLookAndFeel(&lookAndFeel_);
    const juce::SharedResourcePointer<AppSettings> settings;
    const bool startInFileMode = fileModeAvailable() && settings->getString(ui::prefs::viewMode) == "file";
    analyzerL_.assign(kAnalyzerBlock, 0.0f);
    analyzerR_.assign(kAnalyzerBlock, 0.0f);

    // Header
    for (auto* b : {&liveButton_, &fileButton_}) {
        b->setClickingTogglesState(false);
        addAndMakeVisible(b);
    }
    liveButton_.onClick = [this] { setMode(Mode::Live); };
    fileButton_.onClick = [this] { setMode(Mode::File); };
    fileButton_.setVisible(fileModeAvailable());
    liveButton_.setVisible(fileModeAvailable());

    viewBox_.onChange = [this] {
        const int id = viewBox_.getSelectedId();
        if (id >= 1)
            setMainView(static_cast<ui::MainView>(id - 1));
    };
    addAndMakeVisible(viewBox_);

    standardBox_.onChange = [this] {
        if (standardBox_.getSelectedId() == kCustomStandardItem) {
            applyStandard(ui::kCustomStandardId);
            return;
        }
        if (standardBox_.getSelectedId() > kCustomStandardItem) {
            const auto saved = ui::userStandards();
            const auto k = static_cast<size_t>(standardBox_.getSelectedId() - kCustomStandardItem - 1);
            if (k < saved.size())
                applyStandard(saved[k].id);
            return;
        }
        const auto index = standardBox_.getSelectedId() - 1;
        const auto list = loudness::builtInStandards();
        if (index >= 0 && index < static_cast<int>(list.size()))
            applyStandard(list[static_cast<size_t>(index)].id);
    };
    addAndMakeVisible(standardBox_);

    if (fileModeAvailable()) {
        bridge_ = std::make_unique<BridgeInput>(processor_);
        if (LoopbackInput::supported()) {
            loopback_ = std::make_unique<LoopbackInput>(processor_);
            loopbackOutputs_ = LoopbackInput::endpoints();
        }
        inputBox_.onItemChosen = [this](int id) { onInputChosen(id); };
        inputBox_.onBeforePopup = [this] { refreshInputs(true); };
        addAndMakeVisible(inputBox_);
    }

    settingsButton_.onClick = [this] { openSettings(); };
    addAndMakeVisible(settingsButton_);

    // Live view
    for (juce::Component* c : std::initializer_list<juce::Component*>{&radar_, &readouts_, &peaks_, &correlation_, &balance_})
        addAndMakeVisible(c);
    for (juce::Component* c : std::initializer_list<juce::Component*>{&history_, &bars_, &histogram_, &spectrum_, &vectorscope_})
        addChildComponent(c);

    // File view
    poolView_.onAddFiles = [this] { addFilesWithChooser(); };
    poolView_.onSelectionChanged = [this](int) { showSelectedFile(); };
    detail_.onAudioStreamChanged = [this](int id, int stream) {
        if (id == playerItemId_)
            stopPlayback();
        pool_.setAudioStream(id, stream);
    };
    detail_.transport().onPlayPause = [this] { playPause(); };
    detail_.transport().onStop = [this] { stopPlayback(); };
    detail_.timeline().onSeek = [this](double t) { seekTo(t); };
    addChildComponent(poolView_);
    addChildComponent(detail_);

    // Footer
    pauseButton_.setClickingTogglesState(true);
    pauseButton_.setToggleState(processor_.isPaused(), juce::dontSendNotification);
    pauseButton_.onClick = [this] {
        processor_.setPaused(pauseButton_.getToggleState());
        pauseButton_.setIcon(pauseButton_.getToggleState() ? ui::Icon::Play : ui::Icon::Pause);
    };
    resetButton_.onClick = [this] { resetMeasurement(); };
    addAndMakeVisible(pauseButton_);
    addAndMakeVisible(resetButton_);

    // Live measurement log (CSV).
    logButton_.setClickingTogglesState(true);
    logButton_.setColour(juce::TextButton::buttonOnColourId, theme::colours::recording);
    logButton_.onClick = [this] {
        if (logButton_.getToggleState()) {
            const auto folder = report::logFolder();
            if (logger_.start(folder, juce::String::fromUTF8(standard_.name.c_str()), ui::meterOptions().logIntervalSeconds)) {
                log::info("measurement log started: " + logger_.file().getFileName());
                logButton_.setTooltip(TRANS("Recording the readings to") + "\n" + logger_.file().getFullPathName());
            } else {
                logButton_.setToggleState(false, juce::dontSendNotification);
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, TRANS("Log"),
                                                       TRANS("The log file could not be created in:") + "\n" +
                                                           folder.getFullPathName());
            }
        } else {
            logger_.stop();
            log::info("measurement log stopped");
            logButton_.setTooltip(TRANS("Record the readings in a CSV file") + "\n" + report::logFolder().getFullPathName());
        }
    };
    addAndMakeVisible(logButton_);

    // Plug-ins: follow the host transport.
    for (auto* b : {&followButton_, &resetOnPlayButton_}) {
        b->setClickingTogglesState(true);
        b->setVisible(!fileModeAvailable());
        addChildComponent(b);
    }
    followButton_.setToggleState(processor_.followTransport(), juce::dontSendNotification);
    resetOnPlayButton_.setToggleState(processor_.resetOnPlay(), juce::dontSendNotification);
    followButton_.onClick = [this] { processor_.setFollowTransport(followButton_.getToggleState()); };
    resetOnPlayButton_.onClick = [this] { processor_.setResetOnPlay(resetOnPlayButton_.getToggleState()); };
    autoResets_ = processor_.autoResetCount();

    // Monitoring (standalone). Live: off at start, so a microphone never feeds
    // the speakers. File: on, so Play is heard straight away.
    for (auto* m : {&liveMonitor_, &detail_.transport().monitor()}) {
        m->onMonitorChanged = [this](bool on) { setMonitor(on); };
        m->onVolumeChanged = [this](float gain) { setMonitorGain(gain); };
    }
    processor_.setMonitorEnabled(false);
    processor_.setMonitorGain(static_cast<float>(settings->getDouble(ui::prefs::monitorVolume, 0.7)));
    liveMonitor_.setState(liveMonitorOn_, processor_.monitorGain());
    detail_.transport().monitor().setState(fileMonitorOn_, processor_.monitorGain());
    liveMonitor_.setVisible(fileModeAvailable());

    refreshFfmpeg();
    media::setAdmRenderLayout(settings->getString(ui::prefs::admLayout, "4+7+0"));
    applyRadarPreferences();
    applyMeterOptions();
    mainView_ = static_cast<ui::MainView>(juce::jlimit(0, ui::kMainViewCount - 1,
                                                       static_cast<int>(settings->getDouble(ui::prefs::mainView, 0.0))));
    retranslate();
    applyStandard(processor_.standardId());
    refreshLayout();
    setMainView(mainView_);
    setMode(startInFileMode ? Mode::File : Mode::Live);
    if (bridge_ != nullptr) {
        attachDeviceManager();
        refreshInputs(false);
        const auto saved = settings->getString(ui::prefs::liveInput);
        if (saved.startsWith(kLoopbackPrefix))
            selectLoopback(saved.substring(juce::String(kLoopbackPrefix).length()));
        else if (saved.isNotEmpty())
            selectInput(saved); // reconnects when that OBS source appears
    }

    setResizable(true, true);
    setResizeLimits(900, 560, 3840, 2400);
    setSize(1180, 700);

    lastTickMs_ = juce::Time::getMillisecondCounterHiRes();
    lastXruns_ = juce::jmax(0, processor_.xrunCount());
    startTimerHz(30);
}

MeterEditor::~MeterEditor()
{
    stopTimer();
    if (listenedManager_ != nullptr)
        listenedManager_->removeChangeListener(this);
    processor_.player().pause();
    processor_.setMonitorSource(MeterProcessor::MonitorSource::Live);
    loopback_ = nullptr; // back to the device before the processor outlives us
    bridge_ = nullptr;
    setLookAndFeel(nullptr);
}

bool MeterEditor::fileModeAvailable() const { return processor_.wrapperType == juce::AudioProcessor::wrapperType_Standalone; }

void MeterEditor::retranslate()
{
    liveButton_.setButtonText(TRANS("LIVE"));
    liveButton_.setTooltip(TRANS("Measure the audio input in real time (physical or virtual device)"));
    fileButton_.setButtonText(TRANS("FILE"));
    fileButton_.setTooltip(TRANS("Analyse audio and video files"));
    settingsButton_.setTooltip(TRANS("Settings"));
    standardBox_.setTooltip(TRANS("Delivery standard used for targets and compliance colours"));
    viewBox_.setTooltip(TRANS("Main display: choose the meter shown in the largest area"));
    inputBox_.setTooltip(TRANS("Live input: any audio device found on this computer (every driver type), what an "
                               "output plays (loopback), or an OBS Studio source that has the LOUDNA filter"));
    if (bridge_ != nullptr) {
        inputChoices_.clear(); // rebuild the texts
        refreshInputs(false);
    }
    pauseButton_.setButtonText(TRANS("Pause"));
    pauseButton_.setTooltip(TRANS("Stops measuring without clearing the results"));
    resetButton_.setButtonText(TRANS("Reset"));
    resetButton_.setTooltip(TRANS("Clears every measurement and starts again"));
    logButton_.setButtonText(TRANS("Log"));
    if (!logger_.isRunning())
        logButton_.setTooltip(TRANS("Record the readings in a CSV file") + "\n" + report::logFolder().getFullPathName());
    followButton_.setButtonText(TRANS("Follow transport"));
    followButton_.setTooltip(TRANS("Measure only while the host is playing; the measurement pauses when it stops"));
    resetOnPlayButton_.setButtonText(TRANS("Reset on play"));
    resetOnPlayButton_.setTooltip(TRANS("Start a new measurement each time the host starts playing"));
    liveMonitor_.retranslate();
    spectrum_.setIdleText(TRANS("Waiting for audio"));
    vectorscope_.setIdleText(TRANS("Waiting for audio"));
    populateStandards();
    populateViews();
    poolView_.retranslate();
    detail_.retranslate();
    detail_.setStandard(standard_);
    updateLiveReadouts();
    repaint();
}

void MeterEditor::populateStandards()
{
    standardBox_.clear(juce::dontSendNotification);
    const auto list = loudness::builtInStandards();
    std::optional<loudness::StandardCategory> lastCategory;
    for (size_t i = 0; i < list.size(); ++i) {
        const auto& s = list[i];
        if (!lastCategory || *lastCategory != s.category) {
            standardBox_.addSectionHeading(categoryName(s.category));
            lastCategory = s.category;
        }
        standardBox_.addItem(ui::standardName(s), static_cast<int>(i) + 1);
        if (s.id == standard_.id)
            standardBox_.setSelectedId(static_cast<int>(i) + 1, juce::dontSendNotification);
    }
    // The user's own standard (values in Settings).
    standardBox_.addSectionHeading(TRANS("Custom"));
    const auto custom = ui::customStandard();
    standardBox_.addItem(TRANS("Custom") + " (" + juce::String(custom.targetLufs, 1) + " LUFS)", kCustomStandardItem);
    if (standard_.id == ui::kCustomStandardId)
        standardBox_.setSelectedId(kCustomStandardItem, juce::dontSendNotification);
    const auto saved = ui::userStandards();
    for (size_t k = 0; k < saved.size(); ++k) {
        const int id = kCustomStandardItem + 1 + static_cast<int>(k);
        standardBox_.addItem(juce::String::fromUTF8(saved[k].name.c_str()) + " (" + juce::String(saved[k].targetLufs, 1) + " LUFS)", id);
        if (saved[k].id == standard_.id)
            standardBox_.setSelectedId(id, juce::dontSendNotification);
    }
}

void MeterEditor::populateViews()
{
    viewBox_.clear(juce::dontSendNotification);
    viewBox_.addSectionHeading(TRANS("Main display"));
    for (int v = 0; v < ui::kMainViewCount; ++v)
        viewBox_.addItem(ui::mainViewName(static_cast<ui::MainView>(v)), v + 1);
    viewBox_.setSelectedId(static_cast<int>(mainView_) + 1, juce::dontSendNotification);
}

void MeterEditor::applyStandard(const juce::String& id)
{
    const auto previousId = standard_.id;
    standard_ = ui::resolveStandard(id);
    if (standard_.id != previousId)
        limits_.reset(); // overs / unders are counted against the new limits from now on
    if (processor_.standardId() != juce::String(standard_.id))
        processor_.setStandardId(standard_.id);

    radar_.setStandard(standard_);
    radar_.setCaption(ui::standardName(standard_));
    radar_.setShortTermLimits(standard_.maxShortTermLufs, standard_.minShortTermLufs);
    history_.setStandard(standard_);
    bars_.setStandard(standard_);
    histogram_.setStandard(standard_);
    peaks_.setLimitDbtp(ui::peakAlertLevel(standard_));
    poolView_.setStandard(standard_);
    detail_.setStandard(standard_);
    populateStandards();
    // The tooltip says where the values come from (official or reported).
    standardBox_.setTooltip(TRANS("Delivery standard used for targets and compliance colours") + "\n\n" +
                            ui::standardReference(standard_));
    updateLiveReadouts();
    repaint();
}

juce::Component* MeterEditor::liveMainComponent()
{
    switch (mainView_) {
    case ui::MainView::Radar: return &radar_;
    case ui::MainView::History: return &history_;
    case ui::MainView::Bars: return &bars_;
    case ui::MainView::Histogram: return &histogram_;
    case ui::MainView::Spectrum: return &spectrum_;
    case ui::MainView::Vectorscope: return &vectorscope_;
    }
    return &radar_;
}

void MeterEditor::setMainView(ui::MainView view)
{
    mainView_ = view;
    viewBox_.setSelectedId(static_cast<int>(view) + 1, juce::dontSendNotification);
    viewBox_.setTooltip(ui::mainViewDescription(view));
    detail_.setMainView(view);
    spectrum_.reset();
    vectorscope_.reset();
    const juce::SharedResourcePointer<AppSettings> settings;
    settings->set(ui::prefs::mainView, static_cast<int>(view));
    setMode(mode_);
}

void MeterEditor::setMode(Mode mode)
{
    if (!fileModeAvailable())
        mode = Mode::Live;
    const bool modeChanged = mode != mode_;
    mode_ = mode;
    const bool live = mode == Mode::Live;
    liveButton_.setToggleState(live, juce::dontSendNotification);
    fileButton_.setToggleState(!live, juce::dontSendNotification);
    for (juce::Component* c : std::initializer_list<juce::Component*>{&radar_, &history_, &bars_, &histogram_, &spectrum_, &vectorscope_})
        c->setVisible(live && c == liveMainComponent());
    for (juce::Component* c : std::initializer_list<juce::Component*>{&readouts_, &peaks_, &correlation_, &balance_,
                                                                      &pauseButton_, &resetButton_})
        c->setVisible(live);
    logButton_.setVisible(live);
    followButton_.setVisible(live && !fileModeAvailable());
    resetOnPlayButton_.setVisible(live && !fileModeAvailable());
    liveMonitor_.setVisible(live && fileModeAvailable());
    poolView_.setVisible(!live);
    detail_.setVisible(!live);
    inputBox_.setVisible(live && bridge_ != nullptr);

    // Outputs: the live input (monitoring) or the file player.
    processor_.setMonitorSource(live ? MeterProcessor::MonitorSource::Live : MeterProcessor::MonitorSource::File);
    processor_.setMonitorEnabled(live ? liveMonitorOn_ : fileMonitorOn_);
    if (live && modeChanged)
        processor_.player().pause();

    const juce::SharedResourcePointer<AppSettings> settings;
    settings->set(ui::prefs::viewMode, live ? "live" : "file");
    if (!live)
        showSelectedFile();
    resized();
    repaint();
}

void MeterEditor::refreshLayout()
{
    layoutGeneration_ = processor_.layoutGeneration();
    juce::StringArray labels;
    const auto layout = processor_.measuredLayout(); // keep the copy alive for the loop
    for (const auto& c : layout.channels())
        labels.add(juce::String(c.label));
    peaks_.setChannels(labels);
    resized();
}

void MeterEditor::applyRadarPreferences()
{
    const juce::SharedResourcePointer<AppSettings> settings;
    const double seconds = settings->getDouble(ui::prefs::radarSeconds, 300.0);
    radar_.setRevolutionSeconds(seconds);
    history_.setSpanSeconds(seconds);
    loudOffsetLu_ = settings->getDouble(ui::prefs::loudOffsetLu, 8.0);
}

void MeterEditor::applyMeterOptions()
{
    optionsGeneration_ = ui::meterOptionsGeneration();
    const auto& o = ui::meterOptions();
    radar_.setScale(o.radarResolutionLu, o.momentaryRangeLu);
    peaks_.setHoldSeconds(o.peakHoldSeconds);
    peaks_.setFilmOrder(o.filmChannelOrder);
    spectrum_.applyOptions();
    processor_.setDownmix(o.downmix);
    media::setAnalysisDownmix(o.downmix);
    detail_.applyMeterOptions();
    pool_.setMaxConcurrent(o.maxAnalyses);
    // The custom standard may have been edited: re-read it (also refreshes
    // every display that depends on the unit or the alert level).
    applyStandard(standard_.id.empty() ? processor_.standardId() : juce::String(standard_.id));
}

void MeterEditor::refreshFfmpeg()
{
    // Always the FFmpeg installed with the application (or found on the system):
    // it is part of the program, not a user setting.
    ffmpegTools_ = ffmpeg::locate(juce::File{});
    pool_.setTools(ffmpegTools_);
    log::info(ffmpegTools_.valid() ? "FFmpeg: " + ffmpegTools_.ffmpeg.getParentDirectory().getFileName() + " folder"
                                   : juce::String("FFmpeg: not found, built-in decoders only"));
}

void MeterEditor::setFfmpegTools(const ffmpeg::Tools& tools)
{
    ffmpegTools_ = tools;
    pool_.setTools(ffmpegTools_);
}

bool MeterEditor::fileAnalysisBusy() const
{
    return pool_.count(media::Status::Pending) + pool_.count(media::Status::Analysing) > 0;
}

void MeterEditor::resetMeasurement()
{
    processor_.requestReset();
    radar_.clear();
    history_.clear();
    histogram_.clear();
    spectrum_.reset();
    vectorscope_.reset();
    peaks_.resetHolds();
    limits_.reset();
    logger_.measurementReset();
    peakLampAge_ = 1.0e9;
    latest_ = loudness::Readings{};
    updateLiveReadouts();
    log::info("measurement reset by user");
}

void MeterEditor::openSettings()
{
    ui::SettingsView::Callbacks callbacks;
    auto safe = juce::Component::SafePointer<MeterEditor>(this);
    callbacks.onLanguageChanged = [safe] {
        if (safe != nullptr)
            safe->retranslate();
    };
    callbacks.onRadarChanged = [safe] {
        if (safe != nullptr)
            safe->applyRadarPreferences();
    };
    if (processor_.audioSettingsLauncher())
        callbacks.openAudioSettings = processor_.audioSettingsLauncher();
    ui::showSettingsDialog(*this, std::move(callbacks));
}

void MeterEditor::addFilesWithChooser()
{
    chooser_ = std::make_unique<juce::FileChooser>(TRANS("Add audio or video files"), juce::File{}, "*");
    chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles |
                              juce::FileBrowserComponent::canSelectMultipleItems,
                          [safe = juce::Component::SafePointer<MeterEditor>(this)](const juce::FileChooser& fc) {
                              if (safe == nullptr)
                                  return;
                              const auto files = fc.getResults();
                              if (!files.isEmpty())
                                  safe->pool_.addFiles(files);
                          });
}

bool MeterEditor::isInterestedInFileDrag(const juce::StringArray&) { return fileModeAvailable(); }

void MeterEditor::filesDropped(const juce::StringArray& files, int, int)
{
    juce::Array<juce::File> list;
    for (const auto& f : files) {
        const juce::File file(f);
        if (file.isDirectory()) {
            for (const auto& entry : juce::RangedDirectoryIterator(file, true, "*", juce::File::findFiles))
                list.add(entry.getFile());
        } else {
            list.add(file);
        }
    }
    pool_.addFiles(list);
    setMode(Mode::File);
}

//==============================================================================
// Live input: devices of every driver type found on the system + OBS sources.

void MeterEditor::attachDeviceManager()
{
    auto* manager = processor_.deviceManager();
    if (manager == listenedManager_)
        return;
    if (listenedManager_ != nullptr)
        listenedManager_->removeChangeListener(this);
    listenedManager_ = manager;
    if (manager != nullptr) {
        manager->addChangeListener(this); // devices plugged / unplugged, device changed
        refreshInputs(false);
    }
}

void MeterEditor::changeListenerCallback(juce::ChangeBroadcaster*) { refreshInputs(false); }

void MeterEditor::refreshInputs(bool rescan)
{
    if (bridge_ == nullptr || inputBox_.popupOpen())
        return;
    std::vector<InputChoice> choices;
    auto* manager = processor_.deviceManager();
    if (manager != nullptr) {
        for (auto* type : manager->getAvailableDeviceTypes()) {
            if (rescan)
                type->scanForDevices(); // drivers installed since the last scan
            for (const auto& name : type->getDeviceNames(true))
                choices.push_back({false, type->getTypeName(), name});
        }
    }
    // Loopback: what an output device plays (browser, player, whole system).
    if (loopback_ != nullptr) {
        if (rescan)
            loopbackOutputs_ = LoopbackInput::endpoints();
        choices.push_back({false, {}, {}, true}); // default output
        for (const auto& out : loopbackOutputs_)
            choices.push_back({false, {}, out.name, true});
    }
    juce::StringArray obs;
    for (const auto& s : bridge_->sources())
        if (!s.name.empty())
            obs.addIfNotAlreadyThere(juce::String::fromUTF8(s.name.c_str()));
    const auto running = bridge_->isRunning() ? bridge_->sourceName() : juce::String();
    if (running.isNotEmpty())
        obs.addIfNotAlreadyThere(running); // keep the selection while it is away
    obs.sort(true);
    for (const auto& name : obs)
        choices.push_back({true, {}, name});

    // Current selection.
    InputChoice current;
    if (loopback_ != nullptr && loopback_->isRunning()) {
        current = {false, {}, loopback_->endpointName(), true};
    } else if (running.isNotEmpty()) {
        current = {true, {}, running};
    } else if (manager != nullptr) {
        current = {false, manager->getCurrentAudioDeviceType(), manager->getAudioDeviceSetup().inputDeviceName};
    }

    if (choices != inputChoices_ || inputBox_.getNumItems() == 0) {
        inputChoices_ = choices;
        inputBox_.clear(juce::dontSendNotification);
        juce::String section;
        for (size_t i = 0; i < choices.size(); ++i) {
            const auto& c = choices[i];
            const auto heading = c.obs ? juce::String("OBS Studio")
                                       : (c.loopback ? TRANS("Loopback: what the computer plays") : c.type);
            if (heading != section) {
                inputBox_.addSectionHeading(heading);
                section = heading;
            }
            juce::String label = c.name;
            if (c.obs)
                label = "OBS: " + c.name;
            else if (c.loopback)
                label = TRANS("Loopback") + ": " + (c.name.isEmpty() ? TRANS("default output") : c.name);
            inputBox_.addItem(label, static_cast<int>(i) + 1);
        }
        if (choices.empty())
            inputBox_.addItem(TRANS("Audio device"), 100000);
    }
    int selected = 0;
    for (size_t i = 0; i < inputChoices_.size(); ++i)
        if (inputChoices_[i] == current)
            selected = static_cast<int>(i) + 1;
    if (selected == 0 && inputChoices_.empty())
        selected = 100000;
    inputBox_.setSelectedId(selected, juce::dontSendNotification);
    if (selected == 0)
        inputBox_.setText(current.name.isNotEmpty() ? current.name : TRANS("No input device"), juce::dontSendNotification);
}

void MeterEditor::onInputChosen(int id)
{
    if (id < 1 || id > static_cast<int>(inputChoices_.size()))
        return;
    const auto choice = inputChoices_[static_cast<size_t>(id - 1)];
    if (choice.obs)
        selectInput(choice.name);
    else if (choice.loopback)
        selectLoopback(choice.name);
    else
        selectDevice(choice.type, choice.name);
}

void MeterEditor::selectDevice(const juce::String& type, const juce::String& name)
{
    auto* manager = processor_.deviceManager();
    if (manager == nullptr)
        return;
    selectInput({}); // leave the OBS / loopback input
    if (manager->getCurrentAudioDeviceType() != type)
        manager->setCurrentAudioDeviceType(type, true);
    auto setup = manager->getAudioDeviceSetup();
    setup.inputDeviceName = name;
    if (auto* t = manager->getCurrentDeviceTypeObject()) {
        const auto outputs = t->getDeviceNames(false);
        if (!t->hasSeparateInputsAndOutputs())
            setup.outputDeviceName = name; // e.g. ASIO: one driver for both directions
        else if (!outputs.contains(setup.outputDeviceName))
            setup.outputDeviceName = outputs.isEmpty() ? juce::String() : outputs[juce::jmax(0, t->getDefaultDeviceIndex(false))];
    }
    setup.useDefaultInputChannels = true;
    setup.useDefaultOutputChannels = true;
    const auto error = manager->setAudioDeviceSetup(setup, true);
    if (error.isNotEmpty()) {
        log::warning("could not open '" + name + "' (" + type + "): " + error);
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, TRANS("Audio device"),
                                               TRANS("The device could not be opened:") + "\n" + name + "\n\n" + error);
    } else {
        log::info("live input: " + type + " / " + name);
    }
    clearLiveDisplays();
    refreshInputs(false);
}

void MeterEditor::clearLiveDisplays()
{
    radar_.clear();
    history_.clear();
    histogram_.clear();
    peaks_.resetHolds();
    limits_.reset();
    logger_.measurementReset();
    peakLampAge_ = 1.0e9;
    latest_ = loudness::Readings{};
    updateLiveReadouts();
}

void MeterEditor::selectLoopback(const juce::String& outputName)
{
    if (loopback_ == nullptr)
        return;
    if (bridge_ != nullptr && bridge_->isRunning())
        bridge_->stop();
    // ASIO drivers (ASIO4ALL included) and WASAPI exclusive mode take the sound
    // card away from Windows: other programs go silent and there is nothing to
    // capture. Loopback does not need the application's own device, so go
    // back to the shared Windows device.
    if (auto* manager = processor_.deviceManager()) {
        const auto type = manager->getCurrentAudioDeviceType();
        if (type.containsIgnoreCase("ASIO") || type.containsIgnoreCase("Exclusive")) {
            for (auto* t : manager->getAvailableDeviceTypes())
                if (t->getTypeName() == "Windows Audio") {
                    manager->setCurrentAudioDeviceType(t->getTypeName(), true);
                    log::info("loopback: switched the audio device from " + type + " to Windows Audio (shared)");
                    break;
                }
        }
    }
    if (!loopback_->isRunning() || loopback_->endpointName() != outputName) {
        loopback_->start(outputName);
        clearLiveDisplays();
    }
    const juce::SharedResourcePointer<AppSettings> settings;
    settings->set(ui::prefs::liveInput, juce::String(kLoopbackPrefix) + outputName);
    refreshInputs(false);
}

void MeterEditor::selectInput(const juce::String& obsSourceName)
{
    if (bridge_ == nullptr)
        return;
    bool changed = false;
    if (loopback_ != nullptr && loopback_->isRunning()) {
        loopback_->stop(); // the OBS source or the audio device replaces it
        changed = true;
    }
    const auto running = bridge_->isRunning() ? bridge_->sourceName() : juce::String();
    if (obsSourceName != running) {
        if (obsSourceName.isEmpty())
            bridge_->stop();
        else
            bridge_->start(obsSourceName);
        changed = true;
    }
    if (changed)
        clearLiveDisplays();
    const juce::SharedResourcePointer<AppSettings> settings;
    settings->set(ui::prefs::liveInput, obsSourceName);
    refreshInputs(false);
}

//==============================================================================
// File playback.

bool MeterEditor::loadSelectedIntoPlayer()
{
    const auto item = pool_.find(poolView_.selectedId());
    if (item == nullptr || item->status != media::Status::Analysed)
        return false;
    auto& player = processor_.player();
    if (playerItemId_ != item->id || player.file() != item->file || player.audioStream() != item->audioStream ||
        !player.isLoaded()) {
        player.load(item->file, ffmpegTools_, item->audioStream, item->result.durationSeconds);
        playerItemId_ = item->id;
    }
    return true;
}

void MeterEditor::playPause()
{
    auto& player = processor_.player();
    if (player.isPlaying()) {
        player.pause();
        updateTransport();
        return;
    }
    if (!loadSelectedIntoPlayer())
        return;
    cursorActive_ = true;
    player.play();
    updateTransport();
}

void MeterEditor::stopPlayback()
{
    auto& player = processor_.player();
    player.pause();
    if (player.isLoaded())
        player.seek(0.0);
    cursorActive_ = false;
    updateTransport();
}

void MeterEditor::seekTo(double seconds)
{
    if (!loadSelectedIntoPlayer())
        return;
    processor_.player().seek(seconds);
    cursorActive_ = true;
    updateTransport();
}

void MeterEditor::setMonitor(bool on)
{
    // Live and file mode keep their own switch; the volume is shared.
    (mode_ == Mode::Live ? liveMonitorOn_ : fileMonitorOn_) = on;
    processor_.setMonitorEnabled(on);
    liveMonitor_.setState(liveMonitorOn_, processor_.monitorGain());
    detail_.transport().monitor().setState(fileMonitorOn_, processor_.monitorGain());
}

void MeterEditor::setMonitorGain(float gain)
{
    processor_.setMonitorGain(gain);
    liveMonitor_.setState(liveMonitorOn_, gain);
    detail_.transport().monitor().setState(fileMonitorOn_, gain);
    const juce::SharedResourcePointer<AppSettings> settings;
    settings->set(ui::prefs::monitorVolume, gain);
}

void MeterEditor::updateTransport()
{
    auto& player = processor_.player();
    const auto item = detail_.item();
    const bool analysed = item != nullptr && item->status == media::Status::Analysed;
    const bool mine = analysed && item->id == playerItemId_ && player.isLoaded();
    const double duration = analysed ? item->result.durationSeconds : 0.0;
    const double position = mine ? player.position() : 0.0;
    const bool active = mine && cursorActive_;
    detail_.transport().setState(mine && player.isPlaying(), position, duration, active, analysed);
    detail_.setCursor(position, active);
}

void MeterEditor::showSelectedFile()
{
    const auto item = pool_.find(poolView_.selectedId());
    if (item == nullptr || item->id != playerItemId_) {
        // Another file selected: the player and the cursor belong to the old one.
        if (playerItemId_ != 0) {
            processor_.player().pause();
            processor_.player().unload();
            playerItemId_ = 0;
        }
        cursorActive_ = false;
    }
    detail_.setItem(item, standard_);
    updateTransport();
}

void MeterEditor::pumpAnalyzer()
{
    const double rate = processor_.analyzerSampleRate();
    for (;;) {
        const int n = processor_.readAnalyzer(analyzerL_.data(), analyzerR_.data(), kAnalyzerBlock);
        if (n <= 0)
            break;
        if (mode_ == Mode::Live) {
            if (mainView_ == ui::MainView::Spectrum)
                spectrum_.push(analyzerL_.data(), analyzerR_.data(), n, rate);
            else if (mainView_ == ui::MainView::Vectorscope)
                vectorscope_.push(analyzerL_.data(), analyzerR_.data(), n);
        } else {
            detail_.pushAnalyzer(analyzerL_.data(), analyzerR_.data(), n, rate);
        }
        if (n < kAnalyzerBlock)
            break;
    }
}

//==============================================================================
void MeterEditor::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const double elapsed = (now - lastTickMs_) / 1000.0;
    lastTickMs_ = now;

    if (bridge_ != nullptr)
        attachDeviceManager(); // set by the application after the editor exists

    if (processor_.layoutGeneration() != layoutGeneration_)
        refreshLayout();
    if (ui::meterOptionsGeneration() != optionsGeneration_)
        applyMeterOptions(); // changed in Settings (this or another window)
    if (processor_.autoResetCount() != autoResets_) {
        autoResets_ = processor_.autoResetCount(); // host transport started ("Reset on play")
        clearLiveDisplays();
    }

    loudness::Readings r;
    bool updated = false;
    float stepPeak = 0.0f; // highest channel true peak of the steps received
    while (processor_.pullReadings(r)) {
        latest_ = r;
        updated = true;
        for (std::uint32_t c = 0; c < juce::jmin<std::uint32_t>(r.numChannels, loudness::kMaxChannels); ++c)
            stepPeak = std::max(stepPeak, r.channelTruePeak[c]);
        logger_.add(r, limits_.overs(), limits_.unders());
    }
    while (auto point = processor_.popHistory()) {
        radar_.pushShortTerm(point->shortTermLufs);
        history_.push(point->momentaryLufs, point->shortTermLufs);
        if (point->shortTermFull) { // same values as the meter's loudness range
            histogram_.add(point->shortTermLufs);
            limits_.add(point->shortTermLufs, standard_);
        }
    }

    // "Peak" lamp: lit while the true peak exceeds the alert level, then for
    // the hold time (or until reset).
    const auto alert = ui::peakAlertLevel(standard_);
    const double alertHold = ui::meterOptions().peakAlertHoldSeconds;
    if (alert && stepPeak > 0.0f && loudness::linearToDb(stepPeak) > *alert)
        peakLampAge_ = 0.0;
    else if (alertHold >= 0.0)
        peakLampAge_ += elapsed;
    pumpAnalyzer();

    if (updated) {
        histogram_.setLoudnessRange(latest_.loudnessRangeLu);
        peaks_.update(latest_);
        radar_.setMomentary(latest_.momentaryLufs);
        radar_.setElapsed(latest_.measuredSeconds);
        const bool peakLamp = alert.has_value() && peakLampAge_ <= juce::jmax(0.15, alertHold);
        const bool loudLamp = std::isfinite(latest_.momentaryLufs) && latest_.momentaryLufs > standard_.targetLufs + loudOffsetLu_;
        radar_.setLamps(peakLamp, loudLamp);
        correlation_.setValue(latest_.correlation);
        correlation_.setSurround(latest_.numChannels >= 5, latest_.surroundCorrelation);
        balance_.setValues(latest_.balance, latest_.midRatio, !std::isnan(latest_.correlation));
        history_.setIntegrated(latest_.integratedLufs);
        bars_.setValues(latest_.momentaryLufs, latest_.shortTermLufs, latest_.integratedLufs, latest_.loudnessRangeLu,
                        loudness::linearToDb(latest_.truePeakMax));
        updateLiveReadouts();
    }
    if (mode_ == Mode::Live) {
        peaks_.tick(elapsed);
        if (mainView_ == ui::MainView::Spectrum)
            spectrum_.tick(elapsed);
        else if (mainView_ == ui::MainView::Vectorscope)
            vectorscope_.tick(elapsed);
        else
            liveMainComponent()->repaint();
    } else {
        showSelectedFile();
        detail_.tick(elapsed);
    }

    if (bridge_ != nullptr && now - lastInputScanMs_ > 1500.0) {
        lastInputScanMs_ = now;
        refreshInputs(false); // OBS sources come and go
    }

    // Dropouts reported by the audio device (standalone only).
    if (now - lastXrunPollMs_ > 1000.0) {
        lastXrunPollMs_ = now;
        const int xruns = processor_.xrunCount();
        if (xruns > lastXruns_) {
            xrunsSinceOpen_ += xruns - lastXruns_;
            log::warning("audio device reported " + juce::String(xruns - lastXruns_) +
                         " buffer under/overrun(s); total " + juce::String(xruns));
        }
        if (xruns >= 0)
            lastXruns_ = xruns;
    }

    juce::String status;
    if (mode_ == Mode::Live) {
        if (loopback_ != nullptr && loopback_->isRunning()) {
            const auto out = loopback_->endpointName();
            const auto st = loopback_->state();
            status << TRANS("Loopback") << ": " << (out.isEmpty() ? TRANS("default output") : out) << " ("
                   << (st == LoopbackInput::State::Running  ? TRANS("receiving audio")
                       : st == LoopbackInput::State::Silent ? TRANS("silence: nothing is playing on this output")
                                                            : TRANS("waiting for audio"))
                   << ")\n";
        } else if (bridge_ != nullptr && bridge_->isRunning()) {
            status << "OBS: " << bridge_->sourceName() << " ("
                   << (bridge_->state() == BridgeInput::State::Connected ? TRANS("receiving audio")
                                                                         : TRANS("waiting for audio"))
                   << ")\n";
        }
        status << juce::String(processor_.measuredSampleRate() / 1000.0, 1) << " kHz  |  "
               << ui::layoutDisplayName(juce::String(processor_.measuredLayout().name())) << " ("
               << juce::String(latest_.numChannels) << " ch)";
        if (bridge_ != nullptr && bridge_->isRunning())
            status << "  |  " << TRANS("Dropouts") << ": " << juce::String(static_cast<juce::int64>(bridge_->overruns()));
        else if (processor_.xrunCount() >= 0)
            status << "  |  " << TRANS("Dropouts") << ": " << juce::String(xrunsSinceOpen_);
        if (processor_.isPaused())
            status << "  |  " << TRANS("Paused");
        if (!fileModeAvailable() && processor_.hostTransport() >= 0)
            status << "  |  " << TRANS("Host") << ": "
                   << (processor_.hostTransport() == 1 ? TRANS("playing") : TRANS("stopped"));
    } else {
        status << TRANS("Pending") << ": " << pool_.count(media::Status::Pending) << "  |  " << TRANS("Analysing") << ": "
               << pool_.count(media::Status::Analysing) << "  |  " << TRANS("Analysed") << ": "
               << pool_.count(media::Status::Analysed);
        if (pool_.isPaused())
            status << "  |  " << TRANS("Paused");
    }
    if (status != statusText_) {
        statusText_ = status;
        repaint(getLocalBounds().removeFromBottom(px(kFooterHeight)));
    }
}

void MeterEditor::updateLiveReadouts()
{
    const auto& r = latest_;
    ui::ReadoutValues v;
    v.integrated = r.integratedLufs;
    v.truePeakDb = r.step > 0 ? loudness::linearToDb(r.truePeakMax) : loudness::Readings::kNaN;
    v.maxShortTerm = r.maxShortTermLufs;
    v.maxMomentary = r.maxMomentaryLufs;
    v.loudnessRange = r.loudnessRangeLu;
    v.shortTerm = r.shortTermLufs;
    v.momentary = r.momentaryLufs;
    v.sliding = r.slidingLufs;
    v.downmixLu = r.downmixShortTermLu;
    v.overs = limits_.overs();
    v.unders = limits_.unders();
    readouts_.setRows(ui::buildReadouts(v, standard_));
}

void MeterEditor::paint(juce::Graphics& g)
{
    theme::setUiScale(scale_);
    theme::drawBackdrop(g, getLocalBounds());

    const int headerH = px(kHeaderHeight), footerH = px(kFooterHeight);
    auto header = getLocalBounds().removeFromTop(headerH).toFloat();
    auto footer = getLocalBounds().removeFromBottom(footerH).toFloat();
    for (auto bar : {header, footer}) {
        g.setColour(surface);
        g.fillRect(bar);
        g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.06f), 0.0f, bar.getY(),
                                               juce::Colours::white.withAlpha(0.0f), 0.0f, bar.getBottom(), false));
        g.fillRect(bar);
    }
    g.setColour(juce::Colours::white.withAlpha(0.10f));
    g.drawHorizontalLine(static_cast<int>(header.getBottom()) - 1, 0.0f, static_cast<float>(getWidth()));
    g.drawHorizontalLine(static_cast<int>(footer.getY()), 0.0f, static_cast<float>(getWidth()));

    // Logo and product name.
    auto titleArea = header.reduced(theme::px(kMargin + 2.0f), 0.0f).withWidth(theme::px(190.0f));
    const float logoSize = theme::px(26.0f);
    theme::drawLogo(g, titleArea.removeFromLeft(logoSize).withSizeKeepingCentre(logoSize, logoSize));
    titleArea.removeFromLeft(theme::px(9.0f));
    g.setColour(text);
    g.setFont(theme::font(theme::type::title, true));
    g.drawFittedText(LM_PRODUCT_NAME, titleArea.toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);

    // Target in the centre of the footer: caption above the value, the two
    // centred as one block, the separator on the centre line.
    const float targetW = theme::px(240.0f);
    {
        const auto captionFont = theme::font(theme::type::caption);
        const auto valueFont = theme::font(theme::type::title);
        const float gap = theme::px(3.0f);
        const float blockH = captionFont.getHeight() + gap + valueFont.getHeight();
        const float top = footer.getCentreY() - blockH * 0.5f;
        const float cx = footer.getCentreX();
        g.setColour(textDim);
        g.setFont(captionFont);
        g.drawText(TRANS("Target"), juce::Rectangle<float>(cx - targetW * 0.5f, top, targetW, captionFont.getHeight()),
                   juce::Justification::centred, false);

        const juce::String loudness =
            juce::String(standard_.targetLufs, std::abs(standard_.targetLufs - std::round(standard_.targetLufs)) > 0.01 ? 1 : 0) +
            (ui::meterOptions().unit == ui::LoudnessUnit::Lkfs ? " LKFS" : " LUFS");
        const auto valueRow = juce::Rectangle<float>(cx - targetW * 0.5f, top + captionFont.getHeight() + gap, targetW,
                                                     valueFont.getHeight());
        g.setColour(text);
        g.setFont(valueFont);
        if (standard_.maxTruePeakDbtp) {
            const float half = theme::px(10.0f); // space each side of the separator
            g.drawText(loudness, valueRow.withRight(cx - half), juce::Justification::centredRight, false);
            g.drawText(juce::String(*standard_.maxTruePeakDbtp, 0) + " dBTP", valueRow.withLeft(cx + half),
                       juce::Justification::centredLeft, false);
            g.setColour(textFaint);
            g.fillRect(juce::Rectangle<float>(cx - 0.5f, valueRow.getY() + valueRow.getHeight() * 0.18f, 1.0f,
                                              valueRow.getHeight() * 0.64f));
        } else {
            g.drawText(loudness, valueRow, juce::Justification::centred, false);
        }
    }

    // Status between the footer buttons and the target.
    float statusLeft = footer.getX() + theme::px(kMargin);
    if (mode_ == Mode::Live)
        statusLeft = static_cast<float>(followButton_.isVisible() ? resetOnPlayButton_.getRight() : logButton_.getRight()) +
                     theme::px(12.0f);
    const auto statusArea = juce::Rectangle<float>(statusLeft, footer.getY(), footer.getCentreX() - targetW * 0.5f - statusLeft,
                                                   footer.getHeight());
    if (statusArea.getWidth() > 60.0f) {
        g.setColour(textDim);
        g.setFont(theme::font(theme::type::small));
        g.drawFittedText(statusText_, statusArea.toNearestInt(), juce::Justification::centredLeft, 2, 0.75f);
    }

    if (mode_ == Mode::Live) {
        const auto report = loudness::evaluate(latest_, standard_);
        auto badge = footer.removeFromRight(theme::px(160.0f)).reduced(theme::px(kMargin), theme::px(11.0f));
        const auto c = theme::verdictColour(report.overall);
        theme::drawGlass(g, badge, badge.getHeight() * 0.5f, c.withAlpha(0.22f));
        g.setColour(c.brighter(0.2f));
        g.setFont(theme::font(theme::type::emphasis, true));
        g.drawFittedText(verdictText(report.overall), badge.toNearestInt(), juce::Justification::centred, 1, 0.7f);

        // Glass panes behind the live groups.
        const float e = theme::px(6.0f);
        theme::drawGlass(g, liveMainComponent()->getBounds().toFloat().expanded(e), theme::px(16.0f));
        theme::drawGlass(g, readouts_.getBounds().toFloat().expanded(e), theme::px(16.0f));
        auto right = peaks_.getBounds().getUnion(balance_.getBounds()).getUnion(correlation_.getBounds());
        theme::drawGlass(g, right.toFloat().expanded(e), theme::px(16.0f));
    }
}

void MeterEditor::resized()
{
    scale_ = juce::jlimit(0.75f, 2.4f, juce::jmin(static_cast<float>(getWidth()) / 1180.0f,
                                                   static_cast<float>(getHeight()) / 700.0f));
    theme::setUiScale(scale_);

    auto area = getLocalBounds();
    auto header = area.removeFromTop(px(kHeaderHeight)).reduced(px(kMargin), px(10.0f));
    auto footer = area.removeFromBottom(px(kFooterHeight)).reduced(px(kMargin), px(10.0f));
    area.reduce(px(kMargin + 6.0f), px(kMargin + 6.0f));

    header.removeFromLeft(px(190.0f));
    settingsButton_.setBounds(header.removeFromRight(header.getHeight()));
    header.removeFromRight(px(kMargin));
    if (fileModeAvailable()) {
        liveButton_.setBounds(header.removeFromLeft(px(92.0f)));
        header.removeFromLeft(px(4.0f));
        fileButton_.setBounds(header.removeFromLeft(px(92.0f)));
        header.removeFromLeft(px(kMargin + 4.0f));
    }
    viewBox_.setBounds(header.removeFromLeft(juce::jmin(px(230.0f), header.getWidth() / 3)));
    header.removeFromLeft(px(kMargin));
    const int remaining = header.getWidth();
    const bool showInput = inputBox_.isVisible();
    standardBox_.setBounds(header.removeFromRight(showInput ? juce::jmin(px(300.0f), remaining * 45 / 100)
                                                            : juce::jmin(px(340.0f), remaining)));
    if (showInput) {
        header.removeFromRight(px(kMargin));
        inputBox_.setBounds(header.removeFromRight(juce::jmin(px(340.0f), header.getWidth())));
    }

    pauseButton_.setBounds(footer.removeFromLeft(px(118.0f)));
    footer.removeFromLeft(px(6.0f));
    resetButton_.setBounds(footer.removeFromLeft(px(118.0f)));
    footer.removeFromLeft(px(6.0f));
    logButton_.setBounds(footer.removeFromLeft(px(76.0f)));
    if (!fileModeAvailable()) {
        footer.removeFromLeft(px(10.0f));
        followButton_.setBounds(footer.removeFromLeft(px(132.0f)));
        footer.removeFromLeft(px(6.0f));
        resetOnPlayButton_.setBounds(footer.removeFromLeft(px(118.0f)));
    }
    // Monitoring sits left of the verdict badge.
    auto rightSide = footer.removeFromRight(px(160.0f) + px(190.0f));
    liveMonitor_.setBounds(rightSide.removeFromLeft(px(180.0f)).reduced(0, px(2.0f)));

    if (mode_ == Mode::Live) {
        const int channels = juce::jmax(1, static_cast<int>(processor_.measuredLayout().size()));
        const int rightWidth = juce::jlimit(px(200.0f), px(520.0f), px(60.0f) + channels * px(30.0f));
        auto right = area.removeFromRight(rightWidth);
        area.removeFromRight(px(kMargin + 12.0f));
        const bool square = mainView_ == ui::MainView::Radar || mainView_ == ui::MainView::Vectorscope;
        const int mainSize = square ? juce::jmin(area.getHeight(), static_cast<int>(static_cast<float>(area.getWidth()) * 0.62f))
                                    : static_cast<int>(static_cast<float>(area.getWidth()) * 0.64f);
        // The readouts never need more than about their height in width: in a
        // wide window the spare width goes to the main display.
        const int readoutsMax = juce::jmax(px(380.0f), area.getHeight());
        const int spare = area.getWidth() - mainSize - px(kMargin + 12.0f) - readoutsMax;
        const auto mainArea = area.removeFromLeft(mainSize + juce::jmax(0, spare));
        for (juce::Component* c : std::initializer_list<juce::Component*>{&radar_, &history_, &bars_, &histogram_, &spectrum_, &vectorscope_})
            c->setBounds(mainArea);
        area.removeFromLeft(px(kMargin + 12.0f));
        readouts_.setBounds(area);

        auto bottom = right.removeFromBottom(juce::jmin(px(processor_.measuredLayout().size() >= 5 ? 240.0f : 210.0f),
                                                        right.getHeight() * 2 / 5));
        peaks_.setBounds(right);
        bottom.removeFromTop(px(8.0f));
        correlation_.setBounds(bottom.removeFromTop(px(processor_.measuredLayout().size() >= 5 ? 96.0f : 66.0f)));
        bottom.removeFromTop(px(6.0f));
        balance_.setBounds(bottom);
    } else {
        poolView_.setBounds(area.removeFromLeft(juce::jlimit(px(280.0f), px(480.0f), area.getWidth() / 3)));
        area.removeFromLeft(px(kMargin));
        detail_.setBounds(area);
    }
}

} // namespace lm
