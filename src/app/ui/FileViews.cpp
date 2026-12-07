// SPDX-License-Identifier: AGPL-3.0-or-later
#include "FileViews.h"

#include "MeterOptions.h"
#include "../Reports.h"

#include "Theme.h"

#include <cmath>
#include <limits>

namespace lm::ui {

using namespace theme::colours;

namespace {

const juce::String kNote = juce::String(juce::CharPointer_UTF8("\xe2\x99\xaa"));

juce::Colour statusColour(media::Status s)
{
    switch (s) {
    case media::Status::Pending: return textDim;
    case media::Status::Analysing: return accent;
    case media::Status::Analysed: return pass;
    case media::Status::Failed: return fail;
    case media::Status::Cancelled: return warning;
    }
    return textDim;
}

juce::String formatLine(const media::AnalysisResult& r)
{
    juce::StringArray parts;
    if (r.container.isNotEmpty())
        parts.add(r.container);
    if (r.codec.isNotEmpty())
        parts.add(r.codec);
    if (r.sampleRate > 0)
        parts.add(juce::String(r.sampleRate / 1000.0, 1) + " kHz");
    if (r.numChannels > 0)
        parts.add(layoutDisplayName(r.layoutName) + " (" + juce::String(r.numChannels) + " ch)");
    if (r.audioStreamCount > 1)
        parts.add(TRANS("audio track") + " " + juce::String(r.audioStream + 1) + "/" +
                  juce::String(r.audioStreamCount));
    return parts.joinIntoString("  |  ");
}

} // namespace

juce::String statusText(media::Status status, double progress)
{
    switch (status) {
    case media::Status::Pending: return TRANS("Pending");
    case media::Status::Analysing: return TRANS("Analysing") + " " + juce::String(juce::roundToInt(progress * 100)) + "%";
    case media::Status::Analysed: return TRANS("Analysed");
    case media::Status::Failed: return TRANS("Error");
    case media::Status::Cancelled: return TRANS("Cancelled");
    }
    return {};
}

//==============================================================================
namespace {
enum PoolAction {
    kAnalyseSelected = 1,
    kAnalyseFailed,
    kAnalyseAll,
    kStopAnalyses,
    kAddFiles,
    kRemoveSelected,
    kPauseResume,
    kShowInFolder,
    kClearList
};
} // namespace

MediaPoolView::MediaPoolView(media::MediaPool& pool) : pool_(pool)
{
    standard_ = *loudness::findStandard("ebu-r128");
    list_.setModel(this);
    list_.setRowHeight(46);
    list_.setMultipleSelectionEnabled(false);
    list_.setColour(juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    addAndMakeVisible(list_);

    addButton_.onClick = [this] {
        if (onAddFiles)
            onAddFiles();
    };
    removeButton_.onClick = [this] { runAction(kRemoveSelected); };
    analyseButton_.onClick = [this] { showAnalyseMenu(); };
    pauseButton_.onClick = [this] { runAction(kPauseResume); };
    clearButton_.onClick = [this] { confirmClear(); };
    for (auto* b : {&addButton_, &removeButton_, &analyseButton_, &pauseButton_, &clearButton_})
        addAndMakeVisible(b);

    retranslate();
    pool_.addChangeListener(this);
    changeListenerCallback(&pool_);
}

MediaPoolView::~MediaPoolView() { pool_.removeChangeListener(this); }


void MediaPoolView::confirmClear()
{
    if (items_.empty())
        return;
    juce::Component::SafePointer<MediaPoolView> safe(this);
    juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon, TRANS("Clear the list"),
                                       TRANS("Remove every file from the list? Running analyses stop."),
                                       TRANS("Clear"), TRANS("Cancel"), this,
                                       juce::ModalCallbackFunction::create([safe](int r) {
                                           if (safe != nullptr && r != 0)
                                               safe->pool_.clear();
                                       }));
}

void MediaPoolView::runAction(int action)
{
    switch (action) {
    case kAnalyseSelected: pool_.reanalyse(selectedId_); break;
    case kAnalyseFailed: pool_.analyseAll(); break;
    case kAnalyseAll:
        for (const auto& i : pool_.snapshot())
            pool_.reanalyse(i->id);
        break;
    case kStopAnalyses: pool_.cancelCurrent(); break;
    case kAddFiles:
        if (onAddFiles)
            onAddFiles();
        break;
    case kRemoveSelected:
        if (selectedId_ != 0)
            pool_.remove(selectedId_);
        break;
    case kPauseResume: pool_.setPaused(!pool_.isPaused()); break;
    case kShowInFolder:
        if (const auto item = pool_.find(selectedId_))
            item->file.revealToUser();
        break;
    case kClearList: confirmClear(); break;
    default: break;
    }
}

void MediaPoolView::showAnalyseMenu()
{
    juce::PopupMenu m;
    const auto selected = pool_.find(selectedId_);
    m.addItem(kAnalyseSelected, TRANS("Analyse the selected file again"), selected != nullptr);
    m.addItem(kAnalyseFailed, TRANS("Analyse the files that failed or were stopped"),
              pool_.count(media::Status::Failed) + pool_.count(media::Status::Cancelled) > 0);
    m.addItem(kAnalyseAll, TRANS("Analyse every file again"), !items_.empty());
    m.addSeparator();
    m.addItem(kStopAnalyses, TRANS("Stop the running analyses"), pool_.count(media::Status::Analysing) > 0);
    juce::Component::SafePointer<MediaPoolView> safe(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&analyseButton_), [safe](int r) {
        if (safe != nullptr)
            safe->runAction(r);
    });
}

void MediaPoolView::showContextMenu()
{
    const auto selected = pool_.find(selectedId_);
    const bool any = !items_.empty();
    juce::PopupMenu m;
    m.addItem(kAddFiles, TRANS("Add files..."));
    m.addSeparator();
    m.addItem(kAnalyseSelected, TRANS("Analyse the selected file again"), selected != nullptr);
    m.addItem(kAnalyseFailed, TRANS("Analyse the files that failed or were stopped"),
              pool_.count(media::Status::Failed) + pool_.count(media::Status::Cancelled) > 0);
    m.addItem(kAnalyseAll, TRANS("Analyse every file again"), any);
    m.addItem(kPauseResume, pool_.isPaused() ? TRANS("Resume the analyses") : TRANS("Pause the analyses"),
              any || pool_.isPaused());
    m.addItem(kStopAnalyses, TRANS("Stop the running analyses"), pool_.count(media::Status::Analysing) > 0);
    m.addSeparator();
    m.addItem(kShowInFolder, TRANS("Show in folder"), selected != nullptr);
    m.addItem(kRemoveSelected, TRANS("Remove the selected file from the list"), selected != nullptr);
    m.addItem(kClearList, TRANS("Clear the list") + "...", any);
    juce::Component::SafePointer<MediaPoolView> safe(this);
    m.showMenuAsync(juce::PopupMenu::Options().withMousePosition(), [safe](int r) {
        if (safe != nullptr)
            safe->runAction(r);
    });
}

