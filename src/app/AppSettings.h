// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_data_structures/juce_data_structures.h>

namespace lm {

/// Preferences shared by the standalone application and every plug-in
/// instance on this computer (language, default standard). Stored as a local
/// file in the user's settings folder; never transmitted.
class AppSettings {
public:
    AppSettings();

    [[nodiscard]] juce::String language() const;
    void setLanguage(const juce::String& code);

    [[nodiscard]] juce::String defaultStandardId() const;
    void setDefaultStandardId(const juce::String& id);

    // Generic preferences (radar speed, thresholds, FFmpeg folder, ...).
    [[nodiscard]] double getDouble(const juce::String& key, double fallback) const;
    [[nodiscard]] juce::String getString(const juce::String& key, const juce::String& fallback = {}) const;
    /// Stores a value; an empty var removes the key.
    void set(const juce::String& key, const juce::var& value);

    /// Language chosen in the installer (Windows), if any.
    [[nodiscard]] static juce::String installerLanguage();

private:
    mutable juce::ApplicationProperties properties_;
};

} // namespace lm
