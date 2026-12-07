// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginProcessor.h"

#include "AppSettings.h"
#include "ChannelMapping.h"
#include "Localisation.h"
#include "Log.h"
#include "PluginEditor.h"
#include "ui/MeterOptions.h"

#include <optional>
#include <thread>

namespace lm {

namespace {
constexpr int kMaxChannels = static_cast<int>(loudness::kMaxChannels);

juce::String wrapperName(juce::AudioProcessor::WrapperType type)
{
    return juce::AudioProcessor::getWrapperTypeDescription(type);
}
} // namespace

MeterProcessor::MeterProcessor()
    : juce::AudioProcessor(BusesProperties()
                               .withInput("Input", juce::AudioChannelSet::stereo(), true)
                               .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    analyzerL_.assign(static_cast<size_t>(kAnalyzerCapacity), 0.0f);
    analyzerR_.assign(static_cast<size_t>(kAnalyzerCapacity), 0.0f);
    const juce::SharedResourcePointer<AppSettings> settings;
    standardId_ = settings->defaultStandardId();
    meter_.setDownmix(ui::meterOptions().downmix);
    i18n::apply(i18n::resolveInitialLanguage());
    log::open(wrapperType == wrapperType_Standalone ? juce::String("standalone") : juce::String("plugin"));
}

MeterProcessor::~MeterProcessor() { log::close(); }

bool MeterProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& in = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    if (in.isDisabled() || in != out)
        return false;
    return in.size() >= 1 && in.size() <= kMaxChannels;
}

void MeterProcessor::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock)
{
    playerScratch_.setSize(2, juce::jmax(512, maximumExpectedSamplesPerBlock) * 2, false, true, true);
    player_.setOutputSampleRate(sampleRate);
    auto set = getChannelLayoutOfBus(true, 0);
    if (set.isDisabled() || set.size() == 0)
        set = juce::AudioChannelSet::discreteChannels(juce::jmax(1, getTotalNumInputChannels()));

    deviceSampleRate_ = sampleRate;
    deviceLayout_ = toMeasurementLayout(set);
    log::info("prepare: " + wrapperName(wrapperType) + ", " + juce::String(sampleRate, 0) + " Hz, " +
              set.getDescription() + " (" + juce::String(set.size()) + " ch)");
    if (!external_.load())
        prepareMeter(deviceSampleRate_, deviceLayout_, "device");
}

void MeterProcessor::prepareMeter(double sampleRate, loudness::ChannelLayout layout, const juce::String& origin)
{
    meter_.prepare(sampleRate, layout);
    meter_.setStepListener(this);
    resetRequested_.store(false);
    sampleRate_.store(sampleRate);
    log::info("meter prepared (" + origin + "): " + juce::String(sampleRate, 0) + " Hz, " +
              juce::String(layout.name()) + " (" + juce::String(static_cast<int>(layout.size())) + " ch)");
    {
        const std::scoped_lock lock(layoutMutex_);
        layoutForUi_ = std::move(layout);
    }
    ++layoutGeneration_;
}

void MeterProcessor::beginExternalInput()
{
    external_.store(true);
    // Wait for a device callback that started before the switch (sequentially
    // consistent flags: either it sees external_ or we see deviceBusy_).
    while (deviceBusy_.load())
        std::this_thread::yield();
    log::info("live input: external (local bridge)");
}

void MeterProcessor::endExternalInput()
{
    if (!external_.load())
        return;
    if (deviceSampleRate_ > 0.0)
        prepareMeter(deviceSampleRate_, deviceLayout_, "device");
    external_.store(false);
    log::info("live input: audio device");
}

void MeterProcessor::processExternal(const float* const* channels, int numChannels, int numSamples, double sampleRate,
                                     const loudness::ChannelLayout* newLayout, const char* origin) noexcept
{
    if (!external_.load())
        return;
    if (newLayout != nullptr)
        prepareMeter(sampleRate, *newLayout, origin);
    if (resetRequested_.exchange(false, std::memory_order_acq_rel))
        meter_.reset();
    if (monitorSource_.load() == static_cast<int>(MonitorSource::Live) && numChannels > 0)
        feedAnalyzer(channels[0], channels[numChannels > 1 ? 1 : 0], numSamples, sampleRate);
    if (paused_.load(std::memory_order_relaxed) || sampleRate_.load() <= 0.0)
        return;
    meter_.process(channels, juce::jmin(numChannels, static_cast<int>(meter_.layout().size())), numSamples);
}

void MeterProcessor::feedAnalyzer(const float* left, const float* right, int frames, double sampleRate) noexcept
{
    if (analyzerBusy_.exchange(true))
        return; // another producer is writing (input switch in progress)
    analyzerRate_.store(sampleRate);
    int start1, size1, start2, size2;
    analyzerFifo_.prepareToWrite(frames, start1, size1, start2, size2);
    if (size1 > 0) {
        std::copy_n(left, size1, analyzerL_.data() + start1);
        std::copy_n(right, size1, analyzerR_.data() + start1);
    }
    if (size2 > 0) {
        std::copy_n(left + size1, size2, analyzerL_.data() + start2);
        std::copy_n(right + size1, size2, analyzerR_.data() + start2);
    }
    analyzerFifo_.finishedWrite(size1 + size2); // a full ring drops the newest samples
    analyzerBusy_.store(false);
}

int MeterProcessor::readAnalyzer(float* left, float* right, int maxFrames) noexcept
{
    int start1, size1, start2, size2;
    analyzerFifo_.prepareToRead(maxFrames, start1, size1, start2, size2);
    if (size1 > 0) {
        std::copy_n(analyzerL_.data() + start1, size1, left);
        std::copy_n(analyzerR_.data() + start1, size1, right);
    }
    if (size2 > 0) {
        std::copy_n(analyzerL_.data() + start2, size2, left + size1);
        std::copy_n(analyzerR_.data() + start2, size2, right + size1);
    }
    analyzerFifo_.finishedRead(size1 + size2);
    return size1 + size2;
}

