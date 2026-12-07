# Standards and presets

## Measurement

| Quantity | Definition | Reference |
|---|---|---|
| K-weighting, channel weighting, gating, LUFS / LKFS | Two-stage filter; 400 ms blocks, 75 % overlap; absolute gate −70 LUFS, relative gate −10 LU | ITU-R BS.1770-5 |
| True peak (dBTP) | Oversampled peak, ≥ 4× at 48 kHz | ITU-R BS.1770-5, Annex 2 |
| Momentary (M) | 400 ms sliding window, updated at 10 Hz | EBU Tech 3341 |
| Short-term (S) | 3 s sliding window, updated at 10 Hz | EBU Tech 3341 |
| Integrated (I) | Gated programme loudness since reset | ITU-R BS.1770-5 / EBU Tech 3341 |
| Loudness range (LRA) | 3 s short-term values, gates −70 LUFS / −20 LU, 10th–95th percentile | EBU Tech 3342 |
| Max momentary / max short-term | Highest value since reset | EBU Tech 3341 / R 128 s1 |
| PLR | True peak max − integrated | EBU R 128 |

### Channel weighting (BS.1770-5)

| Channel position | Weight |
|---|---|
| LFE | excluded |
| \|elevation\| < 30° and 60° ≤ \|azimuth\| ≤ 120° (e.g. Ls/Rs at ±110°, side surrounds at ±90°, wides at ±60°) | 1.41 (≈ +1.5 dB) |
| Every other position (front L/C/R, rear surrounds at ±135°, height channels) | 1.0 |

Object-based (immersive) programmes are measured on their rendered channel layout
(for example 7.1.4 or 9.1.6), which is how the Recommendation applies to them.

### Conformance tests in this repository

`libs/loudness/tests/test_conformance.cpp` reproduces with synthetic signals the minimum
requirements of EBU Tech 3341 (cases 1–5) and EBU Tech 3342 (cases 1–4), plus additional
checks (sample rates 44.1–192 kHz, any block size, reset, silence, 5.1 weighting, true peak of
an inter-sample peak). The tolerances are those of the EBU documents (±0.1 LU for loudness,
±1 LU for LRA, +0.2/−0.4 dB for true peak). Validation against the official EBU test files
is tracked in the roadmap.

## Presets

Values below are those encoded in `libs/loudness/src/Standards.cpp`. They are taken from the
public documents named; **always check the current revision** of a standard before using it
for regulatory or contractual delivery.

| Id | Name | Target | Tolerance | Max TP | Other limits |
|---|---|---|---|---|---|
| `ebu-r128` | EBU R 128 | −23 LUFS | ±0.5 LU | −1 dBTP | |
| `ebu-r128-live` | EBU R 128 (live) | −23 LUFS | ±1 LU | −1 dBTP | |
| `ebu-r128-s1` | EBU R 128 s1 (short form / ads) | −23 LUFS | ±0.5 LU | −1 dBTP | max short-term −18 LUFS (+5 LU) |
| `atsc-a85` | ATSC A/85 | −24 LKFS | ±2 dB | −2 dBTP | |
| `br-portaria-354` | Brasil – Portaria MC 354/2012 | −23 LKFS | ±2 LU | – | LRA ≤ 15 LU |
| `br-commercials` | Brasil – TV commercials (delivery) | −23 LUFS | +0 / −1 LU | −3 dBTP | LRA ≤ 8 LU |
| `op-59` | OP-59 (Australia) | −24 LKFS | ±1 LU | −2 dBTP | |
| `arib-tr-b32` | ARIB TR-B32 (Japan) | −24 LKFS | ±1 LU | −1 dBTP | |
| `streaming-music` | Streaming – music | −14 LUFS | ±1 LU | −1 dBTP | common normalisation reference |
| `streaming-speech` | Streaming – speech / podcast | −16 LUFS | ±1 LU | −1 dBTP | AES TD1004 |
| `spotify` | Spotify | −14 LUFS | ±1 LU | −1 dBTP | official ¹ |
| `spotify-loud` | Spotify (Loud) | −11 LUFS | ±1 LU | −2 dBTP | official ¹ ("Loud" setting) |
| `apple-music` | Apple Music | −16 LUFS | ±1 LU | −1 dBTP | level measured/reported ²; TP official ³ |
| `apple-podcasts` | Apple Podcasts | −16 LKFS | ±1 LU | −1 dBTP | official ⁴ |
| `youtube-music` | YouTube Music | −14 LUFS | ±1 LU | −1 dBTP | measured/reported ² |
| `deezer` | Deezer | −15 LUFS | ±1 LU | −1 dBTP | stated by Deezer's community team ⁵ |
| `tidal` | TIDAL | −14 LUFS | ±1 LU | −1 dBTP | reported ⁶ |
| `amazon-music` | Amazon Music | −14 LUFS | ±1 LU | −2 dBTP | reported ² |
| `youtube` | YouTube | −14 LUFS | ±1 LU | −1 dBTP | measured/reported ² |
| `netflix` | Netflix | −27 LKFS | ±2 LU | −2 dBTP | official ⁷ — **dialogue-gated** |
| `prime-video` | Prime Video | −24 LKFS | ±2 LU | −2 dBTP | ATSC A/85 reference ⁸ |
| `hbo-max` | HBO Max | −24 LKFS | ±2 LU | −2 dBTP | official ⁹ |
| `vimeo` | Vimeo | −16 LUFS | ±1 LU | −1 dBTP | no published target; AES TD1004 web reference |
| `music-reference` | Music – reference | −18 LUFS | ±2 LU | −1 dBTP | production reference for dynamic music |

