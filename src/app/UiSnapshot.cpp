// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UiSnapshot.h"

#include "AppSettings.h"
#include "Localisation.h"
#include "Log.h"
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "ui/MeterOptions.h"
#include "ui/SettingsView.h"
#include "ui/Theme.h"

#include <cmath>
#include <random>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

namespace lm {

namespace {

constexpr double kSampleRate = 48000.0;
constexpr int kBlock = 480;
constexpr double kProgrammeSeconds = 240.0;

/// Feeds a synthetic programme (modulated noise and tones around -23 LUFS,
/// with a few loud passages) to the processor faster than real time.
class Feeder final : public juce::Thread {
public:
    explicit Feeder(MeterProcessor& p) : juce::Thread("ui snapshot feeder"), processor_(p) {}
    ~Feeder() override { stopThread(4000); }

    void run() override
    {
        juce::AudioBuffer<float> buffer(2, kBlock);
        juce::MidiBuffer midi;
        std::mt19937 rng(1234);
        std::normal_distribution<float> noise(0.0f, 1.0f);
        float lowL = 0.0f, lowR = 0.0f;
        const auto blocks = static_cast<int>(kProgrammeSeconds * kSampleRate / kBlock);
        for (int b = 0; b < blocks && !threadShouldExit(); ++b) {
            for (int i = 0; i < kBlock; ++i) {
                const double t = (static_cast<double>(b) * kBlock + i) / kSampleRate;
                // Phrase-like envelope with slow level drift and two loud passages.
                double env = 0.55 + 0.45 * std::sin(2.0 * juce::MathConstants<double>::pi * t / 2.7);
                env *= 0.8 + 0.2 * std::sin(2.0 * juce::MathConstants<double>::pi * t / 41.0);
                if ((t > 95.0 && t < 110.0) || (t > 180.0 && t < 186.0))
                    env *= 3.2;
                if (t > 140.0 && t < 150.0)
                    env *= 0.15;
                const float common = noise(rng);
                lowL = 0.97f * lowL + 0.03f * (0.7f * common + 0.3f * noise(rng));
                lowR = 0.97f * lowR + 0.03f * (0.7f * common + 0.3f * noise(rng));
                const auto tone = static_cast<float>(0.3 * std::sin(2.0 * juce::MathConstants<double>::pi * 220.0 * t));
                const auto gain = static_cast<float>(0.075 * env);
                buffer.setSample(0, i, gain * (6.0f * lowL + tone));
                buffer.setSample(1, i, gain * (6.0f * lowR + 0.8f * tone));
            }
            processor_.processBlock(buffer, midi);
            if ((b & 63) == 0)
                juce::Thread::sleep(1); // let the UI drain the history queue
        }
    }

private:
    MeterProcessor& processor_;
};

class SnapshotSession final : private juce::Timer {
public:
    SnapshotSession(const juce::String& commandLine, std::function<void(int)> onFinished)
        : onFinished_(std::move(onFinished))
    {
        juce::StringArray args;
        args.addTokens(commandLine, true);
        args.trim();
        args.removeEmptyStrings();
        for (int i = 0; i < args.size(); ++i) {
            const auto a = args[i].unquoted();
            if (a == "--render-ui" && i + 1 < args.size())
                outDir_ = juce::File::getCurrentWorkingDirectory().getChildFile(args[++i].unquoted());
            else if (a == "--lang" && i + 1 < args.size())
                language_ = args[++i].unquoted();
            else if (a == "--obs-source" && i + 1 < args.size())
                obsSource_ = args[++i].unquoted();
            else if (a == "--loopback")
                loopback_ = true;
            else if (a == "--with-ffmpeg")
                withFfmpeg_ = true;
            else if (!a.startsWith("-"))
                files_.add(juce::File::getCurrentWorkingDirectory().getChildFile(a));
        }
        if (outDir_ == juce::File{}) {
            log::error("--render-ui needs an output folder");
            finish(2);
            return;
        }
        outDir_.createDirectory();

        // The editor stores these preferences; restore them when done.
        const juce::SharedResourcePointer<AppSettings> settings;
        savedViewMode_ = settings->getString(ui::prefs::viewMode);
        savedLiveInput_ = settings->getString(ui::prefs::liveInput);
        savedMainView_ = settings->getString(ui::prefs::mainView);

        juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
        processor_.reset(dynamic_cast<MeterProcessor*>(createPluginFilter()));
        juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Undefined);
        if (language_.isNotEmpty()) // after the processor, which applies the saved language
            i18n::apply(language_);
        processor_->setPlayConfigDetails(2, 2, kSampleRate, kBlock);
        processor_->prepareToPlay(kSampleRate, kBlock);