void MediaPoolView::listBoxItemClicked(int row, const juce::MouseEvent& e)
{
    if (!e.mods.isPopupMenu())
        return;
    list_.selectRow(row); // the menu acts on the file under the pointer
    showContextMenu();
}

void MediaPoolView::backgroundClicked(const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        showContextMenu();
}

void MediaPoolView::mouseDown(const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        showContextMenu();
}

void MediaPoolView::updatePauseButton()
{
    const bool paused = pool_.isPaused();
    pauseButton_.setIcon(paused ? Icon::Play : Icon::Pause);
    pauseButton_.setToggleState(paused, juce::dontSendNotification);
    pauseButton_.setTooltip(paused ? TRANS("Resume the analyses") : TRANS("Pause the analyses"));
    if (pauseButton_.getButtonText().isNotEmpty())
        pauseButton_.setButtonText(paused ? TRANS("Resume") : TRANS("Pause"));
}

void MediaPoolView::setStandard(const loudness::LoudnessStandard& standard)
{
    standard_ = standard;
    list_.repaint();
}

void MediaPoolView::retranslate()
{
    addButton_.setButtonText(TRANS("Add"));
    addButton_.setTooltip(TRANS("Add audio or video files (you can also drag and drop them here)"));
    removeButton_.setTooltip(TRANS("Remove the selected file from the list"));
    analyseButton_.setTooltip(TRANS("Analyse: the selected file, the files that failed, or all of them"));
    clearButton_.setTooltip(TRANS("Clear the list"));
    resized(); // button texts
    changeListenerCallback(&pool_);
}

void MediaPoolView::changeListenerCallback(juce::ChangeBroadcaster*)
{
    items_ = pool_.snapshot();
    summary_ = TRANS("Pending") + ": " + juce::String(pool_.count(media::Status::Pending)) + "   " +
               TRANS("Analysing") + ": " + juce::String(pool_.count(media::Status::Analysing)) + "   " +
               TRANS("Analysed") + ": " + juce::String(pool_.count(media::Status::Analysed));
    if (const int failed = pool_.count(media::Status::Failed); failed > 0)
        summary_ << "   " << TRANS("Failed") << ": " << failed;
    if (pool_.isPaused())
        summary_ = TRANS("Paused") + "   " + summary_;
    updatePauseButton();
    list_.updateContent();

    int row = -1;
    for (size_t i = 0; i < items_.size(); ++i)
        if (items_[i]->id == selectedId_)
            row = static_cast<int>(i);
    if (row < 0 && !items_.empty() && selectedId_ == 0)
        row = 0;
    if (row >= 0 && list_.getSelectedRow() != row)
        list_.selectRow(row);
    if (row < 0 && selectedId_ != 0) {
        selectedId_ = 0;
        if (onSelectionChanged)
            onSelectionChanged(0);
    }
    list_.repaint();
    repaint();
}

int MediaPoolView::getNumRows() { return static_cast<int>(items_.size()); }

juce::String MediaPoolView::getTooltipForRow(int row)
{
    if (row < 0 || row >= static_cast<int>(items_.size()))
        return {};
    const auto& item = *items_[static_cast<size_t>(row)];
    juce::String tip = item.file.getFullPathName();
    if (item.status == media::Status::Failed && item.result.error.isNotEmpty())
        tip << "\n" << item.result.error;
    return tip;
}

void MediaPoolView::paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected)
{
    if (row < 0 || row >= static_cast<int>(items_.size()))
        return;
    const auto& item = *items_[static_cast<size_t>(row)];
    auto area = juce::Rectangle<float>(0, 0, static_cast<float>(width), static_cast<float>(height)).reduced(3.0f, 3.0f);

    if (selected) {
        theme::drawGlassControl(g, area, false, true, false);
        g.setColour(accent.withAlpha(0.7f));
        g.drawRoundedRectangle(area.reduced(0.5f), juce::jmin(10.0f, area.getHeight() * 0.5f), 1.2f);
    } else {
        g.setColour(juce::Colours::white.withAlpha(0.04f));
        g.fillRoundedRectangle(area, 8.0f);
    }

    // Icon: thumbnail for video, note for audio.
    auto icon = area.removeFromLeft(area.getHeight() * 1.4f).reduced(5.0f);
    if (!item.thumbnails.empty()) {
        g.drawImage(item.thumbnails.front(), icon, juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);
    } else {
        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.fillRoundedRectangle(icon, 5.0f);
        g.setColour(item.result.hasVideo ? accent : value);
        g.setFont(theme::fontPx(icon.getHeight() * 0.7f));
        g.drawText(item.result.hasVideo ? juce::String(juce::CharPointer_UTF8("\xe2\x96\xb6")) : kNote, icon,
                   juce::Justification::centred, false);
    }

    area.removeFromLeft(6.0f);
    const float h = area.getHeight();
    auto right = area.removeFromRight(juce::jmin(area.getWidth() * 0.42f, h * 2.6f));
    auto top = area.removeFromTop(h * 0.55f);

    g.setColour(text);
    g.setFont(theme::fontPx(h * 0.34f));
    g.drawText(item.file.getFileName(), top, juce::Justification::bottomLeft, true);

    g.setColour(statusColour(item.status));
    g.setFont(theme::fontPx(h * 0.28f));
    g.drawText(statusText(item.status, item.progress), area, juce::Justification::centredLeft, true);

    if (item.status == media::Status::Analysing) {
        auto bar = area.removeFromBottom(3.0f).withTrimmedRight(6.0f);
        g.setColour(juce::Colours::white.withAlpha(0.1f));
        g.fillRoundedRectangle(bar, 1.5f);
        g.setColour(accent);
        g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * static_cast<float>(item.progress)), 1.5f);
    }

    if (item.status == media::Status::Analysed) {
        const auto report = loudness::evaluate(item.result.readings, standard_);
        g.setColour(value);
        g.setFont(theme::fontPx(h * 0.4f, true));
        g.drawFittedText(theme::formatLevel(item.result.readings.integratedLufs) + " LUFS",
                         right.removeFromTop(h * 0.6f).withTrimmedRight(4.0f).toNearestInt(),
                         juce::Justification::bottomRight, 1, 0.7f);
        g.setColour(theme::verdictColour(report.overall));
        g.fillEllipse(juce::Rectangle<float>(9.0f, 9.0f).withCentre({right.getRight() - 9.0f, right.getCentreY()}));
    }
}

void MediaPoolView::selectedRowsChanged(int row)
{
    const int id = (row >= 0 && row < static_cast<int>(items_.size())) ? items_[static_cast<size_t>(row)]->id : 0;
    if (id == selectedId_)
        return;
    selectedId_ = id;
    if (onSelectionChanged)
        onSelectionChanged(id);
}