Notes:

* **Streaming platforms.** These presets name the services because their own published
  delivery or normalisation levels are what they encode. Many services do not publish a
  number; the reference text of each preset (shown as the tooltip of the standard list) says
  whether the value is official or measured and widely reported. Services that normalise
  (most music services, YouTube) turn loud programmes down; delivering at the target avoids
  that and keeps true-peak headroom for lossy encoding. **The delivery specification of each
  project always prevails.** Sources, as consulted in December 2026:
  ¹ Spotify for Artists, *Loudness normalization* (support.spotify.com/artists/article/loudness-normalization);
  ² independent measurements and industry summaries (no specification published by the service);
  ³ Apple Digital Masters guidance;
  ⁴ Apple Podcasts, *Audio requirements* (podcasters.apple.com/support/audio-requirements);
  ⁵ Deezer support and community pages (support.deezer.com, en.deezercommunity.com);
  ⁶ reported at the launch of TIDAL's normalisation;
  ⁷ Netflix Partner Help Center, *Sound Mix Specifications* (backlothelp.netflix.com);
  ⁸ Prime Video delivery guidance (videocentral.amazon.com) referring to ATSC A/85;
  ⁹ HBO Max audio/video specifications (brand.hbomax.com/av-specs).
* **Netflix measures dialogue-gated loudness** (ITU-R BS.1770-1 with dialogue gating). This
  meter measures the whole programme (BS.1770 level gating), so a mix with loud music and
  effects reads higher here than on a dialogue-gated meter. Use the preset as a guide and
  confirm the dialogue level with a dialogue-gated tool before delivery.

* **Brazil.** Portaria MC 354/2012 requires measurement per ITU-R BS.1770 (integrated) and
  EBU R 128 (LRA), −23 LKFS ±2 LU, LRA ≤ 15 LU, and limits the rise of commercial breaks
  relative to programmes. The stricter "commercials" preset reflects the delivery
  recommendation commonly adopted by Brazilian broadcasters for advertising
  (−23 LUFS +0/−1 LU, LRA ≤ 8 LU, TP ≤ −3 dBTP).
* **Compliance colours.** Inside the limit = pass (green); within 0.5 LU/dB of a limit = near
  limit (amber); beyond = fail (red). No overall verdict is shown until integrated loudness
  exists.

## Cinema

Theatrical mixes are traditionally aligned with calibrated playback level and measured with
Leq(m) (M-weighted equivalent level) rather than BS.1770. Leq(m) is planned
(see [ROADMAP](ROADMAP.md)). Dialogue-gated loudness, used by some delivery specifications,
relies on a proprietary speech-detection algorithm that cannot be reproduced in an
open-source implementation; the meter will offer programme (all-content) loudness, which those
specifications usually accept as an alternative measurement, and a manual "dialogue only"
measurement mode based on pause/resume.
