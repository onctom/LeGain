# LeGain

**One knob. Sixty decibels either way.** LeGain is a stereo-linked gain utility
built with JUCE, wrapped in a machined brushed-steel panel taken from the supplied
artwork. Drag the large rotary knob to set gain from **−60 dB to +60 dB**; click
the knob without dragging to toggle between active and true bypass.

![LeGain editor, active at 0.0 dB](docs/screenshot.png)

## Highlights

- **Stereo-linked gain, −60 dB … +60 dB** in 0.1 dB steps, with 0 dB at the top
  centre of the scale and the pointer rotating ±90° across the printed dial.
- **Click-to-bypass knob.** A press that stays within 4.5 artwork pixels toggles
  active/bypass; any real drag adjusts gain and never toggles.
- **Live analogue feel.** The amber pilot lamp glows when active and falls dark
  in bypass; the numeric readout dims with it. Both follow host automation.
- **Clean audio path.** Gain is smoothed in the dB domain over 20 ms and bypass
  uses a 6 ms cross-fade, then settles to bit-exact dry passthrough. Zero
  latency, no allocation in `processBlock`, mono or stereo buses.
- **Skin-faithful vector UI.** The supplied panel supplies the enclosure, scale
  and legends. The photographed knob sits beneath a live vector knob at the same
  coordinates, with stationary key lighting, a scalloped grip, brushed face and
  ivory pointer. The baked centre “0” is retouched into a live numeric readout.
- **Compact, resizable editor.** Opens at 512 × 512 (half the 1024 × 1024 artwork)
  and resizes from 384 × 384 to 1024 × 1024 with a locked 1:1 aspect ratio.
- **Ready for GitHub and every desktop OS.** CMake presets, one-step build
  scripts, cross-platform CI, tests, documentation and embedded assets.

## The panel

| Active | Bypassed |
| :---: | :---: |
| ![Active at 0.0 dB](docs/screenshot.png) | ![Bypassed at −12.5 dB](docs/screenshot-bypassed.png) |

The compact default launch size:

<img src="docs/screenshot-compact.png" alt="LeGain compact editor at 512 × 512" width="512">

### Controls

| Action | Result |
| --- | --- |
| Drag the knob vertically, or turn the mouse wheel | Adjust gain from −60 dB to +60 dB |
| **Click the knob without dragging** | Toggle active / bypass |
| `Home` | Reset gain to 0 dB |
| `↑` / `↓` / `←` / `→` | Step gain by 1 dB (hold `Shift` for 0.1 dB) |
| `Page Up` / `Page Down` | Step gain by 6 dB |
| `Space` or `Return` | Toggle active / bypass |

The host exposes two automatable parameters: **Gain** (`-60.0 dB` … `+60.0 dB`)
and **Active** (`Active` / `Bypassed`). Everything, including the bypass state,
is stored in the plug-in state.

## Build from source

Requirements: CMake 3.22+, a C++20 compiler and JUCE 9.0.7. If `JUCE_DIR` is not
set and a JUCE tree exists at `~/JUCE` (or `%USERPROFILE%\JUCE`), CMake uses it;
otherwise it fetches JUCE 9.0.7 automatically.

```bash
# Linux   → VST3 + Standalone (add LV2 with linux-lv2)
./Scripts/build-linux.sh

# macOS   → VST3 + AU + Standalone (universal)
./Scripts/build-macos.sh

# Windows → VST3 + Standalone (from PowerShell)
.\Scripts\build-windows.ps1
```

Or drive CMake directly:

```bash
cmake --preset linux-ninja        # macos-ninja / windows-ninja on those systems
cmake --build --preset linux-ninja --parallel
ctest --preset linux-ninja --output-on-failure
```

Full prerequisites, manual commands, install locations, preview rendering and
troubleshooting are in **[docs/BUILDING.md](docs/BUILDING.md)**.
How to use the plug-in is in **[docs/MANUAL.md](docs/MANUAL.md)**.