void MediaPoolView::deleteKeyPressed(int) { removeButton_.triggerClick(); }

void MediaPoolView::paint(juce::Graphics& g)
{
    theme::drawPanel(g, getLocalBounds().toFloat());
    g.setColour(textDim);
    g.setFont(theme::font(theme::type::small));
    g.drawFittedText(summary_, getLocalBounds().removeFromBottom(theme::ipx(26.0f)).reduced(theme::ipx(12.0f), 0),
                     juce::Justification::centred, 1, 0.8f);
    if (items_.empty()) {
        g.setColour(textFaint);
        g.setFont(theme::font(theme::type::control));
        g.drawFittedText(TRANS("Drop audio or video files here\nor use Add"), list_.getBounds().reduced(20),
                         juce::Justification::centred, 3);
    }
}

void MediaPoolView::resized()
{
    auto area = getLocalBounds().reduced(theme::ipx(10.0f));
    auto toolbar = area.removeFromTop(theme::ipx(34.0f));
    const int b = toolbar.getHeight();
    const int gap = theme::ipx(6.0f);
    // Wide enough: every button shows its text; otherwise icons only (with tooltips).
    const bool texts = toolbar.getWidth() >= b * 15;
    const bool paused = pool_.isPaused();
    addButton_.setButtonText(TRANS("Add"));
    removeButton_.setButtonText(texts ? TRANS("Remove") : juce::String());
    analyseButton_.setButtonText(texts ? TRANS("Analyse") : juce::String());
    pauseButton_.setButtonText(texts ? (paused ? TRANS("Resume") : TRANS("Pause")) : juce::String());
    clearButton_.setButtonText(texts ? TRANS("Clear") : juce::String());
    if (texts) {
        const int w = (toolbar.getWidth() - 4 * gap) / 5;
        for (auto* btn : {&addButton_, &removeButton_, &analyseButton_, &pauseButton_, &clearButton_}) {
            btn->setBounds(toolbar.removeFromLeft(w));
            toolbar.removeFromLeft(gap);
        }
    } else {
        addButton_.setBounds(toolbar.removeFromLeft(juce::jmin(juce::jmax(b * 3, theme::ipx(110.0f)),
                                                                toolbar.getWidth() - 4 * (b + gap))));
        for (auto* btn : {&removeButton_, &analyseButton_, &pauseButton_, &clearButton_}) {
            toolbar.removeFromLeft(gap);
            btn->setBounds(toolbar.removeFromLeft(b));
        }
    }
    area.removeFromTop(theme::ipx(8.0f));
    area.removeFromBottom(theme::ipx(22.0f));
    list_.setRowHeight(theme::ipx(50.0f));
    list_.setBounds(area);
}

//==============================================================================
MonitorControl::MonitorControl()
{
    button_.setClickingTogglesState(true);
    button_.onClick = [this] {
        const bool on = button_.getToggleState();
        button_.setIcon(on ? Icon::Speaker : Icon::SpeakerOff);
        volume_.setEnabled(on);
        if (onMonitorChanged)
            onMonitorChanged(on);
    };
    volume_.setSliderStyle(juce::Slider::LinearHorizontal);
    volume_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    volume_.setRange(0.0, 1.0);
    volume_.setSkewFactor(0.6);
    volume_.onValueChange = [this] {
        if (onVolumeChanged)
            onVolumeChanged(static_cast<float>(volume_.getValue()));
    };
    addAndMakeVisible(button_);
    addAndMakeVisible(volume_);
    retranslate();
}

void MonitorControl::setState(bool on, float gain)
{
    button_.setToggleState(on, juce::dontSendNotification);
    button_.setIcon(on ? Icon::Speaker : Icon::SpeakerOff);
    volume_.setValue(gain, juce::dontSendNotification);
    volume_.setEnabled(on);
}

void MonitorControl::retranslate()
{
    button_.setTooltip(TRANS("Monitor: listen to the audio on the output device"));
    volume_.setTooltip(TRANS("Monitor volume"));
}

void MonitorControl::resized()
{
    auto area = getLocalBounds();
    button_.setBounds(area.removeFromLeft(area.getHeight()));
    area.removeFromLeft(theme::ipx(8.0f));
    volume_.setBounds(area);
}

//==============================================================================
TransportBar::TransportBar()
{
    play_.onClick = [this] {
        if (onPlayPause)
            onPlayPause();
    };
    stop_.onClick = [this] {
        if (onStop)
            onStop();
    };
    addAndMakeVisible(play_);
    addAndMakeVisible(stop_);
    addAndMakeVisible(monitor_);
    retranslate();
}

void TransportBar::retranslate()
{
    play_.setTooltip(TRANS("Play / pause the file (click the timeline to move the cursor)"));
    stop_.setTooltip(TRANS("Stop and show the results of the whole file"));
    monitor_.retranslate();
}

void TransportBar::setState(bool playing, double position, double duration, bool cursorActive, bool enabled)
{
    play_.setIcon(playing ? Icon::Pause : Icon::Play);
    play_.setEnabled(enabled);
    stop_.setEnabled(enabled && cursorActive);
    const auto t = theme::formatDuration(position) + " / " + theme::formatDuration(duration);
    if (t != timeText_ || cursorActive != cursorActive_) {
        timeText_ = t;
        cursorActive_ = cursorActive;
        repaint();
    }
}

void TransportBar::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    area.removeFromLeft(stop_.getRight() + theme::px(12.0f));
    area.setRight(static_cast<float>(monitor_.getX()) - theme::px(12.0f));
    g.setColour(cursorActive_ ? text : textDim);
    g.setFont(theme::font(theme::type::emphasis));
    g.drawText(timeText_, area, juce::Justification::centredLeft, true);
    g.setColour(textDim);
    g.setFont(theme::font(theme::type::small));
    g.drawText(cursorActive_ ? TRANS("Readings at the cursor") : TRANS("Readings of the whole file"), area,
               juce::Justification::centredRight, true);
}

void TransportBar::resized()
{
    auto area = getLocalBounds();
    const int h = area.getHeight();
    play_.setBounds(area.removeFromLeft(h));
    area.removeFromLeft(theme::ipx(6.0f));
    stop_.setBounds(area.removeFromLeft(h));
    monitor_.setBounds(area.removeFromRight(juce::jmin(area.getWidth() / 2, theme::ipx(200.0f))));
}

//==============================================================================
void TimelineView::setItem(media::ItemPtr item, const loudness::LoudnessStandard& standard)
{
    if (item.get() == item_.get() && standard.id == standard_.id)
        return;
    item_ = std::move(item);
    standard_ = standard;
    repaint();
}

void TimelineView::setPlayhead(double seconds, bool visible)
{
    if (std::abs(seconds - playhead_) < 1.0e-3 && visible == playheadVisible_)
        return;
    playhead_ = seconds;
    playheadVisible_ = visible;
    repaint();
}

