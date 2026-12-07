# User guide

**English** · [Português](GUIA_DO_USUARIO.md) · [Español](GUIA_DEL_USUARIO.md)

LOUDNA measures loudness and true peak according to ITU-R BS.1770-5 and EBU R 128.
It runs as a standalone application and as a VST3 plug-in in audio workstations, video
editors and streaming software.

## 1. Installation

1. Run the installer and choose a language. The application uses the same language.
2. Read and accept the terms of use.
3. Choose the components: application, VST3 plug-in and command-line analyser.
4. Confirm the folders. The defaults are the program folder and the system's common VST3
   folder.

Video files and the common audio codecs are supported as installed: nothing else needs to be
installed.

**Uninstall:** in Windows Settings > Apps. After removing the program, the uninstaller asks
whether to delete as well (nothing is ticked):
- **settings, saved standards and diagnostic log** (`%APPDATA%\LOUDNA`);
- **generated files**: measurement logs and reports saved in the default folder
  (`Documents\LOUDNA`). If you chose another folder for the logs, only the
  `live-*.csv` files in it are deleted.

## 2. Main window

![Live mode: radar, readouts and true-peak meters](images/en/live.png)

| Area | Content |
|---|---|
| Top bar | **LIVE** / **FILE** modes (application only), main display, input (application, live mode), delivery standard, settings (gear: the only settings button, with every option) |
| Centre | View of the current mode |
| Bottom bar | Pause and Reset (live mode), audio status, standard target, monitor (speaker and volume) and verdict (Pass / Near limit / Fail) |

### Choosing a standard

![Delivery standard list, grouped by category, with a scroll bar](images/en/standards.png)

The list groups the presets by category: broadcast, streaming, streaming platforms
(audio: Spotify, Apple Music, Apple Podcasts, YouTube Music, Deezer, TIDAL, Amazon Music;
video: YouTube, Netflix, Prime Video, HBO Max, Vimeo), music and cinema. Hover over the list
to see where the values of the chosen preset come from (official specification or widely
reported level). The
standard defines the target, the tolerances and the true-peak limit, and these drive the
colours of the radar and the readouts. The values of each preset and their sources are in
[STANDARDS.md](STANDARDS.md).

**Custom** (last item of the list) is your own standard: set its target, tolerances and
optional limits (true peak, loudness range, short-term maximum and minimum, momentary
maximum) in **Settings > Custom standard**.

## 3. Live mode

Live mode measures the audio input in real time.

- **Application:** choose the input in the input list of the top bar. It shows every audio
  device found on the computer, grouped by driver type: on Windows, Windows Audio (WASAPI),
  DirectSound and ASIO. Every ASIO driver installed on the system appears (the driver of
  your audio interface, a generic ASIO driver, etc.): nothing else needs to be set up. The
  list is read again each time it is opened, so a device or driver installed or plugged in
  while the application runs appears too. OBS Studio sources that have the LOUDNA
  filter are listed as "OBS: name" (see section 7). Sample rate, buffer and output device
  are in *Settings → Audio device settings*.
- **Loopback (application, Windows):** the items "Loopback: ..." measure what an output
  device plays: a browser, a media player, a streaming or meeting app, or the whole system
  mix. No virtual cable is needed. "Loopback: default output" follows the default output
  device when you change it in Windows. When nothing is playing, silence is measured, so the
  measurement time keeps running; after 3 s of silence the status bar says so (check that the
  sound goes to the output you chose). An ASIO driver (ASIO4ALL included) or WASAPI exclusive
  mode takes the sound card away from Windows and silences other programs, so choosing a
  loopback input switches the application's own device back to shared Windows Audio.

- **Monitor (application):** the speaker button in the bottom bar sends the input to the
  output device so you can listen to it; the slider sets the volume. It is off when the
  application starts, to avoid feedback. (With a loopback input you already hear the output
  itself; leave the monitor off.)
- **Plug-in:** the input is the track or bus the plug-in is inserted on. The audio passes
  through unchanged.

### Main display

| History | Spectrum |
|---|---|
| ![History](images/en/history.png) | ![Spectrum](images/en/spectrum.png) |

The box beside the mode buttons chooses what the largest area of the window shows. The
choice is kept and is used in live and file mode.

