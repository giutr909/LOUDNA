# Architecture

## Goals that drive the design

1. **Measurement correctness first.** The algorithms are isolated in a framework-free C++20
   library that is tested against the EBU conformance cases on every platform.
2. **Real-time safety.** Nothing on the audio thread allocates, locks or performs I/O.
3. **One code base, three platforms.** Windows is the first delivery target; Linux and macOS
   use the same sources (no platform-specific code outside JUCE and the build files).
4. **Ready for processing.** The future loudness-normalisation phase must plug in without
   rewriting the measurement or the UI (see [ROADMAP](ROADMAP.md)).

## Technology choices

| Concern | Choice | Why |
|---|---|---|
| Language | C++20 | Deterministic performance (no GC pauses), the language of every audio plug-in SDK, mature tooling on all three platforms |
| Audio I/O, plug-in formats, GUI | JUCE 8 (AGPLv3 edition) | One API for ASIO / WASAPI / DirectSound, CoreAudio, ALSA / JACK; VST3 / AU / standalone wrappers; GPU-accelerated 2D UI |
| Build | CMake ≥ 3.25 with presets | Native IDE projects on Windows / macOS, Ninja on Linux, reproducible builds |
| Tests | Catch2 v3 + CTest | Header-light, runs everywhere, one command (`ctest`) |
| Installer (Windows) | Inno Setup 6 | Free, scriptable, supports the multilingual wizard, licence page and custom folder pages required |

## Repository layout

```
libs/loudness/          measurement core (no JUCE dependency)
  include/loudness/       public headers
  src/                    implementation
  tests/                  unit + conformance tests (Catch2)
src/app/                standalone application + plug-ins (JUCE)
  media/                  FFmpeg front-end, file analysis, media pool
  ui/                     theme (design tokens: docs/DESIGN.md), radar, meters, file views, settings, display options (MeterOptions)
src/cli/                command-line analyser
resources/translations/ UI translations (pt-BR, es-ES)
packaging/windows/      Inno Setup installer script
legal/                  terms of use (en, pt-BR, es)
docs/                   documentation
cmake/ProjectInfo.cmake product name, codes, identifiers (single source of truth)
cmake/FFmpeg.cmake      pinned download of the bundled FFmpeg (Windows)
```

## Measurement core (`libs/loudness`)

```
float samples ─► KWeightingFilter (per channel, double precision)
                 └─► Σ y² per 100 ms sub-block ─► weighted sum Σ Gᵢ·zᵢ
                                                   ├─ momentary  = mean of last 4 sub-blocks (400 ms)
                                                   ├─ short-term = mean of last 30 sub-blocks (3 s)
                                                   ├─ GatedHistogram (400 ms blocks, 75 % overlap) ─► integrated
                                                   └─ GatedHistogram (3 s values at 10 Hz)         ─► LRA
              ─► TruePeakDetector (per channel, polyphase oversampling ≥ 176.4 kHz)
```

* **K-weighting.** Coefficients are derived analytically for any sample rate; at 48 kHz they
  equal the BS.1770 tables (checked by a test).
* **Channel weighting.** `ChannelLayout` stores the azimuth and elevation of every channel and
  applies the BS.1770-5 rule (LFE excluded; 1.41 for |elevation| < 30° and 60° ≤ |azimuth| ≤ 120°;
  1.0 otherwise). Host channel sets are mapped to positions in `src/app/ChannelMapping.cpp`.
  Custom weights can override the rule.
* **Gating without unbounded memory.** `GatedHistogram` stores block energies in 0.01 LU bins
  (-70 to +30 LUFS) with the exact count and energy sum per bin. Integrated loudness and LRA
  are therefore exact to a few thousandths of a LU, while memory stays constant (≈ 320 kB per
  meter) even for 24/7 operation.
* **True peak.** Kaiser-windowed sinc, 24 taps per phase, oversampling ×4 below 88.2 kHz,
  ×2 below 176.4 kHz. Phase 0 is the identity, so true peak ≥ sample peak by construction.
