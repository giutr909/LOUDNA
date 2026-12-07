// SPDX-License-Identifier: AGPL-3.0-or-later
//
// OBS Studio audio filter that sends the audio of a source to the Loudness
// Meter application through the local audio bridge (shared memory on this
// computer; nothing is sent over a network). The audio passes through the
// filter unchanged.
//
// Usage in OBS: Filters of an audio source -> + -> "LOUDNA". In the
// application, choose "OBS: <source name>" as the live input.

#include <obs-module.h>

#include "lmbridge/AudioBridge.hpp"

#include <atomic>
#include <cstring>
#include <string>

OBS_DECLARE_MODULE()

namespace {

enum class Language { English, Portuguese, Spanish };
std::atomic<Language> gLanguage{Language::English};

struct Strings {
    const char* filterName;
    const char* info;
    const char* bridgeError;
};

const Strings& strings()
{
    static const Strings en{
        "LOUDNA",
        "Sends this source's audio to the LOUDNA application on this computer (no network, "
        "audio unchanged). In the application choose LIVE and then the input \"OBS: <source name>\".",
        "The local audio bridge could not be opened (all slots in use?)."};
    static const Strings pt{
        "LOUDNA",
        "Envia o áudio desta fonte para o aplicativo LOUDNA neste computador (sem rede, "
        "áudio inalterado). No aplicativo, escolha AO VIVO e a entrada \"OBS: <nome da fonte>\".",
        "Não foi possível abrir a ponte de áudio local (todas as vagas em uso?)."};
    static const Strings es{
        "LOUDNA",
        "Envía el audio de esta fuente a la aplicación LOUDNA en este ordenador (sin red, "
        "audio sin cambios). En la aplicación elija EN DIRECTO y la entrada \"OBS: <nombre de la fuente>\".",
        "No se pudo abrir el puente de audio local (¿todas las plazas en uso?)."};
    switch (gLanguage.load()) {
    case Language::Portuguese: return pt;
    case Language::Spanish: return es;
    case Language::English: break;
    }
    return en;
}

lmbridge::SpeakerLayout layoutFor(size_t channels)
{
    switch (channels) {
    case 1: return lmbridge::SpeakerLayout::Mono;
    case 2: return lmbridge::SpeakerLayout::Stereo;
    case 3: return lmbridge::SpeakerLayout::TwoPointOne;
    case 4: return lmbridge::SpeakerLayout::FourPointZero;
    case 5: return lmbridge::SpeakerLayout::FourPointOne;
    case 6: return lmbridge::SpeakerLayout::FivePointOne;
    case 8: return lmbridge::SpeakerLayout::SevenPointOne;
    default: break;
    }
    return lmbridge::SpeakerLayout::Unknown;
}

struct FilterData {
    obs_source_t* context = nullptr;
    lmbridge::Writer writer;
    std::uint32_t callbacks = 0;
};

const char* filterGetName(void*) { return strings().filterName; }

void* filterCreate(obs_data_t*, obs_source_t* context)
{
    auto* data = new FilterData();
    data->context = context;
    if (!data->writer.open())
        blog(LOG_WARNING, "[loudna] %s", strings().bridgeError);
    return data;
}

void filterDestroy(void* p) { delete static_cast<FilterData*>(p); }

obs_audio_data* filterAudio(void* p, obs_audio_data* audio)
{
    auto* data = static_cast<FilterData*>(p);
    if (!data->writer.isOpen() || audio == nullptr || audio->frames == 0)
        return audio;

    audio_t* output = obs_get_audio();
    const size_t channels = audio_output_get_channels(output);
    const uint32_t rate = audio_output_get_sample_rate(output);
    data->writer.setFormat(rate, static_cast<std::uint32_t>(channels), layoutFor(channels));

    // Refresh the displayed name about once a second (sources can be renamed).
    if ((data->callbacks++ % 48) == 0)
        if (obs_source_t* parent = obs_filter_get_parent(data->context))
            if (const char* name = obs_source_get_name(parent))
                data->writer.setName(name);

    const float* planes[lmbridge::kMaxChannels] = {};
    const size_t n = channels < static_cast<size_t>(lmbridge::kMaxChannels) ? channels
                                                                            : static_cast<size_t>(lmbridge::kMaxChannels);
    for (size_t c = 0; c < n; ++c)
        planes[c] = reinterpret_cast<const float*>(audio->data[c]);
    data->writer.write(planes, static_cast<std::uint32_t>(n), audio->frames);
    return audio; // unchanged
}

obs_properties_t* filterProperties(void*)
{
    obs_properties_t* props = obs_properties_create();
    obs_properties_add_text(props, "info", strings().info, OBS_TEXT_INFO);
    return props;
}

} // namespace

MODULE_EXPORT const char* obs_module_name(void) { return "LOUDNA"; }

MODULE_EXPORT const char* obs_module_description(void)
{
    return "Sends audio to the LOUDNA application (ITU-R BS.1770 / EBU R 128 loudness metering).";
}

MODULE_EXPORT void obs_module_set_locale(const char* locale)
{
    Language lang = Language::English;
    if (locale != nullptr) {
        if (std::strncmp(locale, "pt", 2) == 0)
            lang = Language::Portuguese;
        else if (std::strncmp(locale, "es", 2) == 0)
            lang = Language::Spanish;
    }
    gLanguage.store(lang);
}

MODULE_EXPORT void obs_module_free_locale(void) {}

MODULE_EXPORT bool obs_module_load(void)
{
    obs_source_info info = {};
    info.id = "loudna_bridge_filter";
    info.type = OBS_SOURCE_TYPE_FILTER;
    info.output_flags = OBS_SOURCE_AUDIO;
    info.get_name = filterGetName;
    info.create = filterCreate;
    info.destroy = filterDestroy;
    info.filter_audio = filterAudio;
    info.get_properties = filterProperties;
    obs_register_source(&info);
    blog(LOG_INFO, "[loudna] filter registered");
    return true;
}