double TimelineView::durationOf() const
{
    if (item_ == nullptr)
        return 0.0;
    const auto& r = item_->result;
    return juce::jmax(r.durationSeconds, static_cast<double>(r.steps.size()) / 10.0,
                      static_cast<double>(r.waveform.size()) / media::kWavePointsPerSecond);
}

double TimelineView::timeAt(float x) const
{
    if (waveArea_.getWidth() <= 0.0f)
        return 0.0;
    return juce::jlimit(0.0, 1.0, static_cast<double>((x - waveArea_.getX()) / waveArea_.getWidth())) * durationOf();
}

void TimelineView::mouseMove(const juce::MouseEvent& e)
{
    hoverX_ = static_cast<float>(e.x);
    repaint();
}

void TimelineView::mouseExit(const juce::MouseEvent&)
{
    hoverX_ = -1.0f;
    repaint();
}

void TimelineView::mouseDown(const juce::MouseEvent& e)
{
    if (item_ != nullptr && waveArea_.expanded(0.0f, 60.0f).contains(e.position) && durationOf() > 0.0 && onSeek)
        onSeek(timeAt(e.position.x));
}

void TimelineView::mouseDrag(const juce::MouseEvent& e)
{
    hoverX_ = e.position.x;
    if (item_ != nullptr && durationOf() > 0.0 && onSeek)
        onSeek(timeAt(e.position.x));
}

void TimelineView::resized() { repaint(); }

