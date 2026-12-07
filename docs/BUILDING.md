# Building

The first configure downloads JUCE 8 and Catch2 (pinned versions, see the `CMakeLists.txt`
files) into `build/_deps`. On Windows it also downloads the LGPL FFmpeg build
(`cmake/FFmpeg.cmake`, checked by SHA-256), the libobs headers (`cmake/LibObs.cmake`) and the
ADM renderer libraries with the Boost headers (`cmake/AdmRenderer.cmake`). None of them is
committed.

### Options

| Option | Default | Effect |
|---|---|---|
| `LM_BUILD_TESTS` | ON | Unit, conformance, bridge and ADM tests |
| `LM_BUILD_APP` | ON | Application, plug-in and CLI (OFF = core library only) |
| `LM_BUNDLE_FFMPEG` | ON (Windows) | Download FFmpeg and copy it next to the executables |
| `LM_ENABLE_ADM` | ON | ITU-R BS.2127 ADM renderer (OFF = ADM tracks measured as channels) |
| `LM_BUILD_OBS_PLUGIN` | ON on Windows | OBS Studio filter |
| `LM_OBS_VERSION` | 33.0.3 | OBS Studio tag whose libobs headers are used |
| `LM_ENABLE_ASIO` | ON (Windows) | ASIO driver type; the SDK headers are downloaded at configure time unless `LM_ASIO_SDK_DIR` points to a local copy |

## Windows 10/11 x64

Requirements: Visual Studio 2022 with the *Desktop development with C++* workload,
CMake ≥ 3.25, Git.

```powershell
cmake --preset windows
cmake --build --preset windows-release
ctest --preset windows
```

Artefacts:

| File | Location |
|---|---|
| Standalone | `build/windows/src/app/Loudna_artefacts/Release/Standalone/` |
| VST3 | `build/windows/src/app/Loudna_artefacts/Release/VST3/` |
| CLI | `build/windows/src/cli/lm_analyze_artefacts/Release/loudna-analyze.exe` |
| OBS Studio filter | `build/windows/src/obs/Release/loudna-obs.dll` |

### Developer tools

- `build/windows/libs/bridge/tests/Release/bridge_sender.exe [name] [seconds] [dBFS] [channels]`
  plays a test tone into the audio bridge, as the OBS filter would (defaults:
  `"Test source" 20 -18 2`). Pick "OBS: Test source" in the application to receive it.
- `"LOUDNA.exe" --render-ui <folder> [--lang pt-BR|es-ES] [--with-ffmpeg]
  [--obs-source <name> | --loopback] [files...]` renders the interface (live views, file view
  with a playback cursor, settings, at several sizes) to PNG files without opening an audio
  device. With files it also plays the first one and fails (exit code 3) if no audio reaches
  the outputs. Your preferences are restored afterwards.
- `"LOUDNA.exe" --list-devices` prints every audio driver type, device and loopback
  output the application finds (also written to the log), then exits.

### ASIO

JUCE needs the ASIO SDK headers to enable the ASIO driver type. On Windows the configure step
downloads the SDK (version 2.3.4, checked against a SHA-256 hash) into the build folder; it is
used under its GPLv3 option, which is compatible with this project's AGPLv3 licence, and it is
not committed to this repository. No ASIO driver is bundled: at run time the application lists
whatever ASIO drivers are installed on the user's computer, next to the WASAPI and DirectSound
devices.

To use a local copy of the SDK (offline builds), or to build without ASIO:

```powershell
cmake --preset windows -DLM_ASIO_SDK_DIR="C:/path/to/asiosdk"
cmake --preset windows -DLM_ENABLE_ASIO=OFF
```

### Installer

When [Inno Setup 6](https://jrsoftware.org/isinfo.php) is installed (for all users or per
user), `cmake --build --preset windows-release` also builds the installer (target
`lm_installer`, Release configuration only). To build it by hand:

```powershell
iscc packaging\windows\installer.iss
```

The installer is written to `build/installer/`. See [packaging/windows/README.md](../packaging/windows/README.md).

## Core library only (any platform)

The measurement core has no dependency other than a C++20 compiler:

```sh
cmake --preset core-only
cmake --build --preset core-only
ctest --preset core-only
```

## Linux (Debian / Ubuntu x64), preview

```sh
sudo apt install build-essential cmake ninja-build git pkg-config \
  libasound2-dev libjack-jackd2-dev libfreetype-dev libfontconfig1-dev \
  libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev \
  libxrandr-dev libxrender-dev libgl1-mesa-dev
cmake --preset linux
cmake --build --preset linux
```

## macOS, preview

```sh
cmake --preset macos
cmake --build --preset macos-release
```

## Changing the product name

Edit only [cmake/ProjectInfo.cmake](../cmake/ProjectInfo.cmake) and the `#define`s at the top of
[packaging/windows/installer.iss](../packaging/windows/installer.iss), then reconfigure.
