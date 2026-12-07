// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_core/juce_core.h>

/// Local diagnostic log.
///
/// - Files live in the user's application-data folder (see directory()).
/// - Only technical information is written (versions, OS, audio device,
///   sample rate, errors, dropouts). No personal data, no file paths beyond
///   the file name, nothing is ever transmitted.
/// - Never call these functions from the audio thread.
namespace lm::log {

/// Opens the log for this process. Safe to call more than once (plug-in
/// instances share one file per process). `context` is "standalone" or the
/// plug-in format name.
void open(const juce::String& context);
void close();

void info(const juce::String& message);
void warning(const juce::String& message);
void error(const juce::String& message);

juce::File directory();

} // namespace lm::log