* **Readings.** Published every 100 ms through `StepListener` as a trivially copyable
  `Readings` struct.

## Threading model

```
audio thread                          message (UI) thread
────────────                          ───────────────────
processBlock()
  ├ reset request? (atomic flag)
  ├ paused?        (atomic flag)
  └ LoudnessMeter::process()
       └ every 100 ms: onMeterStep()
            ├ TripleBuffer<Readings>.publish()  ──►  pullReadings()   (30 Hz timer)
            └ SpscQueue<HistoryPoint>.push()    ──►  popHistory()
```

* `TripleBuffer` and `SpscQueue` (in `Realtime.hpp`) are lock-free and wait-free for the
  producer; if the UI is closed, history points are dropped and counted, never blocking audio.
* The layout used for the UI is copied under a mutex that the audio thread never takes.
* Audio passes through unchanged: the plug-in adds no latency and no colouration. In the
  standalone application, input is monitored to the selected output with the device's own
  buffer latency only.

## Standalone application

`src/app/StandaloneApp.cpp` replaces JUCE's default standalone wrapper so that:

* audio input is **not** muted by default (a meter must hear its input);
* the audio device's xrun counter is shown as "Dropouts" and logged;
* a crash handler writes a stack trace to the local log;
* the title bar is drawn by the theme (`LookAndFeel::drawDocumentWindowTitleBar`); JUCE reports
  the caption, buttons and borders to Windows, so snap layouts and Aero Snap keep working;
* an optional notification-area icon (`TrayIcon`) and "keep running in the background":
  `MainWindow::closeButtonPressed` hides the window instead of quitting when
  `MeterOptions::closeToTray` is on. The application watches the options generation and
  never leaves a hidden window without the icon.

Audio devices: any input/output the operating system exposes (interfaces, built-in audio,
virtual cables and loopback drivers) through WASAPI, DirectSound and every installed ASIO
driver (see [BUILDING](BUILDING.md)). The input list enumerates all device types each time it
is opened, so drivers installed or devices plugged in later appear. On Linux, ALSA and JACK;
on macOS, CoreAudio.

Loopback (Windows): a WASAPI loopback capture of an output device runs on its own thread and
feeds the meter through the external-input path used by the OBS bridge; when the output is
idle (no packets) it feeds silence so the measured time keeps running.

File playback: a decoder thread (FFmpeg with seek and resampling to the device rate, or the
built-in readers) fills a lock-free stereo ring that the audio callback reads. A seek bumps a
generation counter; the decoder flushes the ring while the audio thread outputs silence. The
monitor output (live input or file) has its own gain ramp and is off at start. A second
lock-free FIFO carries the monitored stereo signal to the spectrum and vectorscope views.

Progressive analysis: the analysis thread publishes immutable partial results (steps and a
min/max waveform at 50 points/s) every 200 ms, so the timeline fills while a file is
analysed. Readings at a playback cursor are recomputed from the 100 ms steps: integrated
loudness from the 400 ms momentary blocks with the absolute and relative gates, LRA from the
gated short-term values (P95 - P10).

## Logging and error reporting

`src/app/Log.cpp` writes a daily file per context (standalone / plug-in) in the user's
application-data folder (`%APPDATA%\<Product>\logs` on Windows, `~/Library/Logs/<Product>` on
macOS, `~/.config/<Product>/logs`-equivalent on Linux). Files older than 30 days are removed.
Only technical information is logged; logging is never done from the audio thread.

## File analysis

`media::analyse()` (`src/app/media/MediaAnalysis.cpp`) decodes a file and runs the same
`LoudnessMeter` faster than real time, keeping one point per 100 ms step for the radar and
the timeline. The media pool (`MediaPool`) runs up to eight worker threads; the number that
take files at once is a setting (1 to 8, default 2). Each analysis is a numbered *run*:
removing, clearing, re-queuing or cancelling a file makes its run stale, the worker stops at
its next progress callback and its results are dropped. Pause blocks the workers inside the
progress callback (the decoder waits on its pipe). The pool publishes immutable snapshots of
each item, so the UI never locks against the workers. The CLI calls the same function.

