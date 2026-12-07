// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Log.h"

namespace lm::log {

namespace {

constexpr int kKeepDays = 30;

struct State {
    juce::CriticalSection lock;
    std::unique_ptr<juce::FileLogger> logger;
    int users = 0;
};

State& state()
{
    static State s;
    return s;
}

void removeOldFiles(const juce::File& dir)
{
    const auto limit = juce::Time::getCurrentTime() - juce::RelativeTime::days(kKeepDays);
    for (const auto& entry : juce::RangedDirectoryIterator(dir, false, "*.log"))
        if (entry.getModificationTime() < limit)
            entry.getFile().deleteFile();
}

void write(const char* level, const juce::String& message)
{
    auto& s = state();
    const juce::ScopedLock sl(s.lock);
    const auto line = juce::Time::getCurrentTime().formatted("%Y-%m-%d %H:%M:%S") + " [" + level + "] " + message;
    if (s.logger != nullptr)
        s.logger->logMessage(line);
    DBG(line);
}

} // namespace

juce::File directory()
{
#if JUCE_MAC
    return juce::File::getSpecialLocation(juce::File::userHomeDirectory)
        .getChildFile("Library/Logs")
        .getChildFile(LM_PRODUCT_NAME);
#else
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile(LM_PRODUCT_NAME)
        .getChildFile("logs");
#endif
}

void open(const juce::String& context)
{
    auto& s = state();
    const juce::ScopedLock sl(s.lock);
    if (s.users++ > 0)
        return;

    const auto dir = directory();
    if (!dir.createDirectory())
        return; // logging is best-effort; the meter keeps working without it
    removeOldFiles(dir);

    const auto file = dir.getChildFile(juce::File::createLegalFileName(
        context + "_" + juce::Time::getCurrentTime().formatted("%Y-%m-%d") + ".log"));
    const auto header = juce::String(LM_PRODUCT_NAME) + " " + LM_VERSION_STRING + " (" + context + ")\n" +
                        juce::SystemStats::getOperatingSystemName() + ", " +
                        juce::String(juce::SystemStats::getNumCpus()) + " CPUs, JUCE " +
                        juce::SystemStats::getJUCEVersion();
    s.logger = std::make_unique<juce::FileLogger>(file, header, 1024 * 1024);
}

void close()
{
    auto& s = state();
    const juce::ScopedLock sl(s.lock);
    if (s.users > 0 && --s.users == 0)
        s.logger.reset();
}

void info(const juce::String& message) { write("INFO", message); }
void warning(const juce::String& message) { write("WARN", message); }
void error(const juce::String& message) { write("ERROR", message); }

} // namespace lm::log
