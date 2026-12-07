// SPDX-License-Identifier: AGPL-3.0-or-later
#include "LoopbackInput.h"

#include "Log.h"

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
 #include <audioclient.h>
 #include <mmdeviceapi.h>
 #include <mmreg.h>
 #include <propsys.h>
#endif

#include <algorithm>
#include <cmath>
#include <cstring>

namespace lm {

#if JUCE_WINDOWS
namespace {

/// Minimal COM pointer.
template <typename T>
class Com {
public:
    Com() = default;
    ~Com() { reset(); }
    Com(const Com&) = delete;
    Com& operator=(const Com&) = delete;
    T** put()
    {
        reset();
        return &p_;
    }
    T* operator->() const noexcept { return p_; }
    T* get() const noexcept { return p_; }
    explicit operator bool() const noexcept { return p_ != nullptr; }
    void reset()
    {
        if (p_ != nullptr)
            p_->Release();
        p_ = nullptr;
    }

private:
    T* p_ = nullptr;
};

// PKEY_Device_FriendlyName (defined here to avoid the INITGUID dance).
const PROPERTYKEY kFriendlyName = {{0xa45c254e, 0xdf1c, 0x4efd, {0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0}}, 14};
// KSDATAFORMAT_SUBTYPE_IEEE_FLOAT / _PCM.
const GUID kSubtypeFloat = {0x00000003, 0x0000, 0x0010, {0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71}};
const GUID kSubtypePcm = {0x00000001, 0x0000, 0x0010, {0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71}};

bool createEnumerator(Com<IMMDeviceEnumerator>& e)
{
    return SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator),
                                      reinterpret_cast<void**>(e.put())));
}

juce::String friendlyName(IMMDevice* device)
{
    Com<IPropertyStore> props;
    if (FAILED(device->OpenPropertyStore(STGM_READ, props.put())))
        return {};
    PROPVARIANT v;
    PropVariantInit(&v);
    juce::String name;
    if (SUCCEEDED(props->GetValue(kFriendlyName, &v)) && v.vt == VT_LPWSTR && v.pwszVal != nullptr)
        name = juce::String(v.pwszVal);
    PropVariantClear(&v);
    return name;
}

juce::String deviceId(IMMDevice* device)
{
    LPWSTR id = nullptr;
    juce::String result;
    if (SUCCEEDED(device->GetId(&id)) && id != nullptr) {
        result = juce::String(id);
        CoTaskMemFree(id);
    }
    return result;
}

juce::String defaultRenderId(IMMDeviceEnumerator* e)
{
    Com<IMMDevice> d;
    if (FAILED(e->GetDefaultAudioEndpoint(eRender, eConsole, d.put())))
        return {};
    return deviceId(d.get());
}

/// Converts one interleaved packet to planar float.
void deinterleave(const BYTE* data, UINT32 frames, int channels, int used, bool isFloat, int bits,
                  std::vector<std::vector<float>>& planes)
{
    for (int c = 0; c < used; ++c) {
        float* dst = planes[static_cast<size_t>(c)].data();
        for (UINT32 i = 0; i < frames; ++i) {
            const size_t k = static_cast<size_t>(i) * static_cast<size_t>(channels) + static_cast<size_t>(c);
            float v = 0.0f;
            if (isFloat) {
                v = reinterpret_cast<const float*>(data)[k];
            } else if (bits == 16) {
                v = static_cast<float>(reinterpret_cast<const std::int16_t*>(data)[k]) / 32768.0f;
            } else if (bits == 24) {
                const BYTE* p = data + k * 3;
                const std::int32_t s = (static_cast<std::int32_t>(p[2]) << 24) | (static_cast<std::int32_t>(p[1]) << 16) |
                                       (static_cast<std::int32_t>(p[0]) << 8);
                v = static_cast<float>(s) / 2147483648.0f;
            } else if (bits == 32) {
                v = static_cast<float>(reinterpret_cast<const std::int32_t*>(data)[k]) / 2147483648.0f;
            }
            dst[i] = v;
        }
    }
}

} // namespace
#endif

LoopbackInput::LoopbackInput(MeterProcessor& processor) : juce::Thread("Loopback capture"), processor_(processor) {}

LoopbackInput::~LoopbackInput() { stop(); }