        editor_.reset(dynamic_cast<MeterEditor*>(processor_->createEditor()));
        if (!withFfmpeg_)
            editor_->setFfmpegTools({});
        editor_->showLiveMode();
        editor_->setSize(1280, 760);
        editor_->setVisible(true);

        if (loopback_) {
            editor_->useLoopbackInput({}); // default output, measured in real time
        } else if (obsSource_.isNotEmpty()) {
            editor_->useObsInput(obsSource_); // measured from the local bridge in real time
        } else {
            feeder_ = std::make_unique<Feeder>(*processor_);
            feeder_->startThread();
        }
        startTimer(100);
    }

    ~SnapshotSession() override
    {
        stopTimer();
        feeder_ = nullptr;
        editor_ = nullptr;
        processor_ = nullptr;
        if (outDir_ != juce::File{}) {
            const juce::SharedResourcePointer<AppSettings> settings;
            settings->set(ui::prefs::viewMode, savedViewMode_);
            settings->set(ui::prefs::liveInput, savedLiveInput_);
            settings->set(ui::prefs::mainView, savedMainView_);
        }
    }

private:
    enum class Stage { Live, Views, Files, Playing, Done };

    void timerCallback() override
    {
        ++ticks_;
        if (stage_ == Stage::Live) {
            // OBS input: 8 s of real-time audio. Synthetic feed: wait for the
            // feeder, then 0.5 s so the editor's 30 Hz timer drains the queues.
            if (realTime() ? ticks_ < 80 : feeder_->isThreadRunning())
                return;
            if (!realTime() && ++settle_ < 5)
                return;
            render("live.png", 1280, 760);
            render("live-small.png", 900, 560);
            render("live-large.png", 1920, 1080);
            render("live-wide.png", 1600, 600);
            render("live-tall.png", 800, 900);
            renderSettings();
            renderPopups();
            stage_ = Stage::Views;
            view_ = 1;
            ticks_ = 0;
        } else if (stage_ == Stage::Views) {
            // Each display: select it, feed 1 s of programme (the spectrum and the
            // vectorscope need fresh audio), let the editor timer run, render.
            if (ticks_ == 1) {
                editor_->showMainView(static_cast<ui::MainView>(view_));
                feedSynchronously(1.0);
                return;
            }
            if (ticks_ < 5)
                return;
            render("live-view" + juce::String(view_) + ".png", 1280, 760);
            ticks_ = 0;
            if (++view_ < ui::kMainViewCount)
                return;
            editor_->showMainView(ui::MainView::Radar);
            if (files_.isEmpty()) {
                finish(0);
                return;
            }
            editor_->setSize(1280, 760);
            editor_->showFileMode();
            render("file-empty.png", 1280, 760); // no file selected yet
            editor_->addFiles(files_);
            stage_ = Stage::Files;
            ticks_ = 0;
        } else if (stage_ == Stage::Files) {
            if (editor_->fileAnalysisBusy() && (ticks_ == 3 || ticks_ == 6 || ticks_ == 10))
                render("file-progress-" + juce::String(ticks_) + ".png", 1280, 760); // partial results while analysing
            if ((editor_->fileAnalysisBusy() || ticks_ < 5) && ticks_ < 1200)
                return;
            render("file.png", 1280, 760);
            editor_->exportReports(outDir_);
            render("file-small.png", 900, 560);
            render("file-large.png", 1920, 1080);
            editor_->seekFile(20.0);
            render("file-cursor.png", 1280, 760);
            editor_->showMainView(ui::MainView::History);
            render("file-cursor-history.png", 1280, 760);
            editor_->showMainView(ui::MainView::Radar);
            playbackOk_ = checkPlayback();
            stage_ = Stage::Playing;
            ticks_ = 0;
        } else if (stage_ == Stage::Playing) {
            // Keep playing in "real time" (100 ms of audio per 100 ms tick) so
            // the editor timer passes the played audio to the file meters.
            juce::AudioBuffer<float> buffer(2, kBlock);
            juce::MidiBuffer midi;
            for (int b = 0; b < static_cast<int>(0.1 * kSampleRate / kBlock); ++b) {
                buffer.clear();
                processor_->processBlock(buffer, midi);
            }
            if (ticks_ < 15)
                return;
            render("file-playing.png", 1280, 760);
            render("file-playing-small.png", 900, 560);
            editor_->playFile(); // pause
            finish(playbackOk_ ? 0 : 3);
        }
    }

