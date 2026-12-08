# Changelog

All notable changes are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
[Semantic Versioning](https://semver.org/).

## [Unreleased]

## [0.1.0] - 2026-12-07

### Security
- A damaged or hostile media file can no longer crash the application, the plug-in host or
  the command-line tool: channel count, sample rate and duration read from file headers and
  ffprobe are bounded before they size any buffer (at most 512 channels and 1.536 MHz), and
  an analysis that fails unexpectedly is reported as an error.
- The OBS bridge ignores streams with an implausible sample rate (outside 8 to 768 kHz).
- Dependencies fetched from Git by tag (JUCE, Catch2, libobs headers) are checked against a
  pinned commit at configure time.

### Added
- Measurement core implementing ITU-R BS.1770-5 (K-weighting, position-based channel
  weighting, gating, true peak) and EBU Tech 3341 / 3342 (momentary, short-term,
  integrated, loudness range), with constant memory for 24/7 operation.
- Conformance test suite reproducing the EBU Tech 3341 / 3342 minimum requirements.
- Standalone application and VST3 plug-in (Windows), with true-peak meters per channel,
  momentary / short-term bars, readouts, history graph and compliance indication.
- Delivery presets: EBU R 128 (+ live, s1), ATSC A/85, Brazil, OP-59, ARIB TR-B32,
  streaming and music references.
- Offline file analysis in the application and the `loudna-analyze` command-line tool
  (text / JSON output, exit codes).
- User interface in English, Portuguese (Brazil) and Spanish (Spain).
- Local diagnostic log, audio dropout counter and crash log.
- Windows installer script with language selection, terms acceptance and folder selection.
- Redesigned interface: Live / File modes, radar with momentary dial and Peak / Loud
  lamps, segmented true-peak meters, correlation and stereo-image meters, settings window.
- Media pool with pending / analysing / analysed / error status, drag and drop of files and
  folders, per-file radar, readouts and mini timeline (waveform, loudness curves, video
  thumbnails or file format for audio).
- Bundled FFmpeg (LGPL build, run as a separate program) for video containers and codecs;
  `--stream` and `--ffmpeg` options in the CLI.
- Detection of object-capable codecs (E-AC-3 JOC, TrueHD, AC-4), with a warning.
- ADM BWF rendering with the open ITU-R BS.2127 renderer (EBU libraries) to 2.0, 5.1,
  5.1.4, 7.1.4, 9.1.4 or 22.2 before measurement; layout in Settings and `--adm-layout` in
  the CLI; automated regression test with known-loudness ADM files.
- Native OBS Studio filter (Windows) and "OBS: <source>" live input in the application,
  through a local shared-memory audio bridge (no network).
- Audio stream selection in the file details; `--no-ffmpeg` option in the CLI.
- `--render-ui` developer option that renders the interface to PNG files.
- User guide in English, Portuguese (Brazil) and Spanish.
- Main display chooser: radar, loudness history, bar meters, loudness distribution,
  1/3-octave spectrum and vectorscope, in live and file mode.
- Input list with every audio device of every driver type found on the computer (WASAPI,
  DirectSound and all installed ASIO drivers), refreshed when opened, plus OBS sources.
  ASIO support is built in by default (SDK headers downloaded at build time; no driver is
  bundled).
- File playback with a cursor: click or drag in the timeline to see the radar, views and
  readouts up to that moment.
- Monitor output with volume, for the live input and for file playback.
- Progressive timeline: waveform and loudness curves appear while a file is analysed.
- Neutral graphite interface theme (translucent panels, no coloured backdrop) that scales
  with the window size.
- Loopback live input (Windows): measure what an output device plays, without a virtual
  cable; follows the default output.
- `--list-devices` diagnostic option.
- True-peak, correlation and stereo-image meters in file mode (whole-file peaks when
  stopped, the audio being played during playback).
- Native window title bar with maximise button (double-click and Windows snap layouts too).
- Streaming platform presets in two groups (audio and video). The tooltip of the standard
  list shows the source of the chosen preset (official or reported).
- "(?)" help next to "ADM files: render to" in Settings (tooltip on hover, bubble on click).
- Custom standard: target, tolerances and optional limits (true peak, loudness range,
  short-term maximum / minimum, momentary maximum) set in Settings, chosen as "Custom" in
  the standard list.
- Configurable readout column: six slots chosen and ordered in Settings, with new values:
  momentary, sliding loudness (10 s), downmix deviation, gain to target and overs / unders.
- Loudness unit: LUFS, LKFS or LU relative to the target, on readouts, scales and the radar.
- Radar ring spacing (3 to 12 LU) and momentary dial range (+9 / +18 LU).
- "Loudness max" readout from short-term or momentary loudness.
- Peak alert level (standard limit, -12 to 0 dBTP, or off) with lamp hold time; peak meter
  hold time (off, 1 to 10 s, until reset).
- Short-term maximum / minimum shown as dashed lines on the radar, history and distribution,
  counted as overs / unders, and marked on the file timeline.
- Downmix deviation in the measurement core: stereo downmix (multichannel) or mono downmix
  (stereo) minus the source, short-term and programme, with configurable centre / surround
  gains and stereo-to-mono rule (Settings > Downmix). Ls/Rs correlation in the core.
- Plug-ins: "Follow transport" and "Reset on play" (saved with the project); the status bar
  shows the host transport.
- Settings window organised in tabs: General, Meters, Readouts, Custom standard, Downmix,
  Analysers.
- Ls/Rs correlation row under the L/R correlation meter for surround layouts.
- Spectrum analyser options: 31 or 10 bands, slow / fast / impulse response, manual or
  automatic top of the scale, range, peak hold on / off, band readout under the mouse.
- Vectorscope: fixed scale (0 to -24 dBFS) or automatic gain, slow or fast.
- Peak meter channel order: ITU (L R C LFE Ls Rs) or film (L C R Ls Rs LFE).
- Live measurement log: "Log" button writes the readings to a CSV file every 100 ms, 1 s or
  10 s (Documents/LOUDNA/Logs).
- File export: printable HTML report (readings, limits, verdicts, overs / unders, loudness
  graph; no network resources) and the measurement every 100 ms as CSV.
- Saved standards: several user standards saved under a name, listed in the standard list,
  renamed, deleted, imported and exported as JSON.
- Media pool: several files analysed at the same time (1 to 8, Settings > General; 2 by
  default), Pause / Resume of the analyses, Analyse menu (selected file, failed or stopped
  files, every file, stop the running analyses), Clear asks for confirmation, file name
  tooltip with the full path.
- File export: analysis data as JSON (file, standard, readings, verdicts, overs / unders and,
  optionally, every 100 ms step), with stable English keys.
- Measurement log folder chosen in Settings (default Documents/LOUDNA/Logs).
- "Restore defaults" button in Settings (language, audio device, custom and saved standards
  are kept); the dialog reopens on the last tab used.

### Changed
- The product is named **LOUDNA** (application, plug-in, OBS filter `loudna-obs`, command-line
  analyser `loudna-analyze`, installer, settings folder, documentation).
- Logo and application icon: a minimalist radar ring with sweep and needle (resources/icons,
  regenerated by `make_icons.py`); shown in the title bar, the header, the notification area
  and the installer.
- Media pool: right-click menu (add, analyse, pause / resume, stop, show in folder, remove,
  clear).
- Notification-area icon and "keep running in the background" when the window is closed
  (Settings > General, application only, off by default).
- Export button with an icon, aligned with the file title; the stream list sits beside it.
- Footer target: caption and value centred as one block, separator on the centre line.
- Icon buttons centre their icon and text; correlation title and media pool summary centred.
- Live status in two lines (source, then format); "Stereo" / "Mono" translated.
- The decoding back end is no longer shown in the interface, the reports or the user guides
  (it stays in the third-party notices, as its licence requires).
- README files and user guides with screenshots.
- Window title bar drawn in the interface style (product mark, glass buttons); Windows snap
  layouts, Aero Snap and double-click to maximise are kept.
- Typography and colours formalised as design tokens (docs/DESIGN.md): open-source fonts
  embedded (Inter for text, Fira Code for numeric readouts, SIL OFL 1.1), one type
  scale, every colour named in the theme.
- List boxes show their text centred; buttons and lists use the same text size.
- Uninstaller offers to delete the settings and the generated files (unticked by default).
- Lists (standard, display, input, audio stream, settings) open in a scrollable panel with a
  visible scroll bar, section headings and keyboard support, sized for the window scale; the
  menu-style list only scrolled with the mouse wheel and grew too large when maximised.
- Standard names and references are shown in the interface language.
- Tooltips are measured with the same font and wrapping they are drawn with: no more cut
  text in a maximised window.
- Settings tabs drawn as glass buttons; the open tab is highlighted.
- Glass surfaces refined ("liquid glass"): light bending along the edges, specular line and
  soft caustic shadow on panels and controls, styled scroll bars.
- Long or non-Latin file names are cut with an ellipsis at full size (no squeezed text).
- One settings button (gear) holds every option; the extra options button of the
  standalone window is gone.
- Choosing a loopback input leaves ASIO / WASAPI exclusive mode (they silence other
  programs); the status bar reports when the captured output is silent.
- The input list applies the chosen item immediately (a list refresh could undo it).
  It opens again after every choice.
- File playback is heard by default (file mode has its own monitor switch; live
  monitoring still starts off).
- The FFmpeg status is no longer shown in the status bar.
- FFmpeg is no longer a user setting: the folder choice was removed from Settings and the
  copy installed with the application is always used.
- Meter scales: every tick, grid line, label, bar and marker uses the same position
  function and pixel row. Ticks were added to the true-peak scale of the bar view. The
  peak meter scale drops labels that would overlap and marks the limit of the standard.
  The radar ring labels sit on their rings, and the dial and the rings use the same band
  colours as the bars and the histogram. The momentary dial lights up to the tick nearest
  the value.

[Unreleased]: https://github.com/giutr909/LOUDNA/compare/v0.1.0...HEAD
[0.1.0]: https://github.com/giutr909/LOUDNA/releases/tag/v0.1.0