void TimelineView::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat().reduced(theme::px(8.0f));
    const double duration = durationOf();
    if (item_ == nullptr || duration <= 0.0) {
        waveArea_ = {};
        g.setColour(textFaint);
        g.setFont(theme::font(theme::type::body));
        g.drawText(item_ != nullptr ? statusText(item_->status, item_->progress) : TRANS("Timeline"), area,
                   juce::Justification::centred, false);
        return;
    }

    const auto& r = item_->result;
    const auto& steps = r.steps;
    auto ruler = area.removeFromBottom(theme::px(14.0f));
    auto strip = area.removeFromTop(juce::jmin(theme::px(46.0f), area.getHeight() * 0.32f));
    area.removeFromTop(theme::px(4.0f));
    waveArea_ = area;

    // Top strip: thumbnails for video, note + format for audio.
    if (!item_->thumbnails.empty()) {
        const float w = strip.getWidth() / static_cast<float>(item_->thumbnails.size());
        for (size_t i = 0; i < item_->thumbnails.size(); ++i) {
            const auto cell = juce::Rectangle<float>(strip.getX() + w * static_cast<float>(i), strip.getY(), w - 2.0f,
                                                     strip.getHeight());
            g.drawImage(item_->thumbnails[i], cell, juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);
        }
    } else {
        theme::drawWell(g, strip, theme::px(6.0f));
        auto noteArea = strip.removeFromLeft(strip.getHeight() * 1.2f);
        g.setColour(value);
        g.setFont(theme::fontPx(strip.getHeight() * 0.75f));
        g.drawText(r.hasVideo ? juce::String(juce::CharPointer_UTF8("\xe2\x96\xb6")) : kNote, noteArea,
                   juce::Justification::centred, false);
        g.setColour(text);
        g.setFont(theme::font(theme::type::body));
        juce::String fmt = item_->file.getFileExtension().trimCharactersAtStart(".").toUpperCase();
        fmt << "  |  " << formatLine(r);
        g.drawFittedText(fmt, strip.reduced(6.0f, 0.0f).toNearestInt(), juce::Justification::centredLeft, 2, 0.8f);
    }

    theme::drawWell(g, area, theme::px(6.0f));
    const float midY = area.getCentreY();
    const int columns = juce::jmax(1, static_cast<int>(area.getWidth()));
    const double analysedSeconds = juce::jmax(static_cast<double>(steps.size()) / 10.0,
                                              static_cast<double>(r.waveform.size()) / media::kWavePointsPerSecond);
    const float analysedX = area.getX() + area.getWidth() * static_cast<float>(juce::jlimit(0.0, 1.0, analysedSeconds / duration));

    // Waveform (min / max per pixel column, linear amplitude).
    {
        juce::Path wave;
        const auto& pts = r.waveform;
        std::vector<float> lo, hi;
        lo.reserve(static_cast<size_t>(columns));
        hi.reserve(static_cast<size_t>(columns));
        for (int c = 0; c < columns; ++c) {
            const double t0 = duration * c / columns, t1 = duration * (c + 1) / columns;
            float mn = 0.0f, mx = 0.0f;
            bool any = false;
            if (!pts.empty()) {
                const auto i0 = static_cast<size_t>(t0 * media::kWavePointsPerSecond);
                const auto i1 = std::max(i0 + 1, static_cast<size_t>(t1 * media::kWavePointsPerSecond));
                for (size_t i = i0; i < std::min(i1, pts.size()); ++i) {
                    mn = std::min(mn, pts[i].min);
                    mx = std::max(mx, pts[i].max);
                    any = true;
                }
            } else if (!steps.empty()) {
                const auto i0 = static_cast<size_t>(t0 * 10.0);
                const auto i1 = std::max(i0 + 1, static_cast<size_t>(t1 * 10.0));
                for (size_t i = i0; i < std::min(i1, steps.size()); ++i) {
                    mx = std::max(mx, steps[i].peak);
                    any = true;
                }
                mn = -mx;
            }
            if (!any)
                break;
            lo.push_back(juce::jlimit(-1.0f, 0.0f, mn));
            hi.push_back(juce::jlimit(0.0f, 1.0f, mx));
        }
        if (!hi.empty()) {
            const float half = area.getHeight() * 0.46f;
            wave.startNewSubPath(area.getX(), midY - hi[0] * half);
            for (size_t c = 1; c < hi.size(); ++c)
                wave.lineTo(area.getX() + static_cast<float>(c), midY - hi[c] * half);
            for (size_t c = lo.size(); c-- > 0;)
                wave.lineTo(area.getX() + static_cast<float>(c), midY - lo[c] * half);
            wave.closeSubPath();
            g.setGradientFill(juce::ColourGradient(theme::colours::waveTop.withAlpha(0.85f), 0.0f, area.getY(),
                                                   theme::colours::waveBottom.withAlpha(0.85f), 0.0f, midY, true));
            g.fillPath(wave);
        }
    }

    // Loudness: map target-36 .. target+12 to the area height.
    auto yFor = [&](double lufs) {
        const double rel = juce::jlimit(-36.0, 12.0, std::isfinite(lufs) ? lufs - standard_.targetLufs : -36.0);
        return area.getBottom() - static_cast<float>((rel + 36.0) / 48.0) * area.getHeight();
    };
    g.setColour(pass.withAlpha(0.10f));
    g.fillRect(area.withTop(yFor(standard_.targetLufs + standard_.toleranceAboveLu))
                   .withBottom(yFor(standard_.targetLufs - standard_.toleranceBelowLu) + 1.0f));
    g.setColour(text.withAlpha(0.45f));
    theme::drawTick(g, yFor(standard_.targetLufs), area.getX(), area.getRight());
    // Value of the target line, at its right end.
    g.setFont(theme::font(theme::type::micro));
    g.setColour(textDim);
    theme::drawTickLabel(g, meterOptions().unit == LoudnessUnit::Relative
                                ? juce::String("0 LU")
                                : theme::formatLevel(standard_.targetLufs, 0) + " " + loudnessUnitName(),
                         yFor(standard_.targetLufs) - g.getCurrentFont().getHeight() * 0.6f, area.getX(),
                         area.getRight() - 4.0f, juce::Justification::centredRight);

    const auto n = steps.size();

    // Overs / unders: columns where the short-term loudness is above the upper
    // or below the lower limit (full 3 s windows only), with the limit lines.
    if (meterOptions().showShortTermLimits && (standard_.maxShortTermLufs || standard_.minShortTermLufs)) {
        for (int c = 0; c < columns; ++c) {
            const auto i0 = static_cast<size_t>(duration * 10.0 * c / columns);
            const auto i1 = std::max(i0 + 1, static_cast<size_t>(duration * 10.0 * (c + 1) / columns));
            bool over = false, under = false;
            for (size_t i = std::max(i0, media::kFirstFullShortTermStep); i < std::min(i1, n); ++i) {
                const double v = steps[i].shortTermLufs;
                if (!std::isfinite(v))
                    continue;
                over = over || (standard_.maxShortTermLufs && v > *standard_.maxShortTermLufs);
                under = under || (standard_.minShortTermLufs && v < *standard_.minShortTermLufs);
            }
            const float x = area.getX() + static_cast<float>(c);
            if (over) {
                g.setColour(bandOver.withAlpha(0.16f));
                g.fillRect(x, area.getY(), 1.0f, area.getHeight());
                g.setColour(bandOver);
                g.fillRect(x, area.getY(), 1.0f, theme::px(3.0f));
            }
            if (under) {
                g.setColour(bandLow.withAlpha(0.16f));
                g.fillRect(x, area.getY(), 1.0f, area.getHeight());
                g.setColour(bandLow);
                g.fillRect(x, area.getBottom() - theme::px(3.0f), 1.0f, theme::px(3.0f));
            }
        }
        for (const auto& [limit, colour] : {std::pair{standard_.maxShortTermLufs, bandOver}, std::pair{standard_.minShortTermLufs, bandLow}}) {
            if (!limit)
                continue;
            juce::Path line, dashed;
            line.startNewSubPath(area.getX(), yFor(*limit));
            line.lineTo(area.getRight(), yFor(*limit));
            const float dashes[] = {theme::px(5.0f), theme::px(4.0f)};
            juce::PathStrokeType(1.0f).createDashedStroke(dashed, line, dashes, 2);
            g.setColour(colour.withAlpha(0.8f));
            g.fillPath(dashed);
        }
    }

    auto curve = [&](bool useShortTerm) {
        juce::Path p;
        bool started = false;
        for (int c = 0; c < columns; ++c) {
            const auto i = static_cast<size_t>(duration * 10.0 * c / columns);
            if (i >= n)
                break;
            const double v = useShortTerm ? steps[i].shortTermLufs : steps[i].momentaryLufs;
            if (!std::isfinite(v) || v - standard_.targetLufs < -36.0) {
                started = false;
                continue;
            }
            const float x = area.getX() + static_cast<float>(c);
            if (!started) {
                p.startNewSubPath(x, yFor(v));
                started = true;
            } else {
                p.lineTo(x, yFor(v));
            }
        }
        return p;
    };
    g.setColour(momentary.withAlpha(0.35f));
    g.strokePath(curve(false), juce::PathStrokeType(1.0f));
    g.setColour(shortTerm);
    g.strokePath(curve(true), juce::PathStrokeType(1.6f));

    // Part not analysed yet.
    if (item_->status == media::Status::Analysing || analysedX < area.getRight() - 1.0f) {
        auto rest = area.withLeft(analysedX);
        if (rest.getWidth() > 1.0f) {
            g.setColour(juce::Colours::black.withAlpha(0.35f));
            g.fillRect(rest);
            g.setColour(accent);
            g.drawVerticalLine(juce::roundToInt(analysedX), area.getY(), area.getBottom());
            g.setColour(textDim);
            g.setFont(theme::font(theme::type::small));
            g.drawFittedText(statusText(item_->status, item_->progress), rest.reduced(8.0f, 0.0f).toNearestInt(),
                             juce::Justification::centred, 1, 0.7f);
        }
    }

    // Ruler.
    g.setColour(textDim);
    g.setFont(theme::font(theme::type::micro));
    for (int k = 0; k <= 6; ++k) {
        const float x = area.getX() + area.getWidth() * static_cast<float>(k) / 6.0f;
        const float w = theme::px(60.0f);
        const float left = k == 0 ? x : (k == 6 ? x - w : x - w * 0.5f);
        g.drawText(theme::formatDuration(duration * k / 6.0), juce::Rectangle<float>(left, ruler.getY(), w, ruler.getHeight()),
                   k == 0 ? juce::Justification::centredLeft
                          : (k == 6 ? juce::Justification::centredRight : juce::Justification::centred),
                   false);
    }

    // Playback cursor.
    if (playheadVisible_) {
        const float x = area.getX() + area.getWidth() * static_cast<float>(juce::jlimit(0.0, 1.0, playhead_ / duration));
        g.setColour(juce::Colours::white.withAlpha(0.25f));
        g.fillRect(x - 2.0f, area.getY(), 4.0f, area.getHeight());
        g.setColour(juce::Colours::white);
        g.drawVerticalLine(juce::roundToInt(x), area.getY() - 3.0f, area.getBottom() + 3.0f);
        juce::Path head;
        head.addTriangle(x - 5.0f, area.getY() - 6.0f, x + 5.0f, area.getY() - 6.0f, x, area.getY());
        g.fillPath(head);
    }

    // Hover cursor with values.
    if (hoverX_ >= area.getX() && hoverX_ <= area.getRight() && n > 0) {
        const double t = timeAt(hoverX_);
        const auto i = std::min(n - 1, static_cast<size_t>(t * 10.0));
        g.setColour(text.withAlpha(0.5f));
        g.fillRect(juce::Rectangle<float>(std::floor(hoverX_), area.getY(), 1.0f, area.getHeight()));
        const juce::String tip = theme::formatDuration(t) + "   S " + theme::formatLevel(steps[i].shortTermLufs) + "   M " +
                                 theme::formatLevel(steps[i].momentaryLufs) + "   TP " +
                                 theme::formatLevel(loudness::linearToDb(steps[i].peak));
        const float w = theme::px(250.0f);
        auto box = juce::Rectangle<float>(w, theme::px(18.0f)).withPosition(juce::jmin(hoverX_ + 6.0f, area.getRight() - w), area.getY() + 2.0f);
        g.setColour(popup.withAlpha(0.92f));
        g.fillRoundedRectangle(box, 4.0f);
        g.setColour(text);
        g.setFont(theme::font(theme::type::caption));
        g.drawText(tip, box.reduced(5.0f, 0.0f), juce::Justification::centredLeft, false);
    }
}