    void feedSynchronously(double seconds)
    {
        if (realTime())
            return; // the OBS / loopback input keeps feeding in real time
        juce::AudioBuffer<float> buffer(2, kBlock);
        juce::MidiBuffer midi;
        std::mt19937 rng(99);
        std::normal_distribution<float> noise(0.0f, 1.0f);
        float lowL = 0.0f, lowR = 0.0f;
        const auto blocks = static_cast<int>(seconds * kSampleRate / kBlock);
        for (int b = 0; b < blocks; ++b) {
            for (int i = 0; i < kBlock; ++i) {
                const double t = (static_cast<double>(b) * kBlock + i) / kSampleRate;
                const float common = noise(rng);
                lowL = 0.9f * lowL + 0.1f * (0.6f * common + 0.4f * noise(rng));
                lowR = 0.9f * lowR + 0.1f * (0.6f * common + 0.4f * noise(rng));
                const auto tone = static_cast<float>(0.25 * std::sin(2.0 * juce::MathConstants<double>::pi * 440.0 * t));
                buffer.setSample(0, i, 0.12f * (3.0f * lowL + tone));
                buffer.setSample(1, i, 0.12f * (3.0f * lowR + 0.6f * tone));
            }
            processor_->processBlock(buffer, midi);
        }
    }

    [[nodiscard]] bool realTime() const { return loopback_ || obsSource_.isNotEmpty(); }

    /// Plays the selected file from the cursor and runs the audio callback by
    /// hand: the outputs must carry the file (monitoring of file playback is on
    /// by default).
    bool checkPlayback()
    {
        editor_->playFile();
        juce::AudioBuffer<float> buffer(2, kBlock);
        juce::MidiBuffer midi;
        double sum = 0.0;
        std::int64_t count = 0;
        for (int b = 0; b < 300; ++b) { // 3 s of audio
            if (b < 100)
                juce::Thread::sleep(5); // let the decoder fill its buffer
            buffer.clear();
            processor_->processBlock(buffer, midi);
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < kBlock; ++i) {
                    const double v = buffer.getSample(ch, i);
                    sum += v * v;
                    ++count;
                }
        }
        const double rmsDb = 10.0 * std::log10(sum / static_cast<double>(juce::jmax<std::int64_t>(1, count)) + 1.0e-20);
        const bool ok = rmsDb > -60.0;
        (ok ? log::info : log::error)("playback check: output RMS " + juce::String(rmsDb, 1) + " dBFS" +
                                      (ok ? "" : " (no audio at the outputs)"));
        return ok;
    }

    void render(const juce::String& name, int w, int h)
    {
        editor_->setSize(w, h);
        // Two message-thread passes so child layouts settle before painting.
        editor_->resized();
        const auto image = editor_->createComponentSnapshot(editor_->getLocalBounds(), true, 1.0f);
        write(image, name);
    }