bool LoopbackInput::supported() noexcept
{
#if JUCE_WINDOWS
    return true;
#else
    return false;
#endif
}

std::vector<LoopbackInput::Endpoint> LoopbackInput::endpoints()
{
    std::vector<Endpoint> list;
#if JUCE_WINDOWS
    Com<IMMDeviceEnumerator> e;
    if (!createEnumerator(e))
        return list;
    const auto defaultId = defaultRenderId(e.get());
    Com<IMMDeviceCollection> devices;
    if (FAILED(e->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, devices.put())))
        return list;
    UINT count = 0;
    devices->GetCount(&count);
    for (UINT i = 0; i < count; ++i) {
        Com<IMMDevice> d;
        if (FAILED(devices->Item(i, d.put())))
            continue;
        const auto name = friendlyName(d.get());
        if (name.isNotEmpty())
            list.push_back({name, deviceId(d.get()) == defaultId});
    }
    std::sort(list.begin(), list.end(), [](const Endpoint& a, const Endpoint& b) { return a.name < b.name; });
#endif
    return list;
}

juce::String LoopbackInput::endpointName() const
{
    const juce::ScopedLock sl(nameLock_);
    return endpointName_;
}

void LoopbackInput::start(const juce::String& name)
{
    stop();
    if (!supported())
        return;
    {
        const juce::ScopedLock sl(nameLock_);
        endpointName_ = name;
    }
    state_.store(State::Waiting);
    processor_.beginExternalInput();
    startThread(juce::Thread::Priority::high);
    log::info("loopback input selected: " + (name.isEmpty() ? juce::String("default output") : "'" + name + "'"));
}

void LoopbackInput::stop()
{
    if (isThreadRunning())
        stopThread(3000);
    if (state_.exchange(State::Off) != State::Off)
        processor_.endExternalInput();
}

void LoopbackInput::run()
{
#if JUCE_WINDOWS
    const bool com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
    while (!threadShouldExit()) {
        if (!captureSession()) {
            state_.store(State::Waiting);
            wait(1000);
        }
    }
    if (com)
        CoUninitialize();
#endif
}