| Display | Content |
|---|---|
| Radar | Short-term loudness on a circular history, momentary loudness on the outer dial |
| Loudness history | Short-term (bold) and momentary (thin) loudness over time, target, tolerance band and integrated loudness |
| Bar meters | Momentary, short-term and integrated loudness, loudness range and maximum true peak as bars |
| Loudness distribution | Share of time at each short-term loudness, loudness range (P10 to P95) and time within tolerance |
| Spectrum analyser | Real-time analyser in 31 (1/3 octave) or 10 (octave) bands from 20 Hz to 20 kHz, with slow / fast / impulse response, optional peak hold and manual or automatic scale (Settings > Analysers). Hover a band to read its frequency and level |
| Vectorscope | Stereo image: mono on the vertical axis, out-of-phase on the horizontal axis. Fixed scale (0 to -24 dBFS) or automatic gain, slow or fast |

The readouts, peak meters, correlation and stereo image stay visible with every display.

### Radar

- One revolution covers the time chosen in Settings, from 1 min to 24 h.
- The distance from the centre is the short-term loudness (3 s) relative to the target. The
  colours show the band:
  - blue: far below the target;
  - teal: below the target;
  - green: at the target;
  - yellow: above the target;
  - red: far above the target.
- Rings are 6 LU apart by default (6 rings below the target, 2 above it). **Settings >
  Meters > Radar: LU between rings** changes the spacing from 3 to 12 LU (3 LU zooms in on
  -18 to +6 LU).
- The outer ring shows momentary loudness (400 ms), with the target at 12 o'clock and
  +18 LU at 3 o'clock; choose **+9 LU** in Settings for a finer scale.
- Dashed rings: the short-term maximum (red) and minimum (blue) of the standard, when it
  defines them.
- **Peak** lamp: the true peak went over the alert level (the standard's limit by default,
  or a level of your choice) and stays lit for the hold time set in Settings.
- **Loud** lamp: momentary loudness went above the target by the amount set in Settings
  (8 LU by default).

### Readouts

The column shows six values, chosen and ordered in **Settings > Readouts**. Available:

| Readout | Meaning |
|---|---|
| Program loudness | Gated integrated loudness since the last reset |
| True-peak max | Highest inter-sample peak (dBTP), measured with oversampling |
| Loudness max (S or M) | Highest short-term or momentary value (choice in Settings > Meters) |
| Loudness range | LRA (EBU Tech 3342), in LU |
| Peak to loudness | True-peak max minus program loudness (PLR) |
| Short-term (3 s) | Current short-term value |
| Momentary (400 ms) | Current momentary value |
| Sliding loudness (10 s) | Loudness of the last 10 seconds |
| Downmix deviation | Loudness of the stereo downmix (multichannel) or mono downmix (stereo) minus the source, in LU |
| Gain to target | Gain that brings the program loudness to the target (dB) |
| Overs / unders | Times the short-term loudness rose above the standard's maximum / fell below its minimum |

Loudness values are shown in LUFS, LKFS (the same quantity, ITU naming) or LU relative to
the target (**Settings > Meters > Loudness unit**). The coloured marker beside a value shows
compliance with the selected standard. In file mode without a cursor, short-term, momentary
and sliding show their maxima and the downmix deviation is computed on the whole programme.
The file timeline shades the parts above (red) or below (blue) the short-term limits.

### Peak, correlation and stereo image meters

- **Peak meters:** one segmented bar per channel shows the true peak, with a peak hold (hold
  time in Settings > Meters). The channels follow the ITU order (L R C LFE Ls Rs) or the film
  order (L C R Ls Rs LFE), chosen in Settings > Analysers. The red line is the alert level (the standard's limit by
  default).
- **Correlation:** +1 means a mono signal, 0 a very wide signal, and negative values a phase
  problem. It is computed on the first two channels; surround layouts add an **Ls/Rs** row
  for the surround pair.
- **Stereo image:** the triangle leans towards the louder side. A tall triangle means a mono
  signal and a flat one a wide signal.

### Pause and Reset

- **Pause** stops measuring and keeps the results.
- **Reset** clears everything and starts again. Reset at the start of each programme.

**Log** records the readings in a CSV file while it is on (folder chosen in Settings > General;
by default Documents\LOUDNA\Logs):
one row every 100 ms, 1 s or 10 s (Settings > General) with time, momentary, short-term,
integrated, loudness range, true-peak max, sliding loudness, downmix deviation, overs and
unders. The tooltip of the button shows the file being written.

The bottom bar also counts **dropouts**, the buffer under/overruns reported by the device.
If the count grows, use a larger buffer.

## 4. File mode

File mode analyses audio and video files faster than real time.

1. Click **+** (Add) or drag files and folders onto the window.
2. Each file goes through these statuses:
   - **Pending**: it has just been added to the list;
   - **Analysing**: shown with a percentage;
   - **Analysed** or **Error**: the analysis has finished.
3. Select a file to see its details.