//==============================================================================
FileDetailView::FileDetailView()
{
    standard_ = *loudness::findStandard("ebu-r128");
    addAndMakeVisible(radar_);
    addChildComponent(history_);
    addChildComponent(bars_);
    addChildComponent(histogram_);
    addChildComponent(spectrum_);
    addChildComponent(vectorscope_);
    addAndMakeVisible(readouts_);
    addAndMakeVisible(peaks_);
    addAndMakeVisible(correlation_);
    addAndMakeVisible(balance_);
    addAndMakeVisible(timeline_);
    addAndMakeVisible(transport_);
    peaks_.setLimitDbtp(peakAlertLevel(standard_));
    streamBox_.onChange = [this] {
        const int stream = streamBox_.getSelectedId() - 1;
        if (item_ != nullptr && stream >= 0 && stream != item_->audioStream && onAudioStreamChanged)
            onAudioStreamChanged(item_->id, stream);
    };
    addChildComponent(streamBox_);
    exportButton_.onClick = [this] { exportFile(); };
    addChildComponent(exportButton_);
    retranslate();
}

void FileDetailView::exportFile()
{
    if (item_ == nullptr || item_->status != media::Status::Analysed)
        return;
    juce::PopupMenu menu;
    menu.addItem(1, TRANS("Report (HTML, printable to PDF)"));
    menu.addItem(2, TRANS("Measurement every 100 ms (CSV)"));
    menu.addItem(3, TRANS("Analysis data (JSON)"));
    menu.addItem(4, TRANS("Analysis data, summary only (JSON)"));
    juce::Component::SafePointer<FileDetailView> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&exportButton_), [safe](int choice) {
        if (safe == nullptr || choice == 0 || safe->item_ == nullptr)
            return;
        const bool html = choice == 1;
        const bool json = choice >= 3;
        const bool steps = choice == 3;
        const auto item = safe->item_;
        const auto standard = safe->standard_;
        const auto folder = report::defaultFolder();
        folder.createDirectory();
        const juce::String suffix = html ? "-loudness-report.html" : (json ? "-loudness.json" : "-loudness.csv");
        // A legal, not too long name: file names can be long or contain any character.
        const auto base = juce::File::createLegalFileName(item->file.getFileNameWithoutExtension()).substring(0, 120);
        const auto suggested = folder.getChildFile(base + suffix);
        safe->exportChooser_ = std::make_unique<juce::FileChooser>(TRANS("Export"), suggested,
                                                                   html ? "*.html" : (json ? "*.json" : "*.csv"));
        safe->exportChooser_->launchAsync(
            juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
            [item, standard, html, json, steps](const juce::FileChooser& fc) {
                const auto file = fc.getResult();
                if (file == juce::File{})
                    return;
                const bool ok = html   ? report::writeHtmlReport(file, *item, standard)
                                : json ? report::writeJson(file, *item, standard, steps)
                                       : report::writeStepsCsv(file, *item, standard);
                if (!ok)
                    juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, TRANS("Export"),
                                                           TRANS("The file could not be written:") + "\n" + file.getFullPathName());
                else if (html)
                    file.startAsProcess(); // opens in the browser (print to PDF from there)
            });
    });
}

void FileDetailView::retranslate()
{
    streamBox_.setTooltip(TRANS("Audio stream measured (files with several audio tracks)"));
    exportButton_.setButtonText(TRANS("Export..."));
    exportButton_.setTooltip(TRANS("Save a report (HTML, printable to PDF), the measurement every 100 ms (CSV) or the analysis data (JSON)"));
    transport_.retranslate();
    spectrum_.setIdleText(TRANS("Press play to see the spectrum of the file"));
    vectorscope_.setIdleText(TRANS("Press play to see the stereo image of the file"));
    shownItem_ = nullptr;
    refresh();
}

juce::Component* FileDetailView::mainComponent()
{
    switch (mainView_) {
    case MainView::Radar: return &radar_;
    case MainView::History: return &history_;
    case MainView::Bars: return &bars_;
    case MainView::Histogram: return &histogram_;
    case MainView::Spectrum: return &spectrum_;
    case MainView::Vectorscope: return &vectorscope_;
    }
    return &radar_;
}

void FileDetailView::setMainView(MainView view)
{
    mainView_ = view;
    updateVisibility();
    shownItem_ = nullptr;
    refresh();
    resized();
}

void FileDetailView::updateVisibility()
{
    // Without a file only the hint is shown (nothing under or around it).
    const bool has = item_ != nullptr;
    for (juce::Component* c : std::initializer_list<juce::Component*>{&radar_, &history_, &bars_, &histogram_, &spectrum_, &vectorscope_})
        c->setVisible(has && c == mainComponent());
    for (juce::Component* c : std::initializer_list<juce::Component*>{&readouts_, &peaks_, &correlation_, &balance_, &timeline_, &transport_})
        c->setVisible(has);
    const bool exportable = has && item_->status == media::Status::Analysed;
    if (exportable != exportButton_.isVisible()) {
        exportButton_.setVisible(exportable);
        resized();
    }
}

void FileDetailView::setPeakChannels(const juce::StringArray& labels)
{
    if (labels == peakLabels_)
        return;
    peakLabels_ = labels;
    peaks_.setChannels(labels);
    resized();
}

void FileDetailView::showFileMeters()
{
    // Not playing: maximum true peak of each channel over the whole file; the
    // correlation and the stereo image need the audio (shown while playing).
    correlation_.setValue(std::numeric_limits<float>::quiet_NaN());
    balance_.setValues(0.0f, 0.5f, false);
    if (item_ == nullptr || item_->status != media::Status::Analysed) {
        setPeakChannels({});
        return;
    }
    auto r = item_->result.readings;
    const auto n = static_cast<std::size_t>(juce::jmin<std::uint32_t>(r.numChannels, loudness::kMaxChannels));
    juce::StringArray labels;
    const auto layout = loudness::ChannelLayout::forChannelCount(n);
    for (const auto& c : layout.channels())
        labels.add(juce::String(c.label));
    setPeakChannels(labels);

    // With the cursor placed, each channel shows its maximum up to the cursor,
    // like the readouts ("Readings at the cursor").
    const auto& res = item_->result;
    const auto pc = static_cast<std::size_t>(res.stepPeakChannels);
    if (cursorStep_ >= 0 && pc == n && pc > 0 && res.stepChannelPeaks.size() >= pc) {
        const auto steps = std::min(res.stepChannelPeaks.size() / pc, static_cast<std::size_t>(cursorStep_) + 1);
        r.channelTruePeakMax.fill(0.0f);
        for (std::size_t s = 0; s < steps; ++s)
            for (std::size_t c = 0; c < pc; ++c)
                r.channelTruePeakMax[c] = std::max(r.channelTruePeakMax[c], res.stepChannelPeaks[s * pc + c]);
    }
    r.channelTruePeak = r.channelTruePeakMax;
    if (cursorStep_ != shownMeterCursor_) { // holds restart with the new range
        shownMeterCursor_ = cursorStep_;
        peaks_.resetHolds();
    }
    peaks_.update(r);
}

