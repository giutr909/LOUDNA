# Third-party notices

This software is licensed under the GNU Affero General Public License v3.0 or later
(see LICENSE). It uses the following third-party components, each under its own licence.

| Component | Version | Used for | Licence |
|---|---|---|---|
| JUCE | 8.0.15 | Audio I/O, plug-in wrappers, user interface, audio file decoding | AGPLv3 (open-source option of a dual licence) |
| VST 3 SDK (bundled with JUCE) | 3.8 | VST3 plug-in format | MIT |
| FLAC (bundled with JUCE) | – | FLAC decoding | BSD-3-Clause |
| Ogg / Vorbis (bundled with JUCE) | – | Ogg Vorbis decoding | BSD-3-Clause |
| FFmpeg (separate programs, Windows packages) | n8.1.4 | Decoding of video containers and audio codecs | LGPL-2.1-or-later |
| libbw64 (EBU) | commit d3dae5c | Reading BW64 / RIFF files with ADM chunks | Apache-2.0 |
| libadm (EBU) | commit aed1ac5 | Parsing ADM metadata (ITU-R BS.2076) | Apache-2.0 |
| libear (EBU) | commit 2db69f8 | ITU-R BS.2127 renderer (gain calculation) | Apache-2.0 |
| Eigen (submodule of libear) | 3.4.0 | Linear algebra in the renderer | MPL-2.0 |
| xsimd (submodule of libear) | 12.1.1 | SIMD helpers (header-only) | BSD-3-Clause |
| KISS FFT (submodule of libear) | – | FFT in the renderer | BSD-3-Clause |
| Boost (headers only) | 1.87.0 | Utilities used by libadm and libear | BSL-1.0 |
| libobs headers (OBS Studio) | 33.0.3 | Building the OBS Studio filter (headers only; the filter links to OBS at run time) | GPL-2.0-or-later |
| Inter (font, embedded) | 4.1 | Interface text | SIL OFL 1.1 |
| Fira Code (font, embedded) | 6.2 | Numeric readouts | SIL OFL 1.1 |
| Catch2 (tests only, not distributed) | 3.16.1 | Unit tests | BSL-1.0 |
| ASIO SDK 2.3.4 (headers downloaded at build time, not in this repository) | – | ASIO driver support on Windows (no driver is bundled) | GPLv3 (open-source option of a dual licence) |

The full licence texts of the components bundled with JUCE are included in the JUCE source
distribution (`LICENSE.md` and the `modules/**/LICENSE*` files).

## FFmpeg

The Windows packages include an unmodified LGPL build of FFmpeg (`ffmpeg`, `ffprobe` and
their shared libraries) in the `ffmpeg` folder. FFmpeg is not linked into this software: it
runs as a separate program, and it can be replaced by any other FFmpeg build (replace the files
in the `ffmpeg` folder of the installation, or `--ffmpeg <folder>` on the command line).

- Licence: GNU Lesser General Public License v2.1 or later (`ffmpeg/LICENSE.txt`).
- Corresponding source: https://git.ffmpeg.org/ffmpeg.git, tag `n8.1.4`.
- Build scripts of the binary package: https://github.com/FFmpeg-Builds/FFmpeg-Builds
  (`win64-lgpl-shared` variant). The exact archive URL and SHA-256 are in
  `ffmpeg/SOURCE.txt` and `cmake/FFmpeg.cmake`.

## Fonts

The interface embeds two unmodified open-source fonts, both under the SIL Open Font License
1.1: Inter Regular and SemiBold (https://github.com/rsms/inter, release 4.1) and Fira Code
Medium (https://github.com/tonsky/FiraCode, release 6.2). The font files and their
licence texts are in `resources/fonts`; the Windows installer copies the licence texts to
`legal/third-party`. The OFL allows embedding the fonts in software under any licence.

## ADM renderer

ADM files are rendered with the open-source libraries libbw64, libadm and libear published
by the EBU (Apache License 2.0), with Eigen (MPL-2.0, unmodified source available at
https://gitlab.com/libeigen/eigen), xsimd and KISS FFT (BSD-3-Clause) and Boost headers
(Boost Software License 1.0). They are not stored in this repository: `cmake/AdmRenderer.cmake`
downloads them at pinned commits / checksums. The Windows installer copies their licence texts
to `legal/third-party`. The projects' Apache-2.0 licences are compatible with this software's
AGPLv3 licence.

## OBS Studio filter

The OBS Studio filter (`loudna-obs.dll`) is built against the public libobs headers
of OBS Studio (GPL-2.0-or-later, https://github.com/obsproject/obs-studio, tag `33.0.3`) and
loads into OBS as a plug-in. GPL-2.0-or-later is compatible with AGPLv3, under which the
filter is distributed. OBS Studio itself is not distributed with this software.

## Trademarks

VST and ASIO are trademarks of their owner. Names of standards belong to the
organisations that publish them. Their use here only describes compatibility.