![File mode: media pool, radar, readouts and timeline](images/en/file.png)

List buttons:
- **Add**;
- **Remove** the selected file (or press Delete);
- **Analyse**: the selected file again, the files that failed or were stopped, or every
  file; it also stops the running analyses;
- **Pause / Resume**: the running analyses wait where they are and no new one starts;
- **Clear** the list (asks first).

**Right-click** a file (or the empty part of the list) for the same actions in a menu: add
files, analyse (the selected file, the failed or stopped files, every file), pause or
resume, stop the running analyses, show the file in its folder, remove it, clear the list.

Several files are analysed at the same time: 2 by default, from 1 to 8 in **Settings >
General > File mode: simultaneous analyses**. On a laptop or while recording, keep 1 or 2.
Hover a file to see its full path.

### File details

- **Header:** format, codec, channel layout, sample rate, duration and
  warnings.
- **Radar:** the whole file on one revolution, with the same readouts as in live mode.
- **Peak, correlation and stereo image:** stopped, the peak meters show the maximum true
  peak of each channel over the whole file; while the file plays, the peak meters,
  correlation and stereo image follow the audio being played (stereo).
- **Timeline:**
  - video files show frame thumbnails;
  - audio-only files show a note symbol and the file format;
  - the waveform, the short-term curve (yellow) and the momentary curve (blue) are drawn
    over the target's tolerance band;
  - the waveform and the curves appear while the file is being analysed; the part not
    analysed yet is shaded;
  - hover the timeline to see the time and the values at that point.

### Export

**Export...** (top right of the file details, analysed files) saves:

- a **report** (HTML): format, standard, every reading with its limit and verdict, overs /
  unders and the loudness graph. It opens in the browser; print it to PDF from there if
  needed. Nothing is loaded from the internet;
- the **measurement every 100 ms** (CSV): momentary, short-term, sliding loudness, true peak
  and downmix deviation, for spreadsheets or other tools;
- the **analysis data** (JSON): file, standard, readings, verdicts, overs / unders and, unless
  "summary only" is chosen, every 100 ms step. Keys are fixed English identifiers, numbers use
  a dot and `null` means "not available", so scripts and other programs can read it.

### Playback and cursor

- **Play / pause** plays the selected file; **Stop** goes back to the results of the whole
  file.
- Click or drag in the timeline to move the playback cursor to that moment. The main display
  and the readouts then show the file **up to the cursor** ("Readings at the cursor"), so you
  can see what the measurement looked like at that point; the last readout becomes the
  short-term loudness at the cursor.
- The speaker button and the slider beside the transport turn listening on and off and set
  the volume. In file mode listening is on by default; the volume is shared with live mode. Multichannel files are folded down to stereo for listening only; the
  measurement is not affected.
- The spectrum and the vectorscope need the audio itself, so they show the file while it
  plays.

### Supported formats

The application reads almost any audio or video container and codec, for example WAV/BWF,
AIFF, FLAC, MP3, AAC, Opus, AC-3, E-AC-3, MP4, MOV, MKV, MXF and TS.

When a file has several audio streams, the first one is measured. To measure another one,
pick it in the **Audio stream** box at the top right of the file details. On the command line,
use `--stream`.

### Layouts and immersive audio

- **Channel layouts:** mono, stereo, 5.1, 7.1, 7.1.4, 9.1.6 and other layouts up to 32
  channels. Each channel is weighted according to its position, as BS.1770 requires.
- **Object-capable codecs** (E-AC-3 JOC, TrueHD, AC-4): the decoded channel bed is measured
  and a warning is shown. The objects can only be rendered by a proprietary decoder.
- **ADM BWF** (Wave/BW64 with `axml` + `chna`): objects and direct-speaker beds are rendered
  to a loudspeaker layout with the open ITU-R BS.2127 renderer, then measured. The layout is
  chosen in **Settings > ADM files: render to**: 2.0, 5.1, 5.1.4, **7.1.4** (default), 9.1.4 or
  22.2. 9.1.6 is not offered because it is not one of the ITU-R BS.2051 layouts the renderer
  supports. The file details show "ADM rendered to ..." with the number of tracks. If the
  metadata cannot be rendered, the tracks are measured as channels and a warning says why.
  Diffuse sound is rendered without decorrelation filters (its energy is kept), which is what
  matters for loudness.

## 5. Settings

The settings window has six tabs; it opens on the last tab used. Changes apply at once to
every open window. **Restore defaults** (bottom left) puts every option back to its default
value; the language, the audio device, the custom standard and the saved standards are kept.

![Settings window, Meters tab](images/en/settings.png)

