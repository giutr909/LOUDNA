# Roadmap

Phases are delivered in order. Each phase ends with bug fixing and a usability review before
the next one starts.

## Phase 1 – Windows (current)

- [x] Measurement core: BS.1770-5, EBU Tech 3341 / 3342, true peak, any layout up to 32 channels
- [x] Conformance tests (synthetic EBU cases) in the CTest suite
- [x] Standalone application (WASAPI, DirectSound and every installed ASIO driver)
- [x] VST3 plug-in
- [x] Command-line analyser (text / JSON, exit codes for automation)
- [x] Presets: broadcast, streaming, music; compliance colours
- [x] UI in English, Portuguese (Brazil) and Spanish (Spain)
- [x] Local diagnostic log, audio dropout counter, crash log
- [ ] Validation with the official EBU Tech 3341 / 3342 test files (and BS.2217 compliance material)
- [x] User-defined ("custom") standards with editable targets and limits, saved standards (JSON import / export)
- [x] Measurement report export (HTML printable to PDF, CSV every 100 ms, JSON) and live CSV log of readings
- [x] Live / File modes; media pool with pending / analysing / analysed status
- [x] FFmpeg-based decoder (bundled LGPL build): video containers (MP4, MOV, MXF, MKV…) and
      common codecs; stream selection in the CLI
- [x] Radial ("radar") loudness history, segmented true-peak meters, correlation and
      stereo image meters
- [x] Mini timeline with waveform, loudness curves and video thumbnails
- [x] Settings window and user guide (EN / PT-BR / ES)
- [x] Audio stream selection in the media pool UI
- [x] `--render-ui` developer option: renders the UI to PNG files for review
- [x] Interface design tokens (open-source fonts, type scale, colours), logo and icon,
      themed title bar, notification-area icon and running in the background
- [x] Object-based ADM BWF rendering (ITU-R BS.2127) before measurement, with the open EBU
      libraries (Apache-2.0): 2.0, 5.1, 5.1.4, 7.1.4, 9.1.4 and 22.2 (BS.2051 layouts)
- [x] Native OBS Studio filter (Windows) that sends a source's audio to the application
      through shared memory, without a virtual cable
- [ ] OBS Studio filter for Linux and macOS
- [ ] ADM in other containers (MXF with S-ADM, serial ADM) and diffuse decorrelation filters
- [x] Native WASAPI loopback capture (measure any playback device without a virtual cable)
- [ ] Explicit channel-layout selection in the standalone app (mono, stereo, 5.1, 7.1, 7.1.4,
      9.1.6, custom positions and weights)
- [x] EBU +9 / +18 relative scales, LU display mode
- [ ] Leq(m) measurement for cinema
- [ ] Code signing and installer release pipeline
- [ ] Accessibility review (keyboard navigation, screen reader labels, colour-blind safe palette)

## Phase 2 – Linux (Debian / Ubuntu x64)

- [ ] ALSA / JACK / PipeWire (via JACK or ALSA) audio
- [ ] VST3 on Linux, `.deb` package
- [ ] Build and tests of the full application on Linux

## Phase 3 – macOS

- [ ] CoreAudio, AU + VST3, universal binary (arm64 + x86_64)
- [ ] Notarised `.pkg` installer

## Phase 4 – Processing (after the phases above, no date)

Automatic loudness normalisation of files and streams according to user parameters:
gain to target, true-peak limiting, LRA control, batch processing, real-time
normalisation in the plug-in. Not started; the architecture keeps the extension points
described in [ARCHITECTURE](ARCHITECTURE.md#extension-points-for-the-processing-phase).

## Plug-in formats: notes

* **VST3** is the delivered plug-in format (SDK under the MIT licence).
* **VST2** cannot be built: its SDK is no longer distributed or licensed to new developers.
  OBS Studio is covered by a native OBS filter instead (see the user guide): it sends the
  audio of an OBS source to the standalone application.
* **AU** is built on macOS. **CLAP** and **LV2** may be added later.