void MeterProcessor::renderOutputs(juce::AudioBuffer<float>& buffer) noexcept
{
    const int n = buffer.getNumSamples();
    const int outs = juce::jmin(buffer.getNumChannels(), getTotalNumOutputChannels());
    const float target = monitor_.load() ? monitorGain_.load() : 0.0f;
    const float from = appliedGain_.load();
    appliedGain_.store(target);

    if (monitorSource_.load() == static_cast<int>(MonitorSource::File)) {
        if (playerScratch_.getNumSamples() < n || outs < 1) {
            buffer.clear();
            return;
        }
        float* l = playerScratch_.getWritePointer(0);
        float* r = playerScratch_.getWritePointer(1);
        const bool audio = player_.render(l, r, n);
        if (audio)
            feedAnalyzer(l, r, n, getSampleRate());
        buffer.clear();
        if (outs == 1) {
            buffer.addFromWithRamp(0, 0, l, n, from * 0.5f, target * 0.5f);
            buffer.addFromWithRamp(0, 0, r, n, from * 0.5f, target * 0.5f);
        } else {
            buffer.copyFromWithRamp(0, 0, l, n, from, target);
            buffer.copyFromWithRamp(1, 0, r, n, from, target);
        }
        return;
    }
    // Live: the outputs carry the input only when monitoring is on (no
    // feedback loop through the speakers by default).
    for (int ch = 0; ch < outs; ++ch)
        buffer.applyGainRamp(ch, 0, n, from, target);
}

void MeterProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    midi.clear();

    // Clear outputs that have no matching input (never happens with the
    // supported symmetric layouts, but keeps hosts safe).
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear(ch, 0, buffer.getNumSamples());

    const bool standalone = wrapperType == wrapperType_Standalone;

    // Host transport (plug-ins): follow it and / or reset when it starts.
    bool measure = true;
    if (!standalone) {
        std::optional<bool> playing;
        if (auto* head = getPlayHead())
            if (const auto position = head->getPosition())
                playing = position->getIsPlaying();
        hostTransport_.store(playing ? (*playing ? 1 : 0) : -1, std::memory_order_relaxed);
        if (playing) {
            if (*playing && !wasPlaying_ && resetOnPlay_.load(std::memory_order_relaxed)) {
                resetRequested_.store(true, std::memory_order_release);
                autoResets_.fetch_add(1, std::memory_order_relaxed);
            }
            wasPlaying_ = *playing;
            if (!*playing && followTransport_.load(std::memory_order_relaxed))
                measure = false;
        }
    }

    // External input (OBS) active: the device audio is not measured.
    if (!external_.load()) {
        deviceBusy_.store(true);
        if (!external_.load()) {
            if (resetRequested_.exchange(false, std::memory_order_acq_rel))
                meter_.reset();
            const int inputs = juce::jmin(buffer.getNumChannels(), getTotalNumInputChannels());
            if (inputs > 0 && monitorSource_.load() == static_cast<int>(MonitorSource::Live))
                feedAnalyzer(buffer.getReadPointer(0), buffer.getReadPointer(inputs > 1 ? 1 : 0),
                             buffer.getNumSamples(), getSampleRate());
            if (measure && !paused_.load(std::memory_order_relaxed))
                meter_.process(buffer.getArrayOfReadPointers(), inputs, buffer.getNumSamples());
        }
        deviceBusy_.store(false, std::memory_order_release);
    }

    // Plug-ins pass the audio through unchanged; the application chooses
    // what the outputs carry (monitoring of the input or file playback).
    if (standalone)
        renderOutputs(buffer);
}

void MeterProcessor::onMeterStep(const loudness::Readings& r) noexcept
{
    readingsExchange_.publish(r);
    if (!history_.push({static_cast<float>(r.momentaryLufs), static_cast<float>(r.shortTermLufs), r.step >= 30}))
        droppedHistory_.fetch_add(1, std::memory_order_relaxed);
}

loudness::ChannelLayout MeterProcessor::measuredLayout() const
{
    const std::scoped_lock lock(layoutMutex_);
    return layoutForUi_;
}

juce::String MeterProcessor::standardId() const { return standardId_; }

void MeterProcessor::setStandardId(const juce::String& id)
{
    standardId_ = id;
    const juce::SharedResourcePointer<AppSettings> settings;
    settings->setDefaultStandardId(id);
}

void MeterProcessor::setXrunSource(std::function<int()> source)
{
    const std::scoped_lock lock(xrunMutex_);
    xrunSource_ = std::move(source);
}

int MeterProcessor::xrunCount() const
{
    const std::scoped_lock lock(xrunMutex_);
    return xrunSource_ ? xrunSource_() : -1;
}

void MeterProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::ValueTree state("LoudnaState");
    state.setProperty("version", 1, nullptr);
    state.setProperty("standard", standardId_, nullptr);
    state.setProperty("followTransport", followTransport_.load(), nullptr);
    state.setProperty("resetOnPlay", resetOnPlay_.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void MeterProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes)) {
        const auto state = juce::ValueTree::fromXml(*xml);
        if (state.hasType("LoudnaState")) {
            standardId_ = state.getProperty("standard", standardId_).toString();
            followTransport_.store(static_cast<bool>(state.getProperty("followTransport", false)));
            resetOnPlay_.store(static_cast<bool>(state.getProperty("resetOnPlay", false)));
        }
    }
}

juce::AudioProcessorEditor* MeterProcessor::createEditor() { return new MeterEditor(*this); }

} // namespace lm

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new lm::MeterProcessor(); }