| Tab | Options |
|---|---|
| General | Language; audio device settings (application only); ADM rendering layout, with a **(?)** that explains ADM; measurement log interval and folder (Choose... / Default / Open); file mode: simultaneous analyses (1 to 8); notification-area icon and keep running in the background when the window is closed (application only); diagnostic log; licence and terms |
| Meters | Loudness unit (LUFS, LKFS, LU); radar time per revolution, LU between rings and momentary dial range (+9 / +18 LU); "Loud" lamp threshold; "Loudness max" readout (short-term or momentary); "Peak" lamp and peak meter mark (standard limit, a level from -12 to 0 dBTP, or off) and its hold time; peak meter hold time (off, 1 to 10 s, until reset); short-term limit lines |
| Readouts | The six values of the readout column, in order |
| Custom standard | Target, tolerances and optional limits of the **Custom** standard. **Saved standards**: keep several standards of your own (save the editor under a name, load, rename, delete); they appear in the standard list. Import and export as JSON files to share them |
| Downmix | Centre and surround gains of the stereo downmix (ITU-R BS.775: -3 dB) and the stereo to mono rule (-3 dB per channel or plain sum). Analyse files again after a change |
| Analysers | Spectrum: 31 or 10 bands, response (slow 1 s, fast 125 ms, impulse), top of the scale (manual or automatic), range, peak hold. Vectorscope: fixed scale or automatic gain. Peak meters: channel order (ITU or film) |

### Notification area and running in the background

In the application, **Settings > General** has two switches:

- **Icon in the notification area**: an icon next to the clock. Click it to show the window;
  right-click it for the menu (show LOUDNA, quit).
- **When the window is closed: keep running in the background**: closing the window only
  hides it. The live measurement, the measurement log and the file analyses go on. Show the
  window again from the icon, and choose **Quit** in its menu to end LOUDNA. This switch
  turns the icon on, because the icon is the way back to the window.

Both are off by default: closing the window ends the application.

## 6. Plug-in

- Insert the plug-in on the master bus or on the track you want to measure. It does not
  change the audio.
- The selected standard is saved with the project.
- **VST2** is not offered: its SDK is no longer licensed to new developers.
- **Follow transport** (footer): measure only while the host plays; the measurement pauses
  when it stops. **Reset on play**: a new measurement starts each time the host starts
  playing. Both are saved with the project, and the status bar shows the host transport.

## 7. OBS Studio

OBS Studio does not load VST2/VST3 meters as live sources for another program, so Loudness
Meter ships a native OBS filter (Windows, OBS 33 or later, 64-bit):

1. Install it with the installer (component **OBS Studio filter**), or copy
   `loudna-obs.dll` to
   `C:\ProgramData\obs-studio\plugins\loudna-obs\bin\64bit\`.
2. Restart OBS. On the audio source you want to measure (or on a source that carries the
   programme mix), open **Filters** and add **LOUDNA**. The filter does not change
   the audio.
3. In the LOUDNA application, in **LIVE** mode, pick **OBS: <source name>** in the
   input box next to the standard. Choose **Audio device** to go back to the sound card.

The status bar shows "OBS: <source> (receiving audio)" and counts dropouts. If OBS is closed
or the filter is removed, the meter waits and reconnects by name. The audio travels only
inside the computer, through shared memory; nothing is sent over the network. Up to eight
sources with the filter can be offered at the same time.

## 8. Command line

```text
loudna-analyze --standard ebu-r128 programme.wav
loudna-analyze --json --standard br-portaria-354 *.mxf
loudna-analyze --stream 1 movie.mkv
loudna-analyze --adm-layout 9+10+3 atmos_master_adm.wav
loudna-analyze --list-standards
```

`--adm-layout` takes 0+2+0, 0+5+0, 4+5+0, 4+7+0 (default), 4+9+0 or 9+10+3.

Exit codes: `0` measured and compliant, `1` not compliant, `2` could not be measured.

## 9. Log and troubleshooting

- **Log:** the technical log is in `%APPDATA%\LOUDNA\logs`. Files older than 30 days
  are deleted automatically. The log contains no personal data and no audio.
- **No signal:** check the input device and its active channels in the audio settings.
- **Dropouts:** increase the buffer size, or close other programs that use the same
  interface.
- **"Video and codec support is missing":** part of the installation is missing; reinstall the
  application.
- **Reporting a problem:** attach the log when you open an issue in the repository.

## 10. Privacy

The software does not collect, store or transmit any information about the user, and it
makes no network connections. Preferences and the log stay on your computer. See the
[terms of use](../legal/TERMS_OF_USE.en.md).