void FileDetailView::updateStreamBox()
{
    const auto* r = item_ != nullptr ? &item_->result : nullptr;
    const bool show = r != nullptr && r->audioStreams.size() > 1;
    streamBox_.setVisible(show);
    if (!show)
        return;
    streamBox_.clear(juce::dontSendNotification);
    for (int i = 0; i < r->audioStreams.size(); ++i)
        streamBox_.addItem(TRANS("Audio stream") + " " + r->audioStreams[i], i + 1);
    streamBox_.setSelectedId(item_->audioStream + 1, juce::dontSendNotification);
}

void FileDetailView::setItem(media::ItemPtr item, const loudness::LoudnessStandard& standard)
{
    const bool changed = item.get() != shownItem_ || standard.id != standard_.id;
    const bool otherFile = (item == nullptr) != (item_ == nullptr) || (item != nullptr && item_ != nullptr && item->id != item_->id);
    item_ = std::move(item);
    standard_ = standard;
    if (otherFile) {
        playMeterRate_ = 0.0; // fresh peak holds for the next playback
        sinceAudio_ = 1.0e9;
        shownMeterCursor_ = -2;
        peaks_.resetHolds();
    }
    if (changed) {
        updateVisibility();
        peaks_.setLimitDbtp(peakAlertLevel(standard_));
        refresh();
    }
}

void FileDetailView::setStandard(const loudness::LoudnessStandard& standard)
{
    standard_ = standard;
    peaks_.setLimitDbtp(peakAlertLevel(standard_));
    shownItem_ = nullptr;
    refresh();
}

void FileDetailView::applyMeterOptions()
{
    const auto& o = meterOptions();
    radar_.setScale(o.radarResolutionLu, o.momentaryRangeLu);
    peaks_.setHoldSeconds(o.peakHoldSeconds);
    peaks_.setFilmOrder(o.filmChannelOrder);
    peaks_.setLimitDbtp(peakAlertLevel(standard_));
    spectrum_.applyOptions();
    shownItem_ = nullptr;
    refresh();
    repaint();
}

void FileDetailView::setCursor(double seconds, bool active)
{
    const int step = active ? juce::jmax(0, static_cast<int>(seconds * 10.0)) : -1;
    timeline_.setPlayhead(seconds, active);
    if (step != cursorStep_) {
        cursorStep_ = step;
        refresh();
        if (sinceAudio_ >= 0.3) // not playing: peak meters follow the cursor at once
            showFileMeters();
    }
}

void FileDetailView::pushAnalyzer(const float* left, const float* right, int frames, double sampleRate)
{
    // Peak, correlation and stereo image of what is being played (stereo).
    if (sampleRate > 0.0 && std::abs(sampleRate - playMeterRate_) > 0.5) {
        playMeter_.prepare(sampleRate, loudness::ChannelLayout::stereo());
        playMeterRate_ = sampleRate;
    }
    if (playMeterRate_ > 0.0 && frames > 0) {
        const float* channels[] = {left, right};
        playMeter_.process(channels, 2, frames);
        sinceAudio_ = 0.0;
    }
    if (mainView_ == MainView::Spectrum)
        spectrum_.push(left, right, frames, sampleRate);
    else if (mainView_ == MainView::Vectorscope)
        vectorscope_.push(left, right, frames);
}

void FileDetailView::tick(double elapsedSeconds)
{
    sinceAudio_ += elapsedSeconds;
    if (sinceAudio_ < 0.3) {
        setPeakChannels({"L", "R"});
        const auto r = playMeter_.readings();
        peaks_.update(r);
        correlation_.setValue(r.correlation);
        balance_.setValues(r.balance, r.midRatio, !std::isnan(r.correlation));
    } else {
        showFileMeters();
    }
    peaks_.tick(elapsedSeconds);
    if (mainView_ == MainView::Spectrum)
        spectrum_.tick(elapsedSeconds);
    else if (mainView_ == MainView::Vectorscope)
        vectorscope_.tick(elapsedSeconds);
}

void FileDetailView::refresh()
{
    const bool sameData = item_.get() == shownItem_ && cursorStep_ == shownCursor_;
    if (sameData)
        return;
    shownItem_ = item_.get();
    shownCursor_ = cursorStep_;
    setTooltip(item_ != nullptr ? item_->file.getFullPathName() : juce::String());

    radar_.setStandard(standard_);
    radar_.setShortTermLimits(standard_.maxShortTermLufs, standard_.minShortTermLufs);
    history_.setStandard(standard_);
    bars_.setStandard(standard_);
    histogram_.setStandard(standard_);
    timeline_.setItem(item_, standard_);
    timeline_.repaint();
    updateStreamBox();

    const bool hasData = item_ != nullptr && !item_->result.steps.empty() &&
                         (item_->status == media::Status::Analysed || item_->status == media::Status::Analysing);
    const bool analysed = item_ != nullptr && item_->status == media::Status::Analysed;
    const int cursor = analysed ? cursorStep_ : -1;
    if (hasData) {
        const auto& r = item_->result;
        radar_.setCaption({}); // the file name is in the header; a caption here overlaps the dial
        radar_.showFile(r.steps, r.durationSeconds, r.readings.maxMomentaryLufs, cursor);
        history_.setFile(item_, cursor);
        histogram_.setFile(item_, cursor);
    } else {
        radar_.clear();
        radar_.setCaption({});
        history_.clear();
        histogram_.clear();
    }

    // Readouts: whole file, file so far (analysis running) or up to the cursor.
    loudness::Readings r;
    double momentaryNow = loudness::Readings::kNaN, shortNow = loudness::Readings::kNaN;
    double tp = loudness::Readings::kNaN;
    ReadoutValues v;
    if (hasData && (cursor >= 0 || !analysed)) {
        const auto st = media::statsUpTo(item_->result.steps, cursor >= 0 ? cursor : static_cast<int>(item_->result.steps.size()) - 1);
        r.integratedLufs = st.integrated;
        r.loudnessRangeLu = st.loudnessRange;
        r.maxMomentaryLufs = st.maxMomentary;
        r.maxShortTermLufs = st.maxShortTerm;
        r.truePeakMax = st.truePeakMax;
        momentaryNow = st.momentary;
        shortNow = st.shortTerm;
        tp = loudness::linearToDb(st.truePeakMax);
        v.shortTerm = shortNow;
        v.momentary = momentaryNow;
        v.sliding = st.sliding;
        v.downmixLu = st.downmix;
        v.atCursor = cursor >= 0;
    } else if (analysed) {
        r = item_->result.readings;
        tp = loudness::linearToDb(r.truePeakMax);
        // Whole file: the "now" values become their maxima / programme values.
        v.wholeFile = true;
        v.shortTerm = r.maxShortTermLufs;
        v.momentary = r.maxMomentaryLufs;
        v.sliding = r.maxSlidingLufs;
        v.downmixLu = r.downmixProgramLu;
    }
    v.integrated = r.integratedLufs;
    v.truePeakDb = tp;
    v.maxShortTerm = r.maxShortTermLufs;
    v.maxMomentary = r.maxMomentaryLufs;
    v.loudnessRange = r.loudnessRangeLu;
    if (hasData) {
        LimitCounter counter;
        const auto& steps = item_->result.steps;
        const auto end = cursor >= 0 ? std::min(steps.size(), static_cast<size_t>(cursor) + 1) : steps.size();
        for (size_t i = media::kFirstFullShortTermStep; i < end; ++i)
            counter.add(steps[i].shortTermLufs, standard_);
        v.overs = counter.overs();
        v.unders = counter.unders();
    }
    readouts_.setRows(buildReadouts(v, standard_));
    bars_.setValues(cursor >= 0 ? momentaryNow : r.maxMomentaryLufs, cursor >= 0 ? shortNow : r.maxShortTermLufs,
                    r.integratedLufs, r.loudnessRangeLu, tp);
    repaint();
}

