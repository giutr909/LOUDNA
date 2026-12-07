<p align="center">
  <img src="resources/icons/loudna-logo-512.png" alt="LOUDNA logo" width="112">
</p>

<h1 align="center">LOUDNA</h1>

<p align="center">
  <b>Open-source loudness meter</b> for music, streaming, broadcast and post-production.<br>
  ITU-R BS.1770-5 · EBU R 128 · true peak · loudness range · file analysis
</p>

<p align="center">
  <a href="README.pt-BR.md">Português (Brasil)</a> · <a href="README.es.md">Español</a>
</p>

![LOUDNA in live mode: radar, readouts and true-peak meters](docs/images/en/live.png)

LOUDNA has three parts:

- a **standalone application** that measures audio interfaces, what the computer plays (loopback) and OBS Studio sources;
- a **VST3 plug-in** for DAWs, video editors and streaming software;
- a **command-line analyser** for batch quality control.

## Features

| | |
|---|---|
| Measurement | ITU-R BS.1770-5 · EBU R 128 · EBU Tech 3341 (EBU Mode) · EBU Tech 3342 (LRA) |
| Readings | Momentary, short-term, integrated, loudness range, true peak (per channel), max momentary / short-term, sliding 10 s, PLR, downmix deviation |
| Displays | Radar, history, bars, histogram, spectrum, vectorscope, correlation and stereo image |
| Channel layouts | Mono, stereo, 5.1, 7.1, 7.1.4, 9.1.6, any host layout up to 32 channels (BS.1770-5 position-based weighting) |
| Files | Audio and video files (common containers and codecs), media pool with several analyses at once, audio stream selection, ADM BWF rendered with the open ITU-R BS.2127 renderer |
| Reports | HTML (printable to PDF), CSV every 100 ms, structured JSON |
| OBS Studio | Native OBS filter that sends a source's audio to the application (Windows) |
| Presets | EBU R 128 (+ live, s1), ATSC A/85, Brazil (Portaria MC 354/2012 and commercial delivery), OP-59, ARIB TR-B32, streaming, music, and your own standards |
| Platforms | Windows 10/11 x64 (first target) · Linux (Debian/Ubuntu x64) and macOS planned; the code is portable |
| UI languages | English · Português (Brasil) · Español (España) |
| Licence | [AGPL-3.0-or-later](LICENSE) · [Terms of use](legal/TERMS_OF_USE.en.md) |

## Screenshots

**File mode.** The media pool is on the left: right-click a file to add, remove, analyse, pause or show it in its folder. The analysis of the selected file is on the right.

![File mode: media pool, radar, readouts and timeline](docs/images/en/file.png)

| Delivery standard list | Settings |
|---|---|
| ![Delivery standard list with scroll bar](docs/images/en/standards.png) | ![Settings window, meters tab](docs/images/en/settings.png) |

| History | Spectrum |
|---|---|
| ![Loudness history](docs/images/en/history.png) | ![Spectrum analyser](docs/images/en/spectrum.png) |

## Status

Early development (`0.1.0`). The measurement core is complete and passes the EBU conformance cases reproduced in the test suite. The user interface and platform support are still evolving. See the [roadmap](docs/ROADMAP.md).

## Privacy

LOUDNA does not collect, store or transmit any personal data. It has no telemetry and no accounts, and it makes no network connections. Preferences and a technical log stay on your computer. See the [terms of use](legal/TERMS_OF_USE.en.md).

## Install (Windows)

Run `LOUDNA-<version>-windows-x64-setup.exe`. It installs the application, the VST3 plug-in, the command-line analyser and the OBS Studio filter; you can untick any of them. The [user guide](docs/USER_GUIDE.md) covers the rest, including uninstalling.

## Build from source (Windows)

Requirements: Visual Studio 2022 (Desktop C++ workload), CMake 3.25+, Git.

```powershell
cmake --preset windows
cmake --build --preset windows-release
ctest --preset windows
```

Outputs (in `build/windows/src/...`):

- `LOUDNA.exe`: standalone application
- `LOUDNA.vst3`: VST3 plug-in
- `loudna-analyze.exe`: command-line analyser
- `loudna-obs.dll`: OBS Studio filter
- `ffmpeg/`: bundled FFmpeg (LGPL build, downloaded and verified at configure time), used to decode video containers and codecs

Details, ASIO support and other platforms: [docs/BUILDING.md](docs/BUILDING.md).

### Command-line analyser

```text
loudna-analyze --standard ebu-r128 programme.wav
loudna-analyze --json --standard br-commercials *.wav
loudna-analyze --list-standards
```

Exit codes: `0` = measured and compliant, `1` = not compliant, `2` = the file could not be measured.

## Documentation

- User guide: [English](docs/USER_GUIDE.md) · [Português](docs/GUIA_DO_USUARIO.md) · [Español](docs/GUIA_DEL_USUARIO.md)
- [Standards and presets](docs/STANDARDS.md): exact values and sources
- [Interface design](docs/DESIGN.md): fonts, type scale, colours, logo
- [Architecture](docs/ARCHITECTURE.md) · [Building](docs/BUILDING.md) · [Roadmap](docs/ROADMAP.md)
- [Contributing](CONTRIBUTING.md) · [Security](SECURITY.md) · [Changelog](CHANGELOG.md)
- [Third-party notices](THIRD_PARTY_NOTICES.md)

## Licence

Copyright © the project contributors.

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version. It is distributed WITHOUT ANY WARRANTY. See [LICENSE](LICENSE).

VST and ASIO are trademarks of their owner. Names of standards belong to the organisations that publish them.
