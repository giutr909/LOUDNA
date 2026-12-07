// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_core/juce_core.h>

#include <array>

namespace lm::i18n {

struct Language {
    const char* code;       ///< "en", "pt-BR", "es-ES"
    const char* nativeName; ///< shown in the language selector
};

/// Supported user-interface languages; the first one is the source language.
const std::array<Language, 3>& languages();

/// Language to use when the user has not chosen one: saved preference,
/// then the installer choice, then the operating-system language.
juce::String resolveInitialLanguage();

/// Installs the translation for `code` (falls back to English).
void apply(const juce::String& code);

juce::String current();

} // namespace lm::i18n
