# LeGain assets

Everything visual used by the editor and builds is stored here. The plug-in
embeds the panel bitmap, brand lock-up and fonts at compile time via
`juce_add_binary_data(LeGainAssets …)`; no external asset files are needed at
run time.

## Panel artwork

| File | Size | Purpose |
| --- | --- | --- |
| `artwork/Gain_skin.jpg` | 1024 × 1024 JPEG | The supplied skin artwork, kept unchanged as the source of truth |
| `LeGainPanel.png` | 1024 × 1024 PNG | Embedded clean panel bitmap used by the editor |

`LeGainPanel.png` is generated from `artwork/Gain_skin.jpg` by
`Tools/prepare_assets.py`:

- the printed **“0”** at the top of the scale is removed and replaced with
  surrounding brushed-metal texture so the live numeric readout can be drawn in
  exactly that spot;
- every other pixel comes directly from the supplied photograph;
- the photographed knob and lit lamp are intentionally left in the bitmap. The
  vector `KnobComponent` covers the photographed knob at its exact centre and
  radius, and the live `LedIndicator` lens covers the photographed lamp inside
  its original bezel.

Regenerate the panel after changing the source artwork or the retouch constants:

```bash
python3 Tools/prepare_assets.py
```

The script needs Python 3 with Pillow and NumPy.

## Brand artwork (oncTom)

| File | Size | Purpose |
| --- | --- | --- |
| `onctom_logo.png` | 1024 × 1024 RGBA | The supplied brand logo, included unchanged |
| `onctom_lockup.png` | 960 × 240 RGBA | Transparent horizontal mark + wordmark lock-up, embedded and drawn below the dB legend |
| `onctom_icon.png` | 512 × 512 RGBA | Square plug-in icon passed to JUCE as `ICON_BIG` / `ICON_SMALL` |

The lock-up and icon are derived directly from the supplied `onctom_logo.png`
mark and wordmark: the lock-up removes the background and places the gear/wave
mark to the left of “oncTom AUDIO”; the icon centres the mark on a dark rounded
tile with an amber rim. No third-party or other brand artwork is used.

## Fonts

| File | Purpose |
| --- | --- |
| `fonts/BarlowSemiCondensed-Medium.ttf` | Embedded; UI helper text and fallback weight |
| `fonts/BarlowSemiCondensed-SemiBold.ttf` | Embedded; used for the live numeric gain readout |
| `fonts/OFL.txt` | SIL Open Font License 1.1 for both Barlow files |

Barlow Semi Condensed is © The Barlow Project Authors and licensed under the SIL
Open Font License, Version 1.1. See `fonts/OFL.txt` for the full text.

## Build wiring

```cmake
juce_add_binary_data(LeGainAssets
    HEADER_NAME LeGainAssets.h
    NAMESPACE LeGainAssets
    SOURCES
        Assets/LeGainPanel.png
        Assets/onctom_lockup.png
        Assets/fonts/BarlowSemiCondensed-Medium.ttf
        Assets/fonts/BarlowSemiCondensed-SemiBold.ttf)
```

`onctom_icon.png` is not embedded; it is referenced by `juce_add_plugin` as the
plug-in icon. `onctom_logo.png` is kept as source artwork and is not compiled
into the binary.

## Licences

- Project code: MIT (`../LICENSE`).
- Barlow fonts: SIL Open Font License 1.1 (`fonts/OFL.txt`).
- Panel photograph, oncTom logo and derived lock-up/icon: supplied project
  artwork; © oncTom. All rights reserved except as part of this project.
- JUCE framework: see the JUCE licence terms for your edition.
