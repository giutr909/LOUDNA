// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Localisation.h"

#include "AppSettings.h"

#include <BinaryData.h>
#include <array>

namespace lm::i18n {

namespace {
juce::String currentCode = "en";

juce::String normalise(juce::String code)
{
    code = code.trim().toLowerCase().replaceCharacter('_', '-');
    if (code.startsWith("pt") || code.contains("portuguese"))
        return "pt-BR";
    if (code.startsWith("es") || code.contains("spanish"))
        return "es-ES";
    if (code.startsWith("en"))
        return "en";
    return {};
}
} // namespace

const std::array<Language, 3>& languages()
{
    static const std::array<Language, 3> list{{
        {"en", "English"},
        {"pt-BR", "Portugu\xc3\xaas (Brasil)"},
        {"es-ES", "Espa\xc3\xb1ol (Espa\xc3\xb1" "a)"},
    }};
    return list;
}

juce::String resolveInitialLanguage()
{
    const juce::SharedResourcePointer<AppSettings> settings;
    if (auto saved = normalise(settings->language()); saved.isNotEmpty())
        return saved;
    if (auto installer = normalise(AppSettings::installerLanguage()); installer.isNotEmpty())
        return installer;
    if (auto os = normalise(juce::SystemStats::getUserLanguage()); os.isNotEmpty())
        return os;
    return "en";
}

void apply(const juce::String& requested)
{
    auto code = normalise(requested);
    if (code.isEmpty())
        code = "en";

    const char* data = nullptr;
    int size = 0;
    if (code == "pt-BR") {
        data = LmResources::ptBR_txt;
        size = LmResources::ptBR_txtSize;
    } else if (code == "es-ES") {
        data = LmResources::esES_txt;
        size = LmResources::esES_txtSize;
    }

    if (data != nullptr)
        juce::LocalisedStrings::setCurrentMappings(
            new juce::LocalisedStrings(juce::String::fromUTF8(data, size), false));
    else
        juce::LocalisedStrings::setCurrentMappings(nullptr);

    currentCode = code;
}

juce::String current() { return currentCode; }

} // namespace lm::i18n