    /// The standard list (scrollable popup) and a long tooltip, at the normal
    /// and at a maximised size.
    void renderPopups()
    {
        for (const auto& [w, h, suffix] : {std::tuple{1280, 760, ""}, std::tuple{1920, 1080, "-large"}}) {
            editor_->setSize(w, h);
            editor_->resized();
            (void) editor_->createComponentSnapshot(editor_->getLocalBounds(), true, 1.0f); // layout and scale settle
            editor_->openStandardList();
            write(editor_->createComponentSnapshot(editor_->getLocalBounds(), true, 1.0f),
                  juce::String("list-standard") + suffix + ".png");
            editor_->closeLists();

            theme::LookAndFeel lf;
            const auto* netflix = loudness::findStandard("netflix");
            const juce::String tip = TRANS("Delivery standard used for targets and compliance colours") + "\n\n" +
                                     (netflix != nullptr ? ui::standardReference(*netflix) : juce::String());
            const auto b = lf.getTooltipBounds(tip, {w / 2, h / 2}, {0, 0, w, h});
            juce::Image image(juce::Image::ARGB, b.getWidth() + 20, b.getHeight() + 20, true);
            {
                juce::Graphics g(image);
                g.fillAll(juce::Colour(0xff202226));
                g.setOrigin(10, 10);
                lf.drawTooltip(g, tip, b.getWidth(), b.getHeight());
            }
            write(image, juce::String("tooltip") + suffix + ".png");
        }
    }

    void renderSettings()
    {
        // Walking the tabs would remember the last one: keep the user's choice.
        const juce::SharedResourcePointer<AppSettings> settings;
        const auto savedTab = settings->getString(ui::prefs::settingsTab);
        const juce::ScopeGuard restoreTab{[&] {
            settings->set(ui::prefs::settingsTab, savedTab.isEmpty() ? juce::var() : juce::var(savedTab));
        }};
        ui::SettingsView view({});
        view.setVisible(true);
        for (int page = 0; page < view.numPages(); ++page) {
            view.showPage(page);
            write(view.createComponentSnapshot(view.getLocalBounds(), true, 1.0f),
                  page == 0 ? juce::String("settings.png") : "settings_" + juce::String(page + 1) + ".png");
        }
    }

    void write(const juce::Image& image, const juce::String& name)
    {
        const auto file = outDir_.getChildFile(name);
        file.deleteFile();
        juce::FileOutputStream out(file);
        juce::PNGImageFormat png;
        if (!out.openedOk() || !png.writeImageToStream(image, out))
            log::error("could not write " + file.getFullPathName());
    }

    void finish(int code)
    {
        stopTimer();
        stage_ = Stage::Done;
        auto callback = onFinished_;
        juce::MessageManager::callAsync([callback, code] {
            if (callback)
                callback(code);
        });
    }

    std::function<void(int)> onFinished_;
    juce::File outDir_;
    juce::Array<juce::File> files_;
    juce::String language_;
    juce::String obsSource_;
    juce::String savedViewMode_, savedLiveInput_, savedMainView_;
    bool withFfmpeg_ = false;
    bool loopback_ = false;
    bool playbackOk_ = false;
    std::unique_ptr<MeterProcessor> processor_;
    std::unique_ptr<MeterEditor> editor_;
    std::unique_ptr<Feeder> feeder_;
    Stage stage_ = Stage::Live;
    int ticks_ = 0;
    int settle_ = 0;
    int view_ = 1;
};

std::unique_ptr<SnapshotSession> session;

} // namespace

void runUiSnapshot(const juce::String& commandLine, std::function<void(int)> onFinished)
{
    session = std::make_unique<SnapshotSession>(commandLine, [onFinished](int code) {
        session = nullptr;
        if (onFinished)
            onFinished(code);
    });
}

} // namespace lm
