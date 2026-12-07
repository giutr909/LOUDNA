// SPDX-License-Identifier: AGPL-3.0-or-later
#include "AppSettings.h"

namespace lm {

AppSettings::AppSettings()
{
    juce::PropertiesFile::Options options;
    options.applicationName = juce::String(LM_PRODUCT_NAME) + " Preferences";
    options.filenameSuffix = ".settings";
    options.osxLibrarySubFolder = "Application Support";
#if JUCE_LINUX || JUCE_BSD
    options.folderName = "~/.config/" LM_PRODUCT_NAME;
#else
    options.folderName = LM_PRODUCT_NAME;
#endif
    // Several plug-in instances may share the file.
    options.processLock = nullptr;
    options.millisecondsBeforeSaving = 500;
    properties_.setStorageParameters(options);
}

juce::String AppSettings::language() const
{
    auto* file = properties_.getUserSettings();
    return file != nullptr ? file->getValue("language") : juce::String();
}

void AppSettings::setLanguage(const juce::String& code)
{
    if (auto* file = properties_.getUserSettings()) {
        file->setValue("language", code);
        file->saveIfNeeded();
    }
}

juce::String AppSettings::defaultStandardId() const
{
    auto* file = properties_.getUserSettings();
    return file != nullptr ? file->getValue("defaultStandard", "ebu-r128") : juce::String("ebu-r128");
}

void AppSettings::setDefaultStandardId(const juce::String& id)
{
    if (auto* file = properties_.getUserSettings()) {
        file->setValue("defaultStandard", id);
        file->saveIfNeeded();
    }
}

double AppSettings::getDouble(const juce::String& key, double fallback) const
{
    auto* file = properties_.getUserSettings();
    return file != nullptr ? file->getDoubleValue(key, fallback) : fallback;
}

juce::String AppSettings::getString(const juce::String& key, const juce::String& fallback) const
{
    auto* file = properties_.getUserSettings();
    return file != nullptr ? file->getValue(key, fallback) : fallback;
}

void AppSettings::set(const juce::String& key, const juce::var& value)
{
    if (auto* file = properties_.getUserSettings()) {
        if (value.isVoid())
            file->removeValue(key);
        else
            file->setValue(key, value);
        file->saveIfNeeded();
    }
}

juce::String AppSettings::installerLanguage()
{
#if JUCE_WINDOWS
    return juce::WindowsRegistry::getValue("HKEY_CURRENT_USER\\Software\\" LM_PRODUCT_NAME "\\Language");
#else
    return {};
#endif
}

} // namespace lm