bool LoopbackInput::captureSession()
{
#if JUCE_WINDOWS
    Com<IMMDeviceEnumerator> e;
    if (!createEnumerator(e))
        return false;

    // Find the output: by name, or the default one.
    const auto wanted = endpointName();
    const bool followDefault = wanted.isEmpty();
    Com<IMMDevice> device;
    if (followDefault) {
        if (FAILED(e->GetDefaultAudioEndpoint(eRender, eConsole, device.put())))
            return false;
    } else {
        Com<IMMDeviceCollection> devices;
        if (FAILED(e->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, devices.put())))
            return false;
        UINT count = 0;
        devices->GetCount(&count);
        for (UINT i = 0; i < count && !device; ++i) {
            Com<IMMDevice> d;
            if (SUCCEEDED(devices->Item(i, d.put())) && friendlyName(d.get()) == wanted)
                devices->Item(i, device.put());
        }
        if (!device)
            return false;
    }
    const auto activeId = deviceId(device.get());
    const auto activeName = friendlyName(device.get());

    Com<IAudioClient> client;
    if (FAILED(device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(client.put()))))
        return false;
    WAVEFORMATEX* format = nullptr;
    if (FAILED(client->GetMixFormat(&format)) || format == nullptr)
        return false;

    bool isFloat = format->wFormatTag == WAVE_FORMAT_IEEE_FLOAT;
    if (format->wFormatTag == WAVE_FORMAT_EXTENSIBLE && format->cbSize >= 22) {
        const auto* ext = reinterpret_cast<const WAVEFORMATEXTENSIBLE*>(format);
        isFloat = IsEqualGUID(ext->SubFormat, kSubtypeFloat) != 0;
        if (!isFloat && IsEqualGUID(ext->SubFormat, kSubtypePcm) == 0) {
            CoTaskMemFree(format);
            log::warning("loopback: unsupported mix format on '" + activeName + "'");
            return false;
        }
    }
    const int channels = static_cast<int>(format->nChannels);
    const int bits = static_cast<int>(format->wBitsPerSample);
    const double rate = static_cast<double>(format->nSamplesPerSec);
    constexpr REFERENCE_TIME kBuffer = 2000000; // 200 ms
    const HRESULT init = client->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, kBuffer, 0, format, nullptr);
    CoTaskMemFree(format);
    if (FAILED(init) || channels < 1 || rate <= 0.0) {
        log::warning("loopback: could not open '" + activeName + "' (error " + juce::String::toHexString(static_cast<int>(init)) + ")");
        return false;
    }
    Com<IAudioCaptureClient> capture;
    if (FAILED(client->GetService(__uuidof(IAudioCaptureClient), reinterpret_cast<void**>(capture.put()))))
        return false;

    const int used = juce::jmin(channels, static_cast<int>(loudness::kMaxChannels));
    const auto layout = loudness::ChannelLayout::forChannelCount(static_cast<std::size_t>(used));
    std::vector<std::vector<float>> planes(static_cast<size_t>(used), std::vector<float>(48000, 0.0f));
    std::vector<const float*> pointers(static_cast<size_t>(used));
    auto refreshPointers = [&] {
        for (size_t c = 0; c < planes.size(); ++c)
            pointers[c] = planes[c].data();
    };
    refreshPointers();
    processor_.processExternal(pointers.data(), 0, 0, rate, &layout, "loopback");

    if (FAILED(client->Start()))
        return false;
    log::info("loopback capture: '" + activeName + "', " + juce::String(rate, 0) + " Hz, " + juce::String(channels) +
              " ch, " + (isFloat ? juce::String("float") : juce::String(bits) + "-bit"));

    double lastFeedMs = juce::Time::getMillisecondCounterHiRes();
    double lastSoundMs = lastFeedMs; // last time a non-silent sample arrived
    double lastDefaultCheckMs = lastFeedMs;
    bool restart = false;
    while (!threadShouldExit() && !restart) {
        wait(10);
        const double now = juce::Time::getMillisecondCounterHiRes();
        bool gotAudio = false;
        for (;;) {
            UINT32 packet = 0;
            const HRESULT hr = capture->GetNextPacketSize(&packet);
            if (FAILED(hr)) {
                log::warning("loopback: '" + activeName + "' stopped (device changed or removed)");
                client->Stop();
                return false;
            }
            if (packet == 0)
                break;
            BYTE* data = nullptr;
            UINT32 frames = 0;
            DWORD flags = 0;
            if (FAILED(capture->GetBuffer(&data, &frames, &flags, nullptr, nullptr)))
                break;
            if (frames > planes[0].size()) {
                for (auto& p : planes)
                    p.assign(frames, 0.0f);
                refreshPointers();
            }
            if ((flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0 || data == nullptr) {
                for (auto& p : planes)
                    std::fill_n(p.data(), frames, 0.0f);
            } else {
                deinterleave(data, frames, channels, used, isFloat, bits, planes);
                for (const auto& p : planes)
                    if (std::any_of(p.data(), p.data() + frames, [](float v) { return std::abs(v) > 1.0e-5f; })) {
                        lastSoundMs = now;
                        break;
                    }
            }
            capture->ReleaseBuffer(frames);
            processor_.processExternal(pointers.data(), used, static_cast<int>(frames), rate, nullptr, "loopback");
            gotAudio = true;
        }

        if (gotAudio) {
            lastFeedMs = now;
        } else if (now - lastFeedMs > 40.0) {
            // Nothing is playing: Windows sends no packets. Feed the silence
            // the listener hears, so the measurement time keeps running.
            auto frames = static_cast<int>(juce::jmin(0.5, (now - lastFeedMs) / 1000.0) * rate);
            while (frames > 0) {
                const int n = juce::jmin(frames, static_cast<int>(planes[0].size()));
                for (auto& p : planes)
                    std::fill_n(p.data(), n, 0.0f);
                processor_.processExternal(pointers.data(), used, n, rate, nullptr, "loopback");
                frames -= n;
            }
            lastFeedMs = now;
        }
        // Silent for 3 s: tell the user (wrong output chosen, or nothing playing).
        state_.store(now - lastSoundMs > 3000.0 ? State::Silent : State::Running);

        // Following the default output: restart when the user changes it.
        if (followDefault && now - lastDefaultCheckMs > 1000.0) {
            lastDefaultCheckMs = now;
            if (defaultRenderId(e.get()) != activeId) {
                log::info("loopback: default output changed");
                restart = true;
            }
        }
    }
    client->Stop();
    return true;
#else
    return false;
#endif
}

} // namespace lm