void FileDetailView::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    theme::drawPanel(g, area);
    auto header = area.reduced(theme::px(14.0f), theme::px(10.0f)).removeFromTop(theme::px(58.0f));

    if (item_ == nullptr) {
        g.setColour(textFaint);
        g.setFont(theme::font(theme::type::emphasis));
        g.drawText(TRANS("Select a file in the list"), getLocalBounds(), juce::Justification::centred, false);
        return;
    }

    const auto& r = item_->result;
    g.setColour(text);
    g.setFont(theme::font(theme::type::title, true));
    // Title and format line stop before the controls on the right.
    float textRight = header.getRight();
    for (const juce::Component* c : std::initializer_list<const juce::Component*>{&exportButton_, &streamBox_})
        if (c->isVisible())
            textRight = juce::jmin(textRight, static_cast<float>(c->getX()) - theme::px(14.0f));
    auto titleRow = header.removeFromTop(theme::px(24.0f)).withRight(textRight);
    // Long names are cut with "..." at full size (the tooltip has the whole path).
    g.drawText(item_->file.getFileName(), titleRow, juce::Justification::centredLeft, true);

    g.setFont(theme::font(theme::type::small));
    g.setColour(textDim);
    juce::String line = formatLine(r);
    if (r.hasVideo)
        line << "  |  " << TRANS("Video") << ": " << r.videoDescription;
    if (r.durationSeconds > 0)
        line << "  |  " << theme::formatDuration(r.durationSeconds);
    if (r.renderedFromAdm)
        line << "  |  " << TRANS("ADM renderer (ITU-R BS.2127)");
    g.drawFittedText(line, header.removeFromTop(theme::px(16.0f)).withRight(textRight).toNearestInt(),
                     juce::Justification::centredLeft, 1, 0.8f);

    juce::String notes = item_->status == media::Status::Failed ? r.error : r.warnings.joinIntoString("  ");
    if (item_->status == media::Status::Pending || item_->status == media::Status::Analysing)
        notes = statusText(item_->status, item_->progress);
    g.setColour(item_->status == media::Status::Failed ? fail : warning);
    g.drawFittedText(notes, header.toNearestInt(), juce::Justification::centredLeft, 2, 0.7f);
}

void FileDetailView::resized()
{
    auto area = getLocalBounds().reduced(theme::ipx(14.0f), theme::ipx(10.0f));
    {
        // Controls on the right of the header, centred on the title + format
        // lines (40 px), with the panel's own margin: Export at the edge, the
        // audio stream list before it.
        const int lines = theme::ipx(40.0f);
        const int h = theme::ipx(30.0f);
        const int y = area.getY() + (lines - h) / 2;
        const int exportW = theme::ipx(124.0f);
        int right = area.getRight();
        exportButton_.setBounds(right - exportW, y, exportW, h);
        if (exportButton_.isVisible())
            right = exportButton_.getX() - theme::ipx(8.0f);
        const int boxW = juce::jmin(theme::ipx(300.0f), area.getWidth() * 2 / 5);
        streamBox_.setBounds(right - boxW, y, boxW, h);
    }
    area.removeFromTop(theme::ipx(64.0f));
    timeline_.setBounds(area.removeFromBottom(juce::jlimit(theme::ipx(110.0f), theme::ipx(220.0f), area.getHeight() / 3)));
    area.removeFromBottom(theme::ipx(6.0f));

    // Right column, next to the displays and the transport: true-peak meters,
    // correlation and stereo image.
    const int channels = juce::jmax(2, peakLabels_.size());
    auto meters = area.removeFromRight(juce::jlimit(theme::ipx(150.0f), theme::ipx(340.0f), theme::ipx(60.0f) + channels * theme::ipx(24.0f)));
    area.removeFromRight(theme::ipx(12.0f));
    transport_.setBounds(area.removeFromBottom(theme::ipx(34.0f)));
    area.removeFromBottom(theme::ipx(8.0f));
    auto bottom = meters.removeFromBottom(juce::jlimit(juce::jmin(theme::ipx(130.0f), meters.getHeight() / 2), theme::ipx(200.0f), meters.getHeight() * 45 / 100));
    peaks_.setBounds(meters);
    bottom.removeFromTop(theme::ipx(6.0f));
    correlation_.setBounds(bottom.removeFromTop(juce::jmin(theme::ipx(56.0f), bottom.getHeight() / 2)));
    bottom.removeFromTop(theme::ipx(4.0f));
    balance_.setBounds(bottom);

    const bool wide = mainView_ != MainView::Radar && mainView_ != MainView::Vectorscope;
    const int mainW = wide ? area.getWidth() * 3 / 5 : juce::jmin(area.getHeight(), area.getWidth() * 3 / 5);
    const auto mainArea = area.removeFromLeft(mainW);
    for (juce::Component* c : std::initializer_list<juce::Component*>{&radar_, &history_, &bars_, &histogram_, &spectrum_, &vectorscope_})
        c->setBounds(mainArea);
    area.removeFromLeft(theme::ipx(12.0f));
    readouts_.setBounds(area);
}

} // namespace lm::ui