## Project layout

```text
LeGain/
├── Assets/                 Embedded panel bitmap, brand artwork, fonts, sources
├── Source/
│   ├── PluginProcessor.*   APVTS, state, bus layout, audio callbacks
│   ├── PluginEditor.*      Resizable square editor around the design canvas
│   ├── Parameters.*        Parameter IDs, ranges, formatting and parsing
│   ├── Version.h           Product, company and plug-in metadata
│   ├── dsp/GainEngine.*    Linked gain, dB-domain ramp, bypass cross-fade
│   └── ui/
│       ├── Theme.*         Layout constants, palette, fonts, vector helpers
│       ├── KnobComponent.* Vector rotary knob and click-vs-drag gesture logic
│       ├── LedIndicator.*  Animated amber pilot lamp
│       └── MainPanel.*     Skin, live readout and brand lock-up at 1024 × 1024
├── Tests/SmokeTests.cpp    DSP, state, editor, gesture and keyboard tests
├── Tools/
│   ├── PreviewRender.cpp   Off-screen screenshot / preview renderer
│   └── prepare_assets.py   Reproducible panel bitmap preparation
├── Scripts/                Linux, macOS and Windows build scripts
├── docs/                   Build guide, user manual and screenshots
├── CMakeLists.txt          JUCE plug-in target + preview + tests
├── CMakePresets.json       Per-platform configure, build and test presets
└── .github/workflows/      GitHub Actions CI for Linux, macOS and Windows
```

## Build outputs

| Platform | Formats | Location under `build/` |
| --- | --- | --- |
| Linux | VST3, Standalone, optional LV2 | `linux/LeGain_artefacts/Release/` |
| macOS | VST3, AU, Standalone | `macos/…/Release/` or `macos-universal/…/Release/` |
| Windows | VST3, Standalone | `windows-ninja/…/Release/` or `windows/…/Release/` |

## Tests and previews

`LeGainTests` checks parameter metadata and defaults, bit-exact settled bypass,
gain accuracy at −60/0/+60 dB, stereo linking, click-free gain and bypass ramps,
extreme-setting stability, state round trips, editor geometry and assets, knob
click-vs-drag gestures, lamp synchronization and keyboard control.

```bash
ctest --preset linux-ninja --output-on-failure
# Headless Linux:
xvfb-run -a ctest --preset linux-ninja --output-on-failure
```

With the `linux-preview` preset (or `dev` / `windows-ninja-dev`), render the
editor without opening a window:

```bash
./Scripts/build-linux.sh linux-preview
./build/linux-preview/LeGainPreview_artefacts/Release/LeGainPreview docs/screenshot.png 1.0
./build/linux-preview/LeGainPreview_artefacts/Release/LeGainPreview docs/screenshot-bypassed.png 1.0 --gain -12.5 --bypassed
./build/linux-preview/LeGainPreview_artefacts/Release/LeGainPreview docs/screenshot-compact.png 1.0 --compact --gain 6
```

## Artwork, brand and licences

- Panel artwork: the supplied `Gain_skin.jpeg`, preserved as
  `Assets/artwork/Gain_skin.jpg`. `Tools/prepare_assets.py` produces the embedded
  `Assets/LeGainPanel.png` by removing only the printed centre “0” so the live
  readout can replace it. All other pixels come from the supplied photo.
- Brand logo: the supplied `onctom_logo.png` is included unchanged as
  `Assets/onctom_logo.png`. The transparent `onctom_lockup.png` shown in the
  plug-in is derived from that mark and wordmark, and `onctom_icon.png` is the
  plug-in icon used for builds.
- Fonts: Barlow Semi Condensed Medium/SemiBold, SIL Open Font License 1.1
  (`Assets/fonts/OFL.txt`).
- Framework: [JUCE](https://juce.com/) 9.0.7.
- Project code: MIT, see [LICENSE](LICENSE).

Company metadata is **oncTom**; the plug-in name is **LeGain**.
