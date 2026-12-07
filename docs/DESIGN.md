# Interface design

The look of the interface is defined in one place, `src/app/ui/Theme.h` / `Theme.cpp`. Code
outside the theme does not use colour literals or font sizes of its own: it uses the tokens
below. Change a token there and the whole interface follows.

## Fonts

Both fonts are open source (SIL Open Font License 1.1). They are embedded in the program
(`resources/fonts`), so the interface looks the same on every computer.

| Font | Files | Used for | Theme function |
|---|---|---|---|
| Inter 4.1 | Regular, SemiBold | All text: labels, buttons, lists, dialogs, tooltips | `font()`, `fontPx()` |
| Fira Code 6.2 | Medium | Numeric readouts and the elapsed time, whose digits must not jitter | `numericPx()` |

- Bold text uses Inter SemiBold.
- Characters missing from these fonts, such as CJK, Arabic or emoji in file names, are drawn
  with the system fonts.
- The look and feel maps JUCE's default font to Inter, so dialogs and editors match too.
- The HTML report asks for `Inter, system-ui, sans-serif`. Inter is used if installed;
  otherwise the system font is.

## Type scale

Sizes are in reference pixels. `font(size)` multiplies them by the interface scale (1 for the
reference window of 1180 × 700). Fixed-size windows such as the settings dialog use
`fontPx()` and set the look and feel's fixed scale to 1.

| Token (`theme::type::`) | Size | Use |
|---|---|---|
| `micro` | 10 | Scale ticks, units in small meters |
| `caption` | 11 | Captions, secondary labels, footnotes |
| `small` | 12 | List rows, status texts |
| `body` | 13 | Body text, tooltips, descriptions |
| `control` | 14 | Buttons, lists, settings labels |
| `emphasis` | 15 | Panel headings, tabs |
| `title` | 18 | Titles (bold) |
| `display` | 22 | Large figures outside the readouts |

Readout values are sized from their box, not from this scale, and use the numeric font.
Buttons and list boxes use `control`, smaller only when the control is too short for it. The
text of list boxes is centred.

## Colours

`theme::colours::`, values as ARGB.

### Surfaces

| Token | Value | Use |
|---|---|---|
| `background` | `ff0e0f11` | Window background |
| `backdropTop` / `backdropBottom` | `ff1a1c20` / `ff0c0d0f` | Backdrop gradient behind the glass |
| `surface` | `d9111215` | Header and footer bars |
| `panel` | `14ffffff` | Glass panels, list rows |
| `panelRaised` | `22ffffff` | Controls |
| `well` | `b3070809` | Dark inset areas (graphs) |
| `popup` | `f6191b1f` | Menus, lists, tooltips (opaque) |
| `field` | `ff111722` | Text entry fields |
| `outline` | `26ffffff` | Borders |
| `grid` | `2ec8ccd2` | Graph grids |
| `titleBar` / `titleBarInactive` | `ff121418` / `ff0e0f11` | Window title bar |

### Text and accents

| Token | Value | Use |
|---|---|---|
| `text` | `ffeef2f7` | Main text |
| `textDim` | `ff9aa4b2` | Secondary text |
| `textFaint` | `ff657080` | Disabled and inactive text |
| `value` | `ffffd23f` | Numeric readouts |
| `accent` | `ff6a9fc8` | Selection, active tab, focus, product mark |
| `recording` | `ffb91c1c` | Log button while recording |
| `closeHover` | `ffc42b1c` | Close button of the title bar, hovered |

### Measurement

| Token | Value | Use |
|---|---|---|
| `pass` / `warning` / `fail` | `ff22c55e` / `fffbbf24` / `ffef4444` | Compliance |
| `bandLow` → `bandOver` | `ff2f6fd6`, `ff1fa9a0`, `ff22c55e`, `ff4ade80`, `fffacc15`, `ffef4444` | Loudness relative to the target, from far below to over the limit |
| `momentary` / `shortTerm` | `ff8fb8d8` / `ffffd23f` | Loudness curves |
| `deviationBelow` / `deviationAbove` | `ff22d3ee` / `fff97316` | Downmix deviation |
| `waveTop` / `waveBottom` | `ff8ea6ba` / `ff3b4a57` | Waveform overview |
| `ring*`, `dialSegment*`, `lampOff` | see `Theme.h` | Radar rings, labels, dial and lamps |

White and black are used directly only with an alpha, for glass light and shadow. These
belong to the drawing of a surface, not to the palette.

## Glass

Panels and controls are drawn by `drawGlass()`, `drawPanel()`, `drawWell()` and
`drawGlassControl()`. Each has a translucent body, a specular line at the top, light bending
along the edges and a soft shadow. Don't draw a panel background by hand; use these
functions.

## Window title bar

The standalone application draws its own title bar (`LookAndFeel::drawDocumentWindowTitleBar`).
It shows the product mark and the window name, and the minimise, maximise and close buttons
in Windows 11 sizes. JUCE tells Windows which areas are the caption, the buttons and the
borders, so snap layouts, Aero Snap and double-click to maximise keep working.

## Logo and icon

The logo is a radar ring with a fading sweep and a needle: the accent colour for the rings and
sweep, the value colour for the needle and hub. One geometry is used everywhere:

- `theme::drawLogo()` draws it in the title bar, the header and the notification-area icon;
- `resources/icons/loudna.svg` (logo) and `loudna-icon.svg` (logo on a dark rounded tile) are
  the vector sources;
- `resources/icons/make_icons.py` renders the application icon PNGs (JUCE `ICON_BIG` /
  `ICON_SMALL`), `loudna.ico` (installer) and `loudna-logo-512.png` (README).

Change the geometry in all three places together, then run `make_icons.py`.
