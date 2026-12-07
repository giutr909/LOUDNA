// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace lm {

/// Developer tool: renders the user interface to PNG files without opening an
/// audio device or capturing the screen, so layout changes can be reviewed
/// (and attached to pull requests).
///
///   "LOUDNA.exe" --render-ui <output folder> [--lang en|pt-BR|es-ES]
///                        [--with-ffmpeg] [--obs-source <name>] [file ...]
///
/// Live mode is fed with a synthetic programme; the files given (if any) are
/// analysed in file mode. FFmpeg is only used with --with-ffmpeg.
/// `onFinished(exitCode)` is called on the message thread when done.
void runUiSnapshot(const juce::String& commandLine, std::function<void(int)> onFinished);

} // namespace lm