Exports (`src/app/Reports.cpp`): printable HTML report, CSV of the 100 ms steps, structured
JSON data (stable English keys, `null` for values not available) and the live CSV log.

Decoders, in order of preference:

1. **FFmpeg**, run as a separate process (`ffprobe` for the stream list, `ffmpeg` writing raw
   32-bit float PCM to a pipe). It is never linked, so the project stays AGPL-only and the
   bundled LGPL build can be replaced. Search order: folder chosen in Settings, `ffmpeg/`
   next to the executable or plug-in, the executable folder, then the PATH.
2. **Built-in JUCE decoders** (WAV, AIFF, FLAC, Ogg Vorbis, MP3) when FFmpeg is not found.

Channel positions come from FFmpeg's layout name and feed the BS.1770 weights. Codecs that
can carry immersive objects (E-AC-3 JOC, TrueHD, AC-4) are measured on the decoded channel
bed and flagged with a warning.

### ADM rendering

Wave / BW64 files with ADM metadata (`axml` + `chna`) go through `media/AdmRenderer`:
libbw64 reads the file, libadm parses the metadata (common definitions added), and the
programme is walked explicitly (programme -> content -> object -> track UID -> channel
format). Each `audioBlockFormat` is turned into libear metadata; libear's ITU-R BS.2127
gain calculators give direct and diffuse gains per block, interpolated over the block (or
over `interpolationLength` when `jumpPosition` is set). Direct and diffuse gains are
combined by power, because loudness only depends on energy and decorrelation filters would
add latency without changing the result. The rendered layout (BS.2051: 0+2+0 ... 9+10+3,
7.1.4 by default) feeds the normal BS.1770 measurement with its loudspeaker positions. If
rendering fails, the tracks are measured as channels and a warning carries the reason.
`LM_ENABLE_ADM=OFF` builds a stub that always falls back.

## Local audio bridge and OBS Studio filter

`libs/bridge` (`lmbridge`) is a small library with no dependency: a named shared-memory
region (`Local\LoudnaAudioBridge1` on Windows, a POSIX shm object elsewhere) with
eight slots. Each slot has a single writer (claimed with a compare-and-swap), a ring of
65 536 planar float frames for up to eight channels, a seqlock-protected format and name,
a heartbeat and a session number. Readers attach by slot and session, detect format
changes, session ends and overruns, and never block the writer.

`src/obs` is the OBS Studio audio filter (`loudna-obs`). It writes the audio of its
source to a slot and returns it unchanged. In the application, `BridgeInput` (a thread)
reads the chosen slot and feeds `MeterProcessor::processExternal`, which replaces the audio
device input while it is active (the two inputs are kept mutually exclusive with atomics).
The source is found again by name after OBS restarts.

## User interface

`MeterEditor` hosts two modes. **Live** shows the radar (short-term history on a
revolution of 1 min to 24 h, momentary dial, Peak / Loud lamps), the readouts, segmented
true-peak meters, correlation and stereo image. **File** (standalone only) shows the media
pool and the selected file: radar of the whole file, readouts and a mini timeline with the
waveform, loudness curves and video thumbnails. The radar draws into a cached image and only
repaints new slices, so its cost does not grow with the history length.

## Extension points for the processing phase

* `LoudnessMeter` is independent of I/O and can be run twice (analysis pass + verification
  pass) by an offline normaliser.
* `LoudnessStandard` already carries every target a normaliser needs (integrated target,
  tolerances, max true peak, max LRA, max short-term).
* The processor passes audio through untouched today; a processing stage (gain, true-peak
  limiter) can be inserted in `processBlock` behind a parameter without changing the meter.
