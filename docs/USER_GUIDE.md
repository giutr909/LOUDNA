# User guide

**English** · [Português](GUIA_DO_USUARIO.md) · [Español](GUIA_DEL_USUARIO.md)

The complete LOUDNA manual: what each part of the window shows, what each option is for, and
the loudness concepts you need to understand the numbers.

## Contents

1. [What LOUDNA is](#1-what-loudna-is)
2. [Loudness concepts](#2-loudness-concepts)
3. [Installation and uninstallation](#3-installation-and-uninstallation)
4. [Getting started](#4-getting-started)
5. [The main window](#5-the-main-window)
6. [Delivery standards](#6-delivery-standards)
7. [Live mode](#7-live-mode)
8. [Main display](#8-main-display)
9. [Readout column](#9-readout-column)
10. [Peak meters, correlation and stereo image](#10-peak-meters-correlation-and-stereo-image)
11. [File mode](#11-file-mode)
12. [Settings](#12-settings)
13. [VST3 plug-in](#13-vst3-plug-in)
14. [OBS Studio](#14-obs-studio)
15. [Command line](#15-command-line)
16. [Recommended workflows](#16-recommended-workflows)
17. [Troubleshooting](#17-troubleshooting)
18. [Program files and folders](#18-program-files-and-folders)
19. [Privacy](#19-privacy)
20. [Glossary](#20-glossary)

---

## 1. What LOUDNA is

LOUDNA is a meter for **loudness**, the volume the ear perceives, and **true peak**, the real
peak of the signal. It follows ITU-R BS.1770-5 and EBU R 128. It tells you whether audio is at
the right level for where it will be delivered: a TV broadcaster, Spotify, YouTube, a podcast,
a cinema or a live stream.

It consists of three programs that measure in the same way:

| Part | What it is for |
|---|---|
| **Application** (standalone) | Measuring an audio interface, what the computer plays (loopback) or an OBS Studio source in real time, and analysing audio and video files |
| **VST3 plug-in** | Measuring inside a DAW, a video editor or streaming software, on the track or bus where it is inserted |
| **Command-line analyser** (`loudna-analyze`) | Checking many files at once, in scripts and automated quality control |

**Why measure loudness?** Broadcasters and platforms require a defined loudness level. Audio
above that level is rejected at delivery, or the platform turns it down automatically and the
extra loudness you aimed for in mastering is lost. Audio below it sounds quieter than
everything else. Ordinary peak meters (dBFS) do not show perceived volume, only the highest
signal level. Loudness does.

---

## 2. Loudness concepts

This section explains the terms that appear on screen. If you already know EBU R 128, skip to
[section 4](#4-getting-started).

### 2.1 Loudness, level and peak

- **Peak (dBFS):** the highest sample value of the signal. It shows whether the signal will
  clip, but not how loud it *sounds*. A dry kick drum and a compressed voice can have the same
  peak and very different perceived loudness.
- **Loudness:** a measure of *perceived* intensity. BS.1770 applies a filter that imitates the
  ear's sensitivity (**K-weighting**: it attenuates the low end and slightly lifts the high
  end), sums the energy of the channels and averages it over time.

### 2.2 Units: LUFS, LKFS, LU and dBTP

| Unit | Meaning |
|---|---|
| **LUFS** | *Loudness Units relative to Full Scale*. The EBU name. The closer to 0, the louder. European TV asks for -23 LUFS; music on streaming services sits around -14 LUFS |
| **LKFS** | *Loudness, K-weighted, relative to Full Scale*. The ITU and ATSC name. **It is exactly the same quantity as LUFS**: -24 LKFS = -24 LUFS |
| **LU** | *Loudness Unit*. A loudness difference. 1 LU equals 1 dB. In LOUDNA, the "LU" unit shows each value **relative to the target of the standard**: 0 LU is on target, +2 LU is 2 dB above |
| **dBTP** | *Decibels True Peak*. The true-peak level (see 2.5) relative to full scale |

### 2.3 The three time windows: momentary, short-term and integrated

Loudness is always an average over some interval. The EBU defines three:

| Measure | Window | What it is for |
|---|---|---|
| **Momentary (M)** | Last 400 ms, updated 10 times per second | Fast reaction: bursts of loudness, shouts, explosions. The outer dial of the radar and the "Loud" lamp follow it |
| **Short-term (S)** | Last 3 s, updated 10 times per second | The loudness "right now", as the ear perceives a phrase or a passage of music. The radar draws it, and standards with short-term limits check it |
| **Integrated (I)** | From the last **Reset** until now (or the whole file) | The loudness of the **whole programme**. This is the number delivery standards ask for. In LOUDNA it is shown as **Program loudness** |

LOUDNA also measures **sliding loudness (10 s)**, the average of the last 10 seconds, useful
for following a trend without the restlessness of short-term.

### 2.4 Gating: why silence does not lower the integrated value

If the integrated value were a plain average, pauses and silence would pull it down, and a
programme with many pauses would seem quieter than it sounds. BS.1770 therefore uses two
**gates**:

1. **Absolute gate (-70 LUFS):** blocks quieter than this (practically silence) are ignored.
2. **Relative gate (-10 LU):** after the first gate, blocks more than 10 LU below the average
   are also ignored.

The integrated value therefore represents the parts of the programme that are actually heard.

### 2.5 True peak and sample peak

Digital audio is stored as samples, but the analogue signal reconstructed between two samples
can exceed both of them. These **inter-sample peaks** do not show on an ordinary peak meter,
but they can distort in the digital-to-analogue converter or in MP3, AAC or Opus encoding.

**True peak** is measured with oversampling (at least 4 times at 48 kHz), which reveals those
peaks. That is why standards limit true peak to -1 dBTP, -2 dBTP or even -3 dBTP instead of
0 dBFS: the margin avoids distortion when the audio is converted or encoded with lossy codecs.

**Sample peak** (dBFS) is the highest sample value, without oversampling. It appears in the
output of the command line.

### 2.6 Loudness range (LRA)

**LRA** (*Loudness Range*, EBU Tech 3342) measures how much the loudness **varies** over the
programme, in LU. It takes the short-term values, discards silence (absolute gate -70 LUFS and
relative gate -20 LU) and computes the distance between the 10th and the 95th percentile. The
extremes are left out, so a single bang does not raise the LRA.

- **Low LRA (up to 5 LU):** very even audio. Typical of commercials, compressed radio and pop
  music mastered loud.
- **Medium LRA (5 to 15 LU):** most TV programmes and dynamic music.
- **High LRA (above 15 LU):** films, classical music. At home or on a phone, the listener may
  have to keep adjusting the volume.

Some standards limit the LRA. The Brazilian Portaria 354, for example, requires 15 LU or less.

### 2.7 PLR: peak-to-loudness ratio

**PLR** (*Peak to Loudness Ratio*) is the maximum true peak minus the integrated loudness. It
shows how much room the peaks have above the average loudness:

- **High PLR (above 15 dB):** dynamic audio, transients preserved.
- **Low PLR (below 8 dB):** heavily compressed or limited audio.

### 2.8 Delivery standards and normalisation

A **delivery standard** defines:

- the **target**: the expected integrated loudness (for example -23 LUFS);
- the **tolerance**: how far the integrated value may be above or below the target (for
  example ±0.5 LU);
- the **maximum true peak** (for example -1 dBTP);
- sometimes other limits: a maximum LRA and short-term or momentary maximums or minimums.

Streaming platforms apply **normalisation**: they measure the loudness of each track and turn
down the ones above their reference level. Some also turn up the ones below it. That is why
mastering above the reference does not make the music louder on the platform; it only takes
dynamics away from it.

### 2.9 Channel weighting and layouts

When summing channels, BS.1770-5 gives each channel a weight according to its position:

| Channel position | Weight |
|---|---|
| LFE (subwoofer) | Excluded from the measurement |
| Sides and surrounds (elevation below 30° and azimuth between 60° and 120°, such as Ls/Rs at ±110°) | 1.41 (about +1.5 dB) |
| Every other position (front L/C/R, rear surrounds at ±135°, height channels) | 1.0 |

LOUDNA applies these weights automatically in mono, stereo, 5.1, 7.1, 7.1.4, 9.1.6 and any
layout of up to 32 channels.

### 2.10 Downmix

Anyone who watches a 5.1 programme on a stereo set, or a stereo programme on a mono speaker,
hears a **downmix**: the channels summed into fewer channels. Depending on the mix, the downmix
can sound louder or quieter than the original. LOUDNA measures this difference as the
**downmix deviation** (see [section 12.5](#125-downmix-tab)).

### 2.11 Correlation and stereo image

- **Phase correlation:** compares the left channel with the right. +1 = both are the same
  (mono). 0 = unrelated (very wide stereo). Negative values = the channels cancel each other:
  in mono, parts of the sound disappear.
- **Stereo image:** shows which side the sound leans to and how wide it is.

### 2.12 Spectrum

The **spectrum analyser** splits the sound into frequency bands (from lows to highs) and shows
the level of each one. It helps to find too much low end, a lack of brightness or resonances.

### 2.13 ADM and immersive audio

Immersive mixes (such as Dolby Atmos mixes) can be **object-based**: sounds with a position in
space instead of fixed channels. **ADM** (*Audio Definition Model*, ITU-R BS.2076) describes
these objects inside a BWF/WAV file. Because objects have no fixed channels, they must first be
**rendered**, that is converted to a loudspeaker layout, before they are measured. LOUDNA does
this with the open ITU-R BS.2127 renderer (see [section 11.9](#119-layouts-and-immersive-audio)).

---

## 3. Installation and uninstallation

### Installing

1. Run the installer and choose a language. The application uses the same language (you can
   change it later in **Settings > General > Language**).
2. Read and accept the terms of use.
3. Choose the components:
   - **Application**: the standalone meter;
   - **VST3 plug-in**: installed in the system's common VST3 folder;
   - **Command-line analyser**: `loudna-analyze`;
   - **OBS Studio filter**: to measure OBS sources (see [section 14](#14-obs-studio)).
4. Confirm the folders. The defaults are the program folder and the system's common VST3
   folder.

Video files and the most common audio codecs work right after installation. Nothing else needs
to be installed.

**Systems:** Windows 10/11 64-bit. Linux (Debian/Ubuntu x64) and macOS are planned.

### Uninstalling

In **Windows Settings > Apps**. After removing the program, the uninstaller asks whether you
also want to delete (nothing is ticked):

- **settings, saved standards and diagnostic log** (`%APPDATA%\LOUDNA`);
- **generated files**: measurement logs and reports saved in the default folder
  (`Documents\LOUDNA`). If you chose another folder for the logs, only the `live-*.csv` files
  in that folder are deleted.

---

## 4. Getting started

### Measuring a finished song or video

1. Open LOUDNA and click **FILE** in the top bar.
2. Drag the file onto the window or click **+**.
3. Choose the standard in the list in the top bar (for example **Spotify** or **EBU R 128**).
4. When the status changes to **Analysed**, select the file and read the result in the bottom
   bar: **Pass**, **Near limit** or **Fail**.

### Measuring what the computer is playing

1. Click **LIVE**.
2. In the input list, choose **Loopback: default output**.
3. Play the audio (browser, player, DAW) and click **Reset** at the start of the passage you
   want to measure.

### Measuring an audio interface

1. Click **LIVE** and choose the interface in the input list.
2. In **Settings > General > Audio device settings...**, check the input channels, the sample
   rate and the buffer.
3. Click **Reset** at the start of the programme.

---

## 5. The main window

![Live mode: loudness radar, readouts and true-peak meters](images/en/live.png)

The window has three strips: the top bar, the central area and the bottom bar.

### 5.1 Top bar

From left to right:

| Control | What it does |
|---|---|
| **LIVE / FILE** | Switches between live mode (real-time measurement) and file mode (file analysis). Application only; the plug-in always measures live |
| **Main display** | Chooses what the largest area of the window shows: Radar, Loudness history, Bar meters, Loudness distribution, Spectrum analyser or Vectorscope ([section 8](#8-main-display)) |
| **Input** | Application only, live mode. Chooses the audio source: device, loopback or OBS source ([section 7.1](#71-choosing-the-input)) |
| **Standard** | The delivery standard used for the target, the limits and the compliance colours. Hover over it to see where its values come from ([section 6](#6-delivery-standards)) |
| **Gear** | Opens the settings window, with every option of the program ([section 12](#12-settings)) |

### 5.2 Central area

Shows the view of the current mode:

- **Live mode:** the main display, the readout column, the peak meters, the correlation and
  the stereo image.
- **File mode:** the file list (media pool) and the details of the selected file.

### 5.3 Bottom bar

| Item | What it shows or does |
|---|---|
| **Pause** | Live mode. Stops measuring without clearing the results. Click again to continue. Useful to skip a commercial break that is not part of the programme |
| **Reset** | Live mode. Clears every measurement (integrated, LRA, maximums, counters, history) and starts again. Use it at the start of each programme |
| **Log** | Live mode. Records the readings in a CSV file while it is on ([section 7.5](#75-measurement-log-csv)) |
| **Audio status** | What is arriving: "Waiting for audio", "receiving audio", "silence: nothing is playing on this output" (loopback) and, in the plug-in, the host transport ("playing" / "stopped") |
| **Dropouts** | How many times the audio buffer failed. If this number grows, increase the buffer ([section 17](#17-troubleshooting)) |
| **Target** | The target of the chosen standard, for example "Target -23 LUFS" |
| **Monitor** | Speaker button and volume: sends the audio to the output device so you can hear it ([section 7.4](#74-monitor)) |
| **Result** | **Pass** (green), **Near limit** (amber) or **Fail** (red). Appears only once an integrated loudness exists |
| **Follow transport / Reset on play** | Plug-in only ([section 13](#13-vst3-plug-in)) |

---

## 6. Delivery standards

![List of delivery standards, grouped by category, with a scroll bar](images/en/standards.png)

### 6.1 What the chosen standard is for

The standard defines:

- the **target** shown in the bottom bar and at the top of the radar (12 o'clock);
- the **tolerance band** (green) on the radar and the history;
- the **colours** of the readouts and the **result** in the bottom bar;
- the **true-peak limit** that lights the **Peak** lamp and is marked on the peak meters (by
  default);
- the **short-term limits** (dashed lines and the "Overs / unders" count), when the standard
  defines them;
- the reference used by the readouts in **LU** and by the **Gain to target** readout.

Changing the standard does not change the measurement, only the comparison. You can change it
at any time, even with a file already analysed, without analysing it again.

### 6.2 Presets

The list groups the presets by category. Hover over the list to see where the values of the
chosen preset come from: official specification or widely reported level.

| Standard | Target | Tolerance | Max true peak | Other limits |
|---|---|---|---|---|
| **Broadcast** | | | | |
| EBU R 128 | -23 LUFS | ±0.5 LU | -1 dBTP | |
| EBU R 128 (live) | -23 LUFS | ±1 LU | -1 dBTP | |
| EBU R 128 s1 (short form / ads) | -23 LUFS | ±0.5 LU | -1 dBTP | max short-term -18 LUFS |
| ATSC A/85 (USA) | -24 LKFS | ±2 dB | -2 dBTP | |
| Brasil - Portaria MC 354/2012 | -23 LKFS | ±2 LU | – | LRA ≤ 15 LU |
| Brasil - TV commercials (delivery) | -23 LUFS | +0 / -1 LU | -3 dBTP | LRA ≤ 8 LU |
| OP-59 (Australia) | -24 LKFS | ±1 LU | -2 dBTP | |
| ARIB TR-B32 (Japan) | -24 LKFS | ±1 LU | -1 dBTP | |
| **Streaming** | | | | |
| Streaming - music | -14 LUFS | ±1 LU | -1 dBTP | |
| Streaming - speech / podcast | -16 LUFS | ±1 LU | -1 dBTP | AES TD1004 |
| **Streaming platforms - audio** | | | | |
| Spotify | -14 LUFS | ±1 LU | -1 dBTP | official |
| Spotify (Loud) | -11 LUFS | ±1 LU | -2 dBTP | "Loud" setting of the app |
| Apple Music | -16 LUFS | ±1 LU | -1 dBTP | measured level |
| Apple Podcasts | -16 LKFS | ±1 LU | -1 dBTP | official |
| YouTube Music | -14 LUFS | ±1 LU | -1 dBTP | measured level |
| Deezer | -15 LUFS | ±1 LU | -1 dBTP | |
| TIDAL | -14 LUFS | ±1 LU | -1 dBTP | |
| Amazon Music | -14 LUFS | ±1 LU | -2 dBTP | |
| **Streaming platforms - video** | | | | |
| YouTube | -14 LUFS | ±1 LU | -1 dBTP | measured level |
| Netflix | -27 LKFS | ±2 LU | -2 dBTP | dialogue-gated (see below) |
| Prime Video | -24 LKFS | ±2 LU | -2 dBTP | follows ATSC A/85 |
| HBO Max | -24 LKFS | ±2 LU | -2 dBTP | official |
| Vimeo | -16 LUFS | ±1 LU | -1 dBTP | AES TD1004 reference |
| **Music** | | | | |
| Music - reference | -18 LUFS | ±2 LU | -1 dBTP | production of dynamic music |

**Note:**

- **Netflix** measures **dialogue-gated** loudness, that is only the speech passages. LOUDNA
  measures the whole programme, so a mix with loud music and effects reads higher here. Use the
  preset as a guide and confirm the dialogue level with a dialogue-gated tool before delivery.
- **The specification of each project always prevails.** Check the current revision of each
  standard before a contractual or regulatory delivery. The sources are in
  [STANDARDS.md](STANDARDS.md).

### 6.3 Compliance colours

Each readout limited by the standard gets a coloured marker:

| Colour | Result | Criterion |
|---|---|---|
| Green | **Pass** | Within the limit |
| Amber | **Near limit** | Less than 0.5 LU (or dB) from the limit |
| Red | **Fail** | Beyond the limit |

The **result** in the bottom bar combines every check of the standard and appears only once an
integrated loudness exists, which takes a few seconds of audio above the gate.

### 6.4 Custom standard

**Custom** (last item of the list) is your own standard, for specifications that are not in
the list. Its values are set in **Settings > Custom standard**
([section 12.4](#124-custom-standard-tab)). The standards you save under a name also appear in
the list.

---

## 7. Live mode

Measures the chosen audio input in real time. Use it for mixing, mastering, live broadcasts,
podcast recording or to check what the computer is playing.

### 7.1 Choosing the input

The input list (top bar) shows:

- **Audio devices:** every interface and sound card found, grouped by driver type. On
  Windows: Windows Audio (WASAPI), DirectSound and ASIO. Every installed ASIO driver appears
  (your interface's driver, a generic ASIO driver and so on), with no extra setup.
- **Loopback: ...:** what an output of the computer is playing ([section 7.2](#72-loopback)).
- **OBS: source name:** OBS Studio sources that have the LOUDNA filter
  ([section 14](#14-obs-studio)).

The list is read again each time it is opened: a device connected or a driver installed while
the program is open also appears.

The input channels, the sample rate, the buffer and the output device are in
**Settings > General > Audio device settings...**.

### 7.2 Loopback

The **Loopback: ...** items (application, Windows) measure what an output device is playing: a
browser, a media player, a streaming or meeting application, or the whole system mix. No
virtual cable is needed.

- **Loopback: default output** follows the Windows default output when you change it.
- When nothing is playing, silence is measured and the measurement time keeps running. After
  3 s of silence the status bar says so ("silence: nothing is playing on this output"): check
  that the sound goes to the chosen output.
- An ASIO driver (including ASIO4ALL) or WASAPI exclusive mode takes the sound card away from
  Windows and silences the other programs. That is why, when a loopback input is chosen,
  LOUDNA's own device goes back to shared Windows Audio.

**Typical uses:** checking the loudness of a song on Spotify or YouTube, measuring the audio of
a video call, measuring the output of a DAW without inserting a plug-in.

### 7.3 OBS sources

See [section 14](#14-obs-studio).

### 7.4 Monitor

The **speaker** button in the bottom bar sends the input to the output device so you can hear
it. The slider next to it sets the volume.

- It starts **off**, to avoid feedback when the input is a microphone.
- With a loopback input you already hear the output itself: leave the monitor off.
- The monitor volume does not affect the measurement.

### 7.5 Measurement log (CSV)

The **Log** button records the readings in a CSV file while it is on. Each row has: time,
momentary, short-term, integrated, loudness range, maximum true peak, sliding loudness,
downmix deviation, overs and unders.

- Interval between rows: 100 ms, 1 s (default) or 10 s, in **Settings > General**.
- Folder: `Documents\LOUDNA\Logs` by default; another can be chosen in **Settings > General**.
  The folder is created when the first log starts.
- The files are named `live-*.csv`. The button's tooltip shows the file being written.

**What it is for:** proving the level of a broadcast (evidence for the broadcaster or the
client), following hours of programming, or taking the data into a spreadsheet.

### 7.6 Pause and Reset

- **Pause** stops measuring and keeps the results. Use it to leave out a passage that is not
  part of the programme (a break, a rehearsal).
- **Reset** clears everything and starts again. **Reset at the start of each programme**,
  otherwise the integrated value mixes the current programme with whatever played before.

---

## 8. Main display

The **Main display** box (top bar) chooses what the largest area of the window shows:
**Radar**, **Loudness history**, **Bar meters**, **Loudness distribution**, **Spectrum
analyser** or **Vectorscope**. The choice is saved and applies to live mode and file mode. The
readout column, the peak meters, the correlation and the stereo image stay visible with every
display.

No display changes the measurement: they only show the same values in different ways. Choose
the one that answers your question:

| Question | Display |
|---|---|
| How did the programme behave over the last minutes or hours? | Radar |
| At exactly what moment did the loudness rise or fall? | Loudness history |
| What are the values right now, side by side? | Bar meters |
| Did the programme spend most of its time on target? How dynamic is it? | Loudness distribution |
| Is the balance between lows, mids and highs right? | Spectrum analyser |
| Is the stereo image too wide, too narrow or out of phase? | Vectorscope |

### 8.1 Loudness colours (shared by every display)

The radar, the bar meters, the distribution and the momentary dial paint each loudness level in
the same colour, according to its distance from the **target** of the standard. The band edges
depend on the **tolerance** of the chosen standard:

| Colour | Band (relative to the target) | Example with EBU R 128 (target -23, ±0.5 LU) |
|---|---|---|
| Blue | More than 24 LU below | below -47 LUFS |
| Teal | 24 to 12 LU below | -47 to -35 LUFS |
| Green | From 12 LU below up to the lower tolerance minus 2 LU | -35 to -25.5 LUFS |
| Light green (on target) | From the lower tolerance minus 2 LU up to the upper tolerance | -25.5 to -22.5 LUFS |
| Yellow | From the upper tolerance up to 6 LU above it | -22.5 to -16.5 LUFS |
| Red | More than 6 LU above the upper tolerance | above -16.5 LUFS |

In other words: **light green** is the good zone, **yellow** warns that it is loud and **red**
means it is much too loud. The darker greens and blue mark quiet passages, such as soft speech,
pauses and fades.

The **translucent green band** behind the history, the bar meters and the distribution is the
exact tolerance of the standard (in the example, -23.5 to -22.5 LUFS).

### 8.2 Radar

![Radar](images/en/live.png)

The radar shows the recent history of short-term loudness on a circle, like a radar screen, and
momentary loudness on a dial around it. It is the most used display in broadcasting because it
shows at a glance how the programme behaved and whether it is on target now.

#### Elements of the radar

| Element | What it means |
|---|---|
| **Pointer** (light line that turns) | The current position. It turns clockwise, like a clock, and makes one full revolution in the time chosen in **Radar: time per revolution** |
| **Coloured area** | **Short-term** loudness (3 s) over time. Each slice is a moment: the further from the centre, the louder. The slice is painted in colour layers from the centre up to the value, so the **colour of the outer edge** of each slice is the one that gives the level at that moment ([section 8.1](#81-loudness-colours-shared-by-every-display)) |
| **Gap ahead of the pointer** | The slice just ahead of the pointer is cleared. What is behind the pointer is recent; what lies beyond the gap is from the previous revolution and is gradually overwritten |
| **Centre hole** | The bottom of the scale: values at or below 6 rings under the target (-36 LU by default), such as silence, are hidden there |
| **Rings** | Fixed loudness levels, every **LU between rings** (6 LU by default). There are 6 below the target and 2 above. The **target** ring is lighter and thicker |
| **Numbers on the 12 o'clock spoke** | The value of the rings: target, -6, -12, -18 (by default), in the chosen unit. On small screens some numbers are left out so they do not overlap |
| **Outer edge of the area** | The top of the scale: 2 rings above the target (+12 LU by default). Values above it touch the edge |
| **Spokes** (lines from the centre outwards) | Divide the revolution into 12 parts, like the hours of a clock. With 5 min per revolution each spoke is 25 s; with 1 h, 5 min; with 24 h, 2 h |
| **Dashed rings** | Red: short-term maximum of the standard. Blue: minimum. They appear only if the standard defines them (for example EBU R 128 s1) and **Short-term limits on the graphs** is on |
| **Momentary dial** (ticks around the circle) | **Momentary** loudness (400 ms). See below |
| **Peak lamp** (top left corner) | Red when the true peak goes above the alert level. Stays lit for the **"Peak" lamp hold** time |
| **Loud lamp** (top right corner) | Red when the momentary loudness goes above the target by the **"Loud" lamp** amount (8 LU by default). Warns about shouts, explosions or over-loud jingles |
| **Preset** (bottom left corner) | The name of the standard in use. Live mode only; in file mode the file name is in the header of the details |
| **Unit and time** (bottom right corner) | The loudness unit in use (LUFS, LKFS or LU) and the **measurement time** since the last Reset. In file mode, the file duration or the time up to the cursor |

**How much time fits in a slice:** the radar has at most 720 slices per revolution. When each
slice covers more than 100 ms (in revolutions of 2 min or longer), it shows the **highest**
short-term value of that interval, so that no burst of loudness disappears. With 24 h per
revolution, each slice covers 2 minutes.

#### Momentary dial

The ticks around the circle form an arc meter, one tick per LU:

- **Start** at 6 o'clock, well below the target (twice the dial range below the target: -36 LU
  with +18 LU, -18 LU with +9 LU).
- **Target** at 12 o'clock.
- **+18 LU** (or **+9 LU**) at 3 o'clock, according to **Radar: momentary dial range**.
- **End** at 4 o'clock.
- The ticks light up from the start to the current momentary value, in the colours of
  [section 8.1](#81-loudness-colours-shared-by-every-display).
- A single **light grey tick** marks the **maximum momentary** loudness since the last Reset.
- The numbers around the dial appear every third of the range: every 6 LU with +18 LU, every
  3 LU with +9 LU.

**Why +9 LU:** for a programme kept close to the target (for example a TV news programme),
+9 LU spreads the scale and shows small variations. For music or very dynamic programmes,
+18 LU keeps the dial from sitting at its maximum all the time.

#### In file mode

- The whole file takes **one revolution**. During the analysis, the circle fills gradually.
- Without a cursor, the pointer stays at the end and the dial shows the **maximum momentary**
  loudness of the file.
- With a cursor, the radar shows the file only up to the cursor, and the dial shows the
  momentary loudness at that point.

#### Settings that affect the radar

| Setting | Effect on the radar |
|---|---|
| **Standard** (top bar) | Position of the target, colour band edges (tolerance), dashed rings and Peak lamp level (in "Standard limit" mode) |
| **Meters > Loudness unit** | Numbers on the rings and the dial, and the unit in the corner. In LU, the target shows as 0 |
| **Meters > Radar: time per revolution** | Time of one revolution: 1 min, 5 min, 15 min, 1 h, 4 h or 24 h. It also sets the window of the loudness history ([section 8.3](#83-loudness-history)) |
| **Meters > Radar: LU between rings** | Distance between the rings (3 to 12 LU) and, with it, the whole scale: from -6 to +2 rings around the target |
| **Meters > Radar: momentary dial range** | +9 or +18 LU at 3 o'clock |
| **Meters > "Loud" lamp** | How far the momentary loudness must go above the target to light the lamp |
| **Meters > "Peak" lamp and peak meter mark** | Level that lights the Peak lamp (standard limit, a fixed level, or off) |
| **Meters > "Peak" lamp hold** | How long the lamp stays lit |
| **Meters > Short-term limits on the graphs** | Shows or hides the dashed rings |
| **Reset** | Clears the radar, the dial maximum, the lamps and the time |

**Usage tip:** in a well-levelled programme, the coloured area forms an almost round ring, with
its light green edge close to the target ring. Yellow or red spikes show loud passages; "bites"
towards the centre show quiet passages or pauses.

### 8.3 Loudness history

![Loudness history](images/en/history.png)

A line graph: time on the horizontal axis and loudness on the vertical axis.

#### Elements of the history

| Element | What it means |
|---|---|
| **Thick yellow line** | **Short-term** loudness (3 s). The main curve |
| **Thin light blue line** | **Momentary** loudness (400 ms). Busier, it shows fast bursts of loudness |
| **Dashed white line** | The current **integrated** loudness. Shows whether the programme as a whole is on target |
| **Translucent green band** | The tolerance of the standard around the target |
| **Dashed red and blue lines** | Short-term maximum and minimum of the standard, when it defines them |
| **Left scale** | From 36 LU below to 12 LU above the target, with a number every 6 LU in the chosen unit. The target line is lighter |
| **Legend** (top right) | Identifies the three lines. It disappears when the window is too narrow |
| **Time ruler** (bottom) | In live mode: the newest value is on the right, marked **now**, and the other marks show how long ago (for example -2:30). In file mode: from 0:00 to the duration |
| **Vertical blue line** | File mode only: the cursor. The part after it is darkened |

**Details:**

- Values below the scale (silence) are not drawn: the line is broken.
- When there are more points than pixels (long windows), each pixel column shows the
  **highest** value of that interval, so that no burst disappears.
- In live mode the graph scrolls to the left and starts filling from the right after a Reset.
- In file mode the integrated line shows the integrated value **up to the cursor**, if there is
  one.

#### Settings that affect the history

| Setting | Effect |
|---|---|
| **Standard** | Position of the target, tolerance band and limit lines |
| **Meters > Loudness unit** | Numbers on the scale |
| **Meters > Radar: time per revolution** | **How much time the graph shows in live mode**: 1 min, 5 min, 15 min, 1 h, 4 h or 24 h. The name mentions the radar, but the option applies to both displays |
| **Meters > Short-term limits on the graphs** | Shows or hides the dashed lines |
| **Reset** | Clears the graph |

### 8.4 Bar meters

Vertical bar meters, in the traditional format of audio consoles.

#### Elements of the bar meters

| Element | What it means |
|---|---|
| **Momentary bar** | Momentary loudness (400 ms) |
| **Short-term bar** | Short-term loudness (3 s) |
| **Integrated bar** | Integrated loudness since Reset. The **LRA** in LU also appears under it |
| **Colours inside the bars** | The colours of [section 8.1](#81-loudness-colours-shared-by-every-display), stacked from the bottom up to the value |
| **White line at the top of the bar** | The exact value |
| **Number under the bar** | The value in the chosen unit |
| **Left scale** | The same as the history: from 36 LU below to 12 LU above the target, every 6 LU |
| **Translucent green band** | The tolerance of the standard |
| **True peak (dBTP) bar** (on the right) | The **maximum true peak** since Reset, on its own scale from -30 to +3 dBTP. The part above the true-peak limit of the standard is red |
| **Red tick on the true-peak bar** | The true-peak limit of the standard (-1 dBTP when the standard does not define one) |
| **True-peak number** | Turns red when it goes above the limit |

**In file mode:** without a cursor, the Momentary and Short-term bars show the file's
**maximums** and the Integrated bar the value of the whole file. With a cursor, they show the
values at that point.

#### Settings that affect the bar meters

| Setting | Effect |
|---|---|
| **Standard** | Target, tolerance band, colours and limit of the true-peak bar. The true-peak bar always uses the limit of the standard, even if the Peak lamp is set to another level |
| **Meters > Loudness unit** | Numbers on the scale and the values |
| **Reset** | Clears the integrated value, the LRA and the maximum true peak |

### 8.5 Loudness distribution

A sideways histogram: loudness on the vertical axis (the same scale as the history) and, on the
horizontal axis, how much time the programme spent at each level.

#### Elements of the distribution

| Element | What it means |
|---|---|
| **Horizontal bars** | Each bar is a 1 LU band of short-term loudness. Its length is the time spent at that level, relative to the most frequent level: the longest bar is the level where the programme stayed most |
| **Bar colours** | The colours of [section 8.1](#81-loudness-colours-shared-by-every-display) |
| **Translucent green band** | The tolerance of the standard |
| **Blue band labelled "LRA"** | The loudness range: from the 10th to the 95th percentile of the short-term values, after the -20 LU relative gate, as in EBU Tech 3342 |
| **Dashed red and blue lines** | Short-term maximum and minimum of the standard, when it defines them |
| **"Within tolerance: X %"** (title, on the right) | The percentage of time the short-term loudness was inside the tolerance band of the standard |
| **"LRA y LU"** (title, on the right) | The official loudness range value, the same as the "Loudness range" readout |

**Where the data comes from:** in live mode, one short-term value is counted every 100 ms since
the last Reset. In file mode, every value from the first complete 3 s window counts, or only up
to the cursor if there is one. While there is no data, "Waiting for audio" appears.

**How to read it:**

- **Bars concentrated inside the green band** and a high percentage: the programme was on target
  most of the time.
- **Narrow distribution** (low LRA): even, heavily compressed audio.
- **Wide distribution or two peaks**: very different loud and quiet parts, for example loud
  music and quiet speech. The integrated value may still be on target, but the listener will
  keep adjusting the volume.

#### Settings that affect the distribution

| Setting | Effect |
|---|---|
| **Standard** | Target, colours, tolerance band and, therefore, the "within tolerance" percentage; limit lines |
| **Meters > Loudness unit** | Numbers on the scale |
| **Meters > Short-term limits on the graphs** | Shows or hides the dashed lines |
| **Reset** | Starts counting again |

### 8.6 Spectrum analyser

![Spectrum analyser](images/en/spectrum.png)

Shows the level of each frequency band, from lows (on the left) to highs (on the right), from
20 Hz to 20 kHz.

#### Elements of the spectrum

| Element | What it means |
|---|---|
| **Title** | "Spectrum (1/3 octave)" with 31 bands or "Spectrum (octave)" with 10 bands |
| **Bars** | The level of each band, in dB. **0 dB** equals a full-scale sine wave inside that band |
| **Bar colour** | Depends on the absolute level: teal at low levels (around -84 dB), green in the middle, amber near the top and red at 0 dB |
| **White line above the bar** | **Peak hold**: the highest recent level of the band. It stays still for 1.5 s and then falls |
| **Left scale** | Level in dB, every 6 dB (every 12 dB with an 84 or 96 dB range) |
| **Frequency ruler** (bottom) | 31 Hz, 63 Hz, 125 Hz, 250 Hz, 500 Hz, 1 kHz, 2 kHz, 4 kHz, 8 kHz and 16 kHz |
| **Highlighted band and text in the title** | When you hover over a band, it is highlighted and the title shows its centre frequency, level and held value. For example: "125 Hz   -18.4 dB   (hold -12.0 dB)" |
| **Message in the centre** | Appears when no audio has arrived for more than 0.6 s. In file mode: "Press play to see the spectrum of the file" |

**What goes into the spectrum:** the average of the first two channels, (L + R) / 2. The
spectrum does not use K-weighting: it shows the signal level in each band, not loudness.

**How to read it:**

- Music and speech usually have more energy in the lows and mids, falling gently in the highs.
- A band far above its neighbours may point to a resonance or too much equalisation.
- A lot of energy below 40 Hz is often low-frequency noise (wind, vibration, hum) that uses up
  headroom without being heard on small speakers.

#### Settings that affect the spectrum

All in **Settings > Analysers**:

| Setting | Effect |
|---|---|
| **Spectrum: bands** | 31 bands (1/3 octave, more detail) or 10 bands (octave, overview). Each octave band sums the three third-octave bands around it |
| **Spectrum: response** | Speed of the bars. **Slow (1 s)**: average tonal balance, good for comparing mixes. **Fast (125 ms)**: follows the music. **Impulse** (35 ms rise, 1.5 s fall): catches transients such as beats and consonants |
| **Spectrum: top of the scale** | The level at the top of the graph. Manual: 0 to -24 dB. **Auto**: follows the highest band, rounded up in 6 dB steps (between -48 and 0 dB); it rises at once and falls slowly |
| **Spectrum: range** | How many dB the graph shows below the top: 48, 60, 72, 84 or 96 dB. Smaller ranges magnify small differences |
| **Spectrum: peak hold** | Shows or hides the white peak lines |

### 8.7 Vectorscope

Shows the stereo image as a cloud of points. Each point is a recent sample of the left/right
pair.

#### Elements of the vectorscope

| Element | What it means |
|---|---|
| **Outer circle** | The edge of the scale. With the fixed scale, it is the chosen level (0 dBFS by default) |
| **Inner circle** | Half the amplitude of the outer circle (-6 dB) |
| **Vertical axis "M"** (Mid) | **Mono** signal: left equal to right. A mono signal becomes a vertical line |
| **Horizontal axis "+S / -S"** (Side) | **Out-of-phase** signal: left opposite to right. Points spread horizontally mean content that cancels out in mono |
| **"L" diagonal** (upper left) | Signal **in the left channel only** |
| **"R" diagonal** (upper right) | Signal **in the right channel only** |
| **Cloud of points** | The current sound. Points beyond the circle are pinned to the edge |
| **Text in the bottom right corner** | With the fixed scale, the level at the edge (for example "0 dBFS"). With auto gain, the gain applied now (for example "Auto +12 dB") |
| **Message in the centre** | Appears when no audio arrives. In file mode: "Press play to see the stereo image of the file" |

**How to read the shapes:**

| Shape of the cloud | Meaning |
|---|---|
| Vertical line | Mono |
| Vertical ellipse | Narrow stereo, with a lot of shared content |
| Round cloud | Wide stereo, channels with little in common |
| Cloud leaning towards L or R | The mix leans to one side |
| Cloud lying horizontally | Phase problem: in mono, parts of the sound disappear. Check the correlation |

The vectorscope uses the first two channels.

#### Settings that affect the vectorscope

| Setting | Effect |
|---|---|
| **Analysers > Vectorscope: scale** | **Fixed scale**: the edge of the circle is a level from 0 to -24 dBFS, in 6 dB steps; the size of the cloud shows the real level. **Auto gain (slow or fast)**: enlarges quiet programmes (up to about +30 dB) so the cloud always fills the scope; fast reacts within a fraction of a second, slow within a few seconds |

---

## 9. Readout column

The column next to the main display shows **six values**, chosen and ordered in
**Settings > Readouts** ([section 12.3](#123-readouts-tab)).

### 9.1 Available readouts

| Readout | What it shows | What it is for |
|---|---|---|
| **Program loudness** | Gated integrated loudness since the last Reset (or of the whole file) | The main number of the delivery. This is what has to be on target |
| **True-peak max** | Highest real peak, with oversampling (dBTP) | Checking that the peak limit of the standard was respected |
| **Loudness max (S)** or **(M)** | Highest short-term or momentary value since Reset. Which of the two is chosen in **Settings > Meters** | Standards for commercials (such as EBU R 128 s1) limit the maximum short-term loudness |
| **Loudness range** | LRA (EBU Tech 3342), in LU | Knowing whether the programme is too dynamic for the delivery medium |
| **Peak to loudness (PLR)** | True-peak max minus program loudness | Judging compression and dynamics |
| **Short-term (3 s)** | Current short-term value | Following the loudness in real time while mixing |
| **Momentary (400 ms)** | Current momentary value | Seeing fast bursts of loudness |
| **Sliding loudness (10 s)** | Loudness of the last 10 seconds | Recent trend, steadier than short-term |
| **Downmix deviation** | Loudness of the stereo downmix (multichannel source) or mono downmix (stereo source) minus the source, in LU | Predicting whether the programme will sound louder or quieter on stereo or mono equipment |
| **Gain to target** | How many dB to apply to bring the program loudness to the target | Correcting the level of a file: apply this gain and measure again |
| **Overs / unders** | How many times the short-term loudness rose above the maximum of the standard or fell below its minimum. Shows "-" on the side whose limit the standard does not define | Counting violations in standards that limit short-term loudness |

**Default:** Program loudness, True-peak max, Loudness max, Loudness range, PLR, Short-term.

### 9.2 Unit and colours

- Loudness values are shown in **LUFS**, **LKFS** or **LU relative to the target**, according
  to **Settings > Meters > Loudness unit**.
- The **coloured marker** next to a value shows compliance with the chosen standard
  ([section 6.3](#63-compliance-colours)).
- A dash (—) means the value does not exist yet, for example the integrated value in the first
  seconds or before the audio goes above the gate.

### 9.3 In file mode

- **Without a cursor (readings of the whole file):** short-term, momentary and sliding show
  their **maximums** in the file, and the downmix deviation is computed over the whole
  programme.
- **With a cursor (readings at the cursor):** the values show the file from the start up to
  the cursor, and the last readout becomes the **short-term at the cursor**
  ([section 11.6](#116-playback-and-cursor)).

---

## 10. Peak meters, correlation and stereo image

They are always visible to the right of the main display, in every mode.

### 10.1 Peak meters

One segmented vertical bar per channel, showing the **true peak** of each channel.

#### Elements of the peak meters

| Element | What it means |
|---|---|
| **"dBTP"** (top of the scale) | The unit: decibels true peak |
| **Channel name** (above each bar) | L, R, C, LFE, Ls, Rs and so on, according to the layout |
| **Number above each bar** | The **maximum true peak** of that channel since the last Reset (in file mode, of the whole file). It turns red if it went above the alert level |
| **Bar** | The current true peak of the channel. It rises at once and falls at 20 dB per second |
| **Red part of the bar** | The part above the alert level |
| **Hold mark** (light line above the bar) | The highest recent value, held for the hold time. It turns red if it is above the alert level |
| **Horizontal red line** | The alert level |
| **Scale** | From +3 to -60 dBTP. It is not linear: +3 to -30 dBTP takes 78 % of the height, to give detail where it matters; -30 to -60 dBTP is compressed into the bottom 22 %. 0 dBTP and the alert level always have a mark; the other marks appear when there is room |

**Alert level:** the same level as the Peak lamp: the true-peak limit of the standard (default),
a level of your choice, or off. When the option is off, or when the standard defines no
true-peak limit (such as Portaria 354), the meters use -1 dBTP as the reference for the line
and the red colour.

**In file mode:** when stopped, each bar shows the maximum true peak of the channel over the
whole file; during playback, it follows the audio being played.

#### Settings that affect the peak meters

| Setting | Effect |
|---|---|
| **Standard** | The alert level, in "Standard limit" mode |
| **Meters > "Peak" lamp and peak meter mark** | **Standard limit**, **Level** (-12 to 0 dBTP) or **Off** |
| **Meters > Peak meters: hold time** | **Off**: the hold mark follows the bar. **1 to 10 s**: the mark stays still for that time and then falls. **Until reset**: the mark only goes back with Reset, showing the highest peak since the start |
| **Analysers > Peak meters: channel order** | **ITU** (L R C LFE Ls Rs) or **Film** (L C R Ls Rs LFE). Only changes the order of the bars on screen |
| **Reset** | Clears bars, hold marks and maximums |

### 10.2 Correlation

A horizontal bar of 21 segments, from **-1** (left) to **+1** (right), with the centre (**0**)
always marked in white.

| Element | What it means |
|---|---|
| **Segments lit in cyan** | Positive correlation: from the centre to the value, towards the right |
| **Segments lit in orange** | Negative correlation: from the centre to the value, towards the left. A sign of a phase problem |
| **"L/R" row** | Correlation between the first two channels (left and right) |
| **"Ls/Rs" row** | Surround layouts only: correlation between the surrounds |

The value is smoothed so it does not flicker. Reading the values:

| Value | Meaning |
|---|---|
| **+1** | Left and right identical: mono signal |
| **Between 0 and +1** | Normal stereo. Most mixes sit between +0.3 and +0.9 |
| **Near 0** | Very wide stereo, little in common between the channels |
| **Negative** | Phase inversion: in mono, parts of the sound cancel out. Check cables, microphones and stereo effects |

The correlation has no settings.

### 10.3 Stereo image (Mid/Side)

A half circle with a base line and the labels **Left** and **Right**. Inside it, a triangle
shows the balance and the width of the sound:

| Element | What it means |
|---|---|
| **Lean of the triangle's tip** | Which side the sound leans to. Tip in the centre: balanced. Tip to the left or right: that side is louder |
| **Height of the triangle** | The share of mono (Mid) content. Tall triangle: nearly mono signal |
| **Width of the base** | The stereo width. Wide base and low triangle: very wide signal |

The triangle disappears when there is no valid signal. It helps you notice a mix that leans to
one side or has become too narrow. The stereo image has no settings.

---

## 11. File mode

Analyses audio and video files faster than real time, without playing them. Use it for quality
control of masters, episodes, commercials and deliveries.

![File mode: media pool, radar, readouts and timeline](images/en/file.png)

### 11.1 Adding files

- Click **+** (Add) or **drag files and folders** onto the window. A folder brings in all its
  files, including those in its subfolders.
- Hover over a file to see its full path.

### 11.2 File status

| Status | Meaning |
|---|---|
| **Pending** | In the queue, waiting its turn |
| **Analysing** (with percentage) | Being analysed |
| **Analysed** | Finished; select it to see the details |
| **Cancelled** | You stopped the analysis |
| **Error** | The file could not be read. Hover over it to see why (unsupported format, damaged file, no audio) |

### 11.3 List buttons

| Button | What it does |
|---|---|
| **Add** (+) | Opens the window to choose files |
| **Remove** | Takes the selected file off the list (or the **Delete** key). The file on disk is not deleted |
| **Analyse** | A menu: analyse the selected file again, analyse the files that failed or were stopped, or analyse all of them. It also stops the running analyses |
| **Pause / Resume** | Running analyses wait where they are and no new one starts. Useful to free the processor for a moment |
| **Clear** | Removes every file from the list (asks for confirmation; running analyses stop) |

**Right-click** a file (or the empty part of the list) for the same actions in a menu: add
files, analyse (the selected one, the ones that failed or were stopped, all), pause or resume,
stop the running analyses, **show in folder**, remove and clear the list.

### 11.4 Simultaneous analyses

Several files are analysed at the same time: 2 by default, 1 to 8 in
**Settings > General > File mode: simultaneous analyses**. More analyses finish a long list
sooner but use more processor, memory and disk. On a laptop or while recording, keep 1 or 2.

### 11.5 File details

When you select an analysed file, the area on the right shows:

- **Header:** format (container), codec, channel layout, sample rate, duration and warnings.
  For example: damaged file, codec with immersive objects, ADM rendered, or "Only the first 32
  channels are measured".
- **Audio stream:** only for files with several audio tracks
  ([section 11.8](#118-formats-and-audio-streams)).
- **Export...:** saves reports ([section 11.7](#117-export)).
- **Main display:** the radar shows the whole file in one revolution. The other displays are
  also available.
- **Readout column:** the same as in live mode, titled "Readings of the whole file" or
  "Readings at the cursor".
- **Peak meters, correlation and stereo image**
  ([section 10](#10-peak-meters-correlation-and-stereo-image)).
- **Timeline:**
  - for videos, frame thumbnails; for audio-only files, a quaver and the format;
  - the waveform;
  - the short-term (yellow) and momentary (blue) curves;
  - the tolerance band of the target;
  - the passages **above** (red) or **below** (blue) the short-term limits of the standard;
  - while the file is analysed, the waveform and the curves appear gradually and the part not
    yet analysed is shaded;
  - hovering shows the time and the values at that point.

### 11.6 Playback and cursor

- **Play / pause** plays the selected file.
- **Stop** goes back to the results of the whole file.
- **Click or drag on the timeline** to move the cursor to that moment. The main display and
  the readouts then show the file **up to the cursor** ("Readings at the cursor"). You see how
  the measurement stood at that point, as if you had measured live up to there. The last
  readout becomes the short-term at the cursor.
- The **speaker** and the slider next to the playback buttons turn listening on and off and set
  the volume. In file mode listening starts on; the volume is the same as in live mode.
- Multichannel files are converted to stereo **for listening only**; the measurement does not
  change.
- The spectrum and the vectorscope need the audio itself, so they show the file only during
  playback. The peak meters, the correlation and the stereo image follow the audio being
  played.

### 11.7 Export

**Export...** (top right of the details, analysed files only) saves:

| Format | Content | What it is for |
|---|---|---|
| **Report (HTML)** | File format, standard, each readout with its limit and verdict, overs / unders and the loudness graph | Sending to the client or the broadcaster, or attaching to the delivery. It opens in the browser; print it to PDF from there if needed. Nothing is loaded from the internet |
| **Measurement every 100 ms (CSV)** | Momentary, short-term, sliding, true peak and downmix deviation every 100 ms | Spreadsheets, your own graphs, other tools |
| **Analysis data (JSON)** | File, standard, readings, verdicts, overs / unders and every 100 ms step | Scripts, media asset management systems, automation |
| **Analysis data, summary only (JSON)** | The same, without the 100 ms steps | When only the result matters |

In the JSON, the keys are fixed English identifiers, numbers use a decimal point and `null`
means "not available", so scripts and other programs can read it.

Reports go to `Documents\LOUDNA` by default.

### 11.8 Formats and audio streams

The program reads practically any audio or video container and codec, for example WAV/BWF,
AIFF, FLAC, MP3, AAC, Opus, AC-3, E-AC-3, MP4, MOV, MKV, MXF and TS.

If the file has **several audio tracks** (for example an MXF with versions in several
languages, or an MKV with dubbing), the first one is measured. To measure another, choose it
in the **Audio stream** box at the top right of the details. On the command line, use
`--stream`.

### 11.9 Layouts and immersive audio

- **Layouts:** mono, stereo, 5.1, 7.1, 7.1.4, 9.1.6 and others up to 32 channels. The weight of
  each channel follows its position, as BS.1770 requires
  ([section 2.9](#29-channel-weighting-and-layouts)). In files with more than 32 channels, only
  the first 32 are measured, and a warning appears.
- **Codecs with objects** (E-AC-3 JOC, TrueHD, AC-4): the decoded channel bed is measured, and
  the program shows a warning, because the objects can only be rendered by a proprietary
  decoder.
- **ADM BWF** (Wave/BW64 with `axml` and `chna` chunks): objects and fixed-channel beds are
  rendered to a loudspeaker layout with the open ITU-R BS.2127 renderer and then measured.
  - The layout is chosen in **Settings > General > ADM files: render to**: 2.0, 5.1, 5.1.4,
    **7.1.4** (default), 9.1.4 or 22.2. Choose the layout of your delivery. 9.1.6 is not
    offered because it is not one of the ITU-R BS.2051 layouts the renderer accepts.
  - The file details show "ADM rendered to ..." with the number of object and direct-speaker
    tracks.
  - If the metadata cannot be rendered, the tracks are measured as channels and a warning
    explains why.
  - Diffuse sound is rendered without decorrelation filters. The energy is kept, which is what
    matters for loudness.
  - Ordinary channel-based files are not affected by this option.

---

## 12. Settings

Open them with the **gear** in the top bar. The window has six tabs and opens on the last tab
used. Changes apply **immediately** to every open window, including the plug-ins on the same
computer.

**Restore defaults** (bottom left) puts every option back to its default value. The language,
the audio device, the custom standard and the saved standards are kept.

![Settings window, Meters tab](images/en/settings.png)

### 12.1 General tab

| Option | Values (default in **bold**) | What it is for |
|---|---|---|
| **Language** | English, Português (Brasil), Español (España) (default: the language chosen in the installer) | Interface language |
| **Audio input and output (live mode)** | **Audio device settings...** button | Chooses interface, driver (WASAPI, ASIO...), active channels, sample rate and buffer size. Includes virtual and loopback devices. Application only; in the plug-in the audio comes from the host track |
| **ADM files: render to** | 2.0, 5.1, 5.1.4, **7.1.4**, 9.1.4, 22.2 | Layout used to render ADM files before measurement ([section 11.9](#119-layouts-and-immersive-audio)). The **(?)** explains what ADM is |
| **Measurement log: one row every** | 100 ms, **1 s**, 10 s | Interval between the rows of the CSV written by the Log button |
| **Measurement log folder** | **Choose...** / **Default** / **Open** | Where the Log button saves its CSV files. Default: `Documents\LOUDNA\Logs` |
| **File mode: simultaneous analyses** | 1 to 8 (**2**) | How many files are analysed at the same time |
| **Icon in the notification area** | Show (**off**) | Icon next to the clock. Application only ([section 12.7](#127-notification-area-and-background)) |
| **When the window is closed** | Keep running in the background (**off**) | Closing the window only hides it and the measurement goes on. Application only |
| **Diagnostic log** | **Open log folder** button | Opens the technical log folder, to attach to a problem report |
| **Licence and terms** | Button | Shows the licence (GNU AGPL v3 or later) and the terms of use |

### 12.2 Meters tab

| Option | Values (default in **bold**) | What it is for |
|---|---|---|
| **Loudness unit** | **LUFS**, LKFS, LU (relative to the target) | LUFS and LKFS are the same measurement under different names (EBU and ITU/ATSC). Use the name your standard uses. **LU** shows everything relative to the target: 0 LU = on target, handy to see at once how far off you are |
| **Radar: time per revolution** | 1 min, **5 min**, 15 min, 1 h, 4 h, 24 h | How much time one revolution of the radar covers and how much time the loudness history shows in live mode. Short for mixing a song; long for following a whole day of programming |
| **Radar: LU between rings** | 3 to 12 LU (**6 LU**) | Radar scale. 6 LU covers -36 to +12 LU; 3 LU zooms in on -18 to +6 LU |
| **Radar: momentary dial range** | +9 LU, **+18 LU** | Level at 3 o'clock on the outer dial. +9 LU spreads the scale for programmes kept close to the target |
| **"Loud" lamp: momentary above target by** | 2 to 15 LU (**8 LU**) | How far the momentary loudness has to go above the target for the Loud lamp to light |
| **"Loudness max" readout** | **Short-term (S)**, Momentary (M) | Which maximum the "Loudness max" readout shows. Use S for EBU R 128 s1 and M when the standard limits momentary loudness |
| **"Peak" lamp and peak meter mark** | **Standard limit**, Level (-12 to 0 dBTP; default -1), Off | True-peak level that lights the Peak lamp and appears as a red line on the meters |
| **"Peak" lamp hold** | While over, 1, **2**, 5, 10 s, Until reset | How long the lamp stays lit after the last peak above the level. "Until reset" makes sure you miss no warning |
| **Peak meters: hold time** | Off, 1, **2**, 3, 5, 10 s, Until reset | How long the peak mark of each channel stays still |
| **Short-term limits on the graphs** | Show (**on**) | Dashed lines at the short-term maximum and minimum of the standard, and passages marked on the timeline |

### 12.3 Readouts tab

| Option | What it is for |
|---|---|
| **Readout 1** to **Readout 6** | Which value appears in each position of the readout column, from top to bottom, in live and file mode. Each position can show any readout from [section 9.1](#91-available-readouts) or stay empty |
| **Restore the default readouts** | Goes back to: Program loudness, True-peak max, Loudness max, Loudness range, PLR, Short-term |

This tab **does not change the measurement**: LOUDNA computes every value all the time. It only
chooses which six are on screen.

**Examples:**

- **Mastering for streaming:** replace PLR with **Gain to target** to see how many dB are
  missing to reach the target.
- **Live / broadcast:** use **Momentary**, **Sliding loudness (10 s)** and **Overs / unders**.
- **Surround mixing:** include **Downmix deviation**.

### 12.4 Custom standard tab

Defines the **Custom** standard, for specifications that are not in the list. To use it,
choose **Custom** in the standard list of the main window.

| Option | Values | What it is for |
|---|---|---|
| **Target (programme loudness)** | -40 to -5 LUFS | The expected integrated loudness |
| **Tolerance above the target** | 0 to 5 LU | How far the integrated value may go above the target |
| **Tolerance below the target** | 0 to 5 LU | How far the integrated value may stay below the target |
| **Maximum true peak** | -12 to 0 dBTP (optional) | Peak limit |
| **Maximum loudness range** | 1 to 30 LU (optional) | LRA limit |
| **Short-term maximum (overs)** | -40 to 0 LUFS (optional) | Upper short-term limit; each crossing counts as an "over" |
| **Short-term minimum (unders)** | -60 to -5 LUFS (optional) | Lower short-term limit; each drop counts as an "under" |
| **Maximum momentary loudness** | -40 to 0 LUFS (optional) | Momentary limit |

The optional limits have a **Check** box: when it is unticked, that limit is not checked.

**Saved standards:** keep several standards of your own, for example one per client. The
**Actions...** button offers:

| Action | What it does |
|---|---|
| **Load into the editor** | Copies the chosen saved standard into the editor (and into "Custom") |
| **Save the editor as...** | Stores the editor values under a name |
| **Rename...** | Changes the name of the saved standard |
| **Delete** | Deletes the saved standard |
| **Import...** | Reads standards from a JSON file |
| **Export...** | Writes the chosen standard to a JSON file, to share with colleagues |

Saved standards appear in the standard list of the main window.

### 12.5 Downmix tab

Defines how the **downmix deviation** is computed ([section 2.10](#210-downmix)).

| Option | Values (default in **bold**) | What it is for |
|---|---|---|
| **Centre channel gain** | -12 to 0 dB (**-3 dB**) | Gain of the C channel in the stereo downmix |
| **Surround channel gain** | -12 to 0 dB (**-3 dB**) | Gain of the surrounds in the stereo downmix |
| **Stereo to mono** | **-3 dB per channel (equal loudness)**, Plain sum (L + R) | How stereo becomes mono. With -3 dB per channel, a programme with identical left and right reads 0 LU. The plain sum imitates a simple mono receiver (identical channels read +3 LU) |

The default values are the ITU-R BS.775 coefficients. The LFE is not used in the downmix.

**How to read the deviation:** near 0 LU, the programme sounds the same in stereo or mono. A
large deviation (for example -3 LU) means that whoever listens in stereo or mono will find the
programme quieter, usually because of a phase problem or too much reliance on the surrounds.

**Files:** after changing this tab, analyse the files again to update the deviation.

### 12.6 Analysers tab

| Option | Values (default in **bold**) | What it is for |
|---|---|---|
| **Spectrum: bands** | **31 bands (1/3 octave)**, 10 bands (octave) | Spectrum resolution. 31 bands for detail; 10 bands for an overview |
| **Spectrum: response** | Slow (1 s), **Fast (125 ms)**, Impulse (35 ms rise, 1.5 s fall) | How fast the bars rise and fall. Slow shows the average tonal balance; impulse lets you see transients |
| **Spectrum: top of the scale** | Auto or manual from -24 to 0 dB (**0 dB, manual**) | Level at the top of the graph. Auto follows the highest band |
| **Spectrum: range** | 48, 60, 72, **84**, 96 dB | How many dB the graph covers below the top |
| **Spectrum: peak hold** | Show (**on**) | Marks the highest recent level of each band |
| **Vectorscope: scale** | Fixed scale (-24 to 0 dBFS), Auto gain (slow), **Auto gain (fast)** | Fixed scale: the edge of the circle is the chosen level. Auto gain enlarges quiet programmes so the image always fills the scope |
| **Peak meters: channel order** | **ITU (L R C LFE Ls Rs)**, Film (L C R Ls Rs LFE) | Order of the channels on the peak meters. The measurement is the same |

### 12.7 Notification area and background

Application only, in **Settings > General**:

- **Icon in the notification area:** an icon next to the clock. Click it to show the window;
  right-click for the menu (show LOUDNA, quit).
- **When the window is closed: keep running in the background:** closing the window only hides
  it. The live measurement, the measurement log and the file analyses go on. Show the window
  again from the icon and choose **Quit** in its menu to end LOUDNA. This option turns the icon
  on, because the icon is the way back to the window.

Both are off by default: closing the window ends the application.

**What it is for:** keeping LOUDNA logging a broadcast all day without taking up screen space.

---

## 13. VST3 plug-in

- Insert the plug-in on the **master bus** or on the track you want to measure. The plug-in
  **does not change the audio**.
- The input is always the host track or bus; there is no file mode and no input list.
- The chosen standard is saved with the project.
- The settings (Meters tab, Readouts and so on) are shared between the application and every
  plug-in on the computer.
- **VST2** is not offered, because its SDK is no longer licensed to new developers.

Bottom bar options, saved with the project:

| Option | What it does | When to use it |
|---|---|---|
| **Follow transport** | Measures only while the host is playing; the measurement pauses when it stops | So that the pauses between one listen and the next do not enter the measurement |
| **Reset on play** | Starts a new measurement each time the host starts playing | To always measure from the play position, for example from the start of a song or a scene |

The status bar shows the host transport ("playing" / "stopped").

**Tip:** to measure the whole song accurately, turn both options on, put the cursor at the
start and play to the end. Or export the file and analyse it in file mode, which is faster
than real time.

---

## 14. OBS Studio

OBS Studio does not hand the audio of a VST2/VST3 plug-in to another program, so LOUDNA
includes a **native OBS filter** (Windows, OBS 33 or later, 64-bit):

1. Install it with the installer (**OBS Studio filter** component) or copy `loudna-obs.dll` to
   `C:\ProgramData\obs-studio\plugins\loudna-obs\bin\64bit\`.
2. Restart OBS. On the audio source you want to measure (or on a source that carries the
   programme mix), open **Filters** and add **LOUDNA**. The filter does not change the audio.
3. In the LOUDNA application, in **LIVE** mode, choose **OBS: <source name>** in the input
   list. Choose an audio device to go back to the sound card.

The status bar shows "OBS: <source> (receiving audio)" and counts dropouts. If OBS is closed or
the filter removed, the meter waits and reconnects by the source name.

The audio stays inside the computer, through shared memory; nothing is sent over the network.
Up to eight sources with the filter can be offered at the same time.

**For streamers:** choose the **YouTube** standard (or **Streaming - speech / podcast** for
spoken content) and watch the short-term loudness during the stream. Keep it close to the
target and the true peak below the limit.

---

## 15. Command line

`loudna-analyze` measures files without opening the interface, for batches of files and for
scripts.

### 15.1 Usage

```text
loudna-analyze [--standard <id>] [--json] [--stream <n>] [--adm-layout <id>]
               [--ffmpeg <folder> | --no-ffmpeg] <file> [<file> ...]
loudna-analyze --list-standards
```

| Option | What it does |
|---|---|
| `--standard <id>` | Compares with a standard and shows the result. Without this option, only the values are shown |
| `--list-standards` | Lists the standard identifiers (`ebu-r128`, `atsc-a85`, `br-portaria-354`, `spotify`...). The full table is in [STANDARDS.md](STANDARDS.md) |
| `--json` | JSON output instead of text |
| `--stream <n>` | Chooses the audio stream of the file (0 = the first) |
| `--adm-layout <id>` | Render layout for ADM files: `0+2+0` (2.0), `0+5+0` (5.1), `4+5+0` (5.1.4), `4+7+0` (7.1.4, default), `4+9+0` (9.1.4) or `9+10+3` (22.2) |
| `--ffmpeg <folder>` | Folder of the FFmpeg used to decode video and codecs, if it is not the default one |
| `--no-ffmpeg` | Uses only the built-in decoders (WAV, AIFF, FLAC, Ogg and MP3) |
| `--help` | Shows the help |

### 15.2 Examples

```text
loudna-analyze --standard ebu-r128 programme.wav
loudna-analyze --json --standard br-portaria-354 *.mxf
loudna-analyze --stream 1 film.mkv
loudna-analyze --adm-layout 9+10+3 master_atmos_adm.wav
loudna-analyze --list-standards
```

### 15.3 Output

As text, each file shows the format, the codec, the sample rate, the layout, the duration and:

```text
  Integrated      -23.1 LUFS
  Loudness range  7.4 LU
  True peak       -1.8 dBTP
  Sample peak     -2.0 dBFS
  Max momentary   -15.2 LUFS
  Max short-term  -18.9 LUFS
  EBU R 128: pass (integrated pass, true peak pass, LRA n/a)
```

With `--json`, the output is a list with one object per file, with the keys `integratedLufs`,
`loudnessRangeLu`, `truePeakDbtp`, `samplePeakDbfs`, `maxMomentaryLufs`, `maxShortTermLufs`,
the format and, with `--standard`, a `compliance` object with the result of each check
(`pass`, `near-limit`, `fail` or `n/a`).

### 15.4 Exit codes

| Code | Meaning |
|---|---|
| `0` | Measured and compliant |
| `1` | Not compliant |
| `2` | Measurement error (file not found, unsupported format, unknown standard or layout) |

The codes let you use the analyser in quality-control scripts, for example to reject
non-compliant files automatically.

---

## 16. Recommended workflows

### Mastering music for streaming

1. Standard **Streaming - music** (or the main platform's: **Spotify**, **Apple Music**...).
2. Suggested readouts: Program loudness, True-peak max, Loudness range, PLR, Gain to target,
   Short-term.
3. Measure the whole song: in the plug-in with **Reset on play**, or export it and analyse it
   in file mode.
4. Keep the true peak below -1 dBTP (-2 dBTP if the master is louder than -14 LUFS), so it does
   not distort when encoded.
5. Mastering well above the target does not make the song louder on the platform, because
   normalisation turns it down. Use the PLR to judge how much dynamics you are sacrificing.

### Podcasts and spoken content

1. Standard **Apple Podcasts** or **Streaming - speech / podcast** (-16 LUFS).
2. While recording, watch the short-term loudness; when editing, analyse the final episode in
   file mode.
3. Use **Gain to target** to know how much to adjust the level of the whole episode.

### Television and broadcasting

1. The broadcaster's standard: **EBU R 128**, **Brasil - Portaria MC 354/2012**,
   **ATSC A/85**...
2. For commercials: **EBU R 128 s1** or **Brasil - TV commercials**. Put **Loudness max (S)**
   and **Overs / unders** in the readouts.
3. Export the **HTML report** and attach it to the delivery.
4. On air, use the radar with 15 min or 1 h per revolution and turn on **Log** for evidence.

### Film and video streaming post-production

1. Standard **Netflix**, **HBO Max** or **Prime Video**, keeping in mind the note about
   Netflix's dialogue gating.
2. In surround or immersive mixes, watch the **Downmix deviation**.
3. For ADM, choose the render layout of the delivery in **Settings > General**.

### Live streaming (OBS)

1. Install the OBS filter and choose **OBS: <source>** as the input.
2. Standard **YouTube** or **Streaming - speech / podcast**.
3. **Peak** lamp with **Until reset** hold, so you miss no warning during the stream.

### Batch quality control

1. Drag the whole folder into file mode, or use
   `loudna-analyze --json --standard <id> *.wav` in a script.
2. Sort by result and fix the files marked **Fail**.

---

## 17. Troubleshooting

| Problem | What to do |
|---|---|
| **No signal / "Waiting for audio"** | Check the input device and the active channels in **Settings > General > Audio device settings...** |
| **Loopback shows "silence"** | The sound is going to another output. Check the output of the program that is playing, or choose **Loopback: default output** |
| **Other programs lost their sound** | LOUDNA is using ASIO or exclusive WASAPI. Choose a (shared) Windows Audio device |
| **"Dropouts" growing** | Increase the buffer in the device settings or close the programs that use the same interface |
| **Integrated shows a dash** | There is not yet enough audio above the gate (-70 LUFS). Play a few seconds of audio |
| **Values differ from another meter** | Check that both measured the same passage (the same Reset), the same unit and the same kind of peak (true peak or sample peak). Dialogue-gated meters give different values |
| **Spectrum or vectorscope empty in file mode** | Press play: they need the audio playing |
| **File with "Error"** | Hover over it to see why. The file may be damaged or use an unsupported format |
| **"Video and codec support is missing"** | Part of the installation is missing. Reinstall the program |
| **Downmix deviation did not change after adjusting the downmix** | Analyse the files again |
| **The plug-in does not appear in the host** | Check that the host scans the system's common VST3 folder and make it scan again |
| **OBS source does not appear** | Check that the LOUDNA filter was added to the source, that OBS was restarted after installation, and that it is OBS 33 or later, 64-bit |

**Technical log:** in `%APPDATA%\LOUDNA\logs` (**Open log folder** button in
**Settings > General**). Files older than 30 days are deleted automatically. The log contains
no personal data and no audio. To report a problem, attach the log when you open an *issue* in
the repository.

---

## 18. Program files and folders

| Folder | Content |
|---|---|
| `%APPDATA%\LOUDNA` | Settings, saved standards |
| `%APPDATA%\LOUDNA\logs` | Technical (diagnostic) log |
| `Documents\LOUDNA` | Exported reports (default) |
| `Documents\LOUDNA\Logs` | Measurement logs `live-*.csv` (default) |
| `C:\ProgramData\obs-studio\plugins\loudna-obs\` | OBS Studio filter |

---

## 19. Privacy

The program does not collect, store or send any information about the user. It makes no
network connections. Preferences and logs stay on your computer only. See the
[terms of use](../legal/TERMS_OF_USE.en.md).

---

## 20. Glossary

| Term | Definition |
|---|---|
| **ADM** | *Audio Definition Model* (ITU-R BS.2076). Metadata describing immersive audio (objects and channels) inside BWF/WAV files |
| **ASIO** | Low-latency audio driver, common with professional interfaces |
| **BS.1770** | ITU Recommendation that defines how to measure loudness and true peak. LOUDNA follows revision 5 |
| **dBFS** | Decibels relative to digital full scale (0 dBFS is the maximum) |
| **dBTP** | Decibels true peak |
| **Downmix** | Summing channels into a smaller layout (5.1 to stereo, stereo to mono) |
| **Dropout** | Interruption of the audio because the buffer was not filled in time |
| **EBU R 128** | European loudness recommendation for broadcasting: -23 LUFS |
| **Gate** | Threshold below which audio blocks do not enter the integrated value or the LRA |
| **Integrated (I)** | Loudness of the whole programme, with gating |
| **K-weighting** | Filter that imitates the sensitivity of the ear, used in BS.1770 |
| **LFE** | Low-frequency effects channel (subwoofer); not included in the measurement |
| **LKFS** | The same as LUFS, the name used by the ITU and the ATSC |
| **Loopback** | Capture of what an audio output is playing |
| **LRA** | *Loudness Range*: loudness variation of the programme, in LU |
| **LU** | Unit of loudness difference (1 LU = 1 dB) |
| **LUFS** | Loudness unit relative to full scale |
| **Momentary (M)** | Loudness of the last 400 ms |
| **Normalisation** | Automatic volume adjustment by platforms so that every track has the same loudness |
| **PLR** | *Peak to Loudness Ratio*: maximum true peak minus integrated |
| **Sample peak** | Highest sample value, without oversampling |
| **Short-term (S)** | Loudness of the last 3 seconds |
| **Target** | Integrated loudness required by the standard |
| **True peak** | Real peak of the reconstructed signal, including inter-sample peaks |
| **VST3** | Audio plug-in format used by DAWs and editors |
| **WASAPI** | Native Windows audio system (Windows Audio) |
