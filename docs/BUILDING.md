# Building LeGain

LeGain is a standard CMake project built on JUCE 9.0.7. It can produce a VST3
plug-in and a Standalone application on Linux, macOS and Windows, plus an AU
plug-in on macOS and an optional LV2 plug-in on Linux.

## 1. Requirements

| Tool | Minimum / tested | Notes |
| --- | --- | --- |
| CMake | 3.22 (tested with 3.31) | Presets require CMake 3.22+ |
| Compiler | C++20 | GCC 11+, Clang 14+ or MSVC 2022 |
| JUCE | 9.0.7 | Local tree via `JUCE_DIR`, `~/JUCE`, or fetched automatically |
| Ninja | Any recent version | Needed for `*-ninja` presets; optional for VS / Xcode generators |
| Git | Any | Only needed when CMake fetches JUCE |

### Linux

Tested on Ubuntu 24.04 with GCC 14. Install the build dependencies with:

```bash
sudo apt-get update
sudo apt-get install -y \
  build-essential cmake ninja-build pkg-config git \
  libasound2-dev libfreetype-dev libfontconfig1-dev \
  libx11-dev libxext-dev libxinerama-dev libxrandr-dev \
  libxcursor-dev libxcomposite-dev libxrender-dev libgl1-mesa-dev \
  libgtk-3-dev xvfb
```

`xvfb` is only required on headless machines: the test executable creates GUI
components and therefore needs an X/Wayland display (or Xvfb).

### macOS

- macOS 11 or newer (the deployment target is set to 11.0).
- Xcode or the Xcode Command Line Tools with a C++20 toolchain.
- CMake 3.22+; install Ninja (`brew install ninja`) for the `macos-ninja`
  preset. The default `macos-universal` preset uses the Xcode generator and does
  not need Ninja.

The project builds VST3, AU (`kAudioUnitType_Effect`) and Standalone targets.

### Windows

- Windows 10/11 x64.
- Visual Studio 2022 (Community or Build Tools) with the **Desktop development
  with C++** workload and a Windows 10/11 SDK.
- CMake 3.22+ and optionally Ninja (`winget install Ninja-build.Ninja`).

Run the PowerShell script from a normal PowerShell window: it locates Visual
Studio with `vswhere`, enters the x64 developer environment when necessary and
falls back to the Visual Studio generator if Ninja is unavailable.

```powershell
.\Scripts\build-windows.ps1
```

If script execution is disabled on your machine:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\build-windows.ps1
```

## 2. How CMake finds JUCE

`CMakeLists.txt` resolves JUCE in this order:

1. The CMake cache variable `JUCE_DIR` (or environment variable `JUCE_DIR`):
   `-DJUCE_DIR=/path/to/JUCE`.
2. `~/JUCE` on Linux/macOS, or `%USERPROFILE%\JUCE` on Windows, when present.
3. Otherwise a shallow `FetchContent` checkout of JUCE tag **9.0.7** from
   GitHub. This requires network access and Git.

To force the FetchContent route, pass `-DJUCE_DIR=` (empty) on the configure
command line after deleting the build directory.

## 3. One-step build scripts

### Linux

```bash
./Scripts/build-linux.sh                  # linux-ninja: VST3 + Standalone + tests
./Scripts/build-linux.sh linux-lv2        # also builds LV2
./Scripts/build-linux.sh linux-preview    # also builds the preview renderer
```

Artefacts live under `build/linux/LeGain_artefacts/Release/` (or the matching
`build/linux-lv2`, `build/linux-preview` directory):

```text
VST3/LeGain.vst3
Standalone/LeGain
LV2/LeGain.lv2            # linux-lv2 only
```

The script runs the test suite at the end. If neither `DISPLAY` nor
`WAYLAND_DISPLAY` is set it automatically wraps `ctest` in `xvfb-run -a`.

### macOS

```bash
./Scripts/build-macos.sh                  # macos-universal: VST3 + AU + Standalone, universal binary
./Scripts/build-macos.sh macos-ninja      # Apple Silicon release build (Ninja, faster)
```

Artefacts live under `build/macos-universal/LeGain_artefacts/Release/` or
`build/macos/LeGain_artefacts/Release/`:

```text
VST3/LeGain.vst3
AU/LeGain.component
Standalone/LeGain.app
```

### Windows

```powershell
.\Scripts\build-windows.ps1                              # windows-ninja (Release)
.\Scripts\build-windows.ps1 -Preset windows-ninja-dev    # Debug + preview + tests
.\Scripts\build-windows.ps1 -Preset windows-vs2022       # Visual Studio 17 2022
.\Scripts\build-windows.ps1 -Preset windows-ninja -JuceDir C:\JUCE
```

Artefacts live under `build/windows-ninja/LeGain_artefacts/Release/`, or
`build/windows/LeGain_artefacts/Release/` for the Visual Studio generator:

```text
VST3/LeGain.vst3
Standalone/LeGain.exe
```

## 4. Manual CMake commands

The same steps can be run by hand. Pick the preset for your operating system.

```bash
# Linux
cmake --preset linux-ninja
cmake --build --preset linux-ninja --parallel
ctest --preset linux-ninja --output-on-failure

# macOS (Apple Silicon, Ninja)
cmake --preset macos-ninja
cmake --build --preset macos-ninja --parallel
ctest --preset macos-ninja --output-on-failure

# Windows (Ninja + MSVC, from a Developer PowerShell)
cmake --preset windows-ninja
cmake --build --preset windows-ninja --parallel
ctest --preset windows-ninja --output-on-failure
```

On a headless Linux machine:

```bash
xvfb-run -a ctest --preset linux-ninja --output-on-failure
```

### Presets

| Preset | Generator | Build type | Formats / extras | Binary dir |
| --- | --- | --- | --- | --- |
| `dev` | Ninja | Debug | Tests + preview renderer | `build/dev` |
| `linux-ninja` | Ninja | Release | VST3, Standalone, tests | `build/linux` |
| `linux-lv2` | Ninja | Release | + LV2 | `build/linux-lv2` |
| `linux-preview` | Ninja | Release | + preview renderer | `build/linux-preview` |
| `macos-ninja` | Ninja | Release | VST3, AU, Standalone (arm64), tests | `build/macos` |
| `macos-universal` | Xcode | Release | VST3, AU, Standalone (arm64 + x86_64), tests | `build/macos-universal` |
| `windows-ninja` | Ninja | Release | VST3, Standalone, tests | `build/windows-ninja` |
| `windows-ninja-dev` | Ninja | Debug | Tests + preview renderer | `build/windows-ninja-dev` |
| `windows-vs2022` | Visual Studio 17 2022 | Release | VST3, Standalone, tests | `build/windows` |

Platform presets are guarded in `CMakePresets.json`, so listing presets on a
different OS is harmless.

### Options

| Option | Default | Effect |
| --- | --- | --- |
| `LEGAIN_BUILD_TESTS` | `ON` | Builds `LeGainTests` and registers it with CTest |
| `LEGAIN_BUILD_PREVIEW` | `OFF` | Builds `LeGainPreview`, the off-screen PNG renderer |
| `LEGAIN_ENABLE_LV2` | `OFF` | Adds LV2 on Linux (`linux-lv2` enables it) |
| `JUCE_DIR` | auto | Path to a local JUCE 9.0.7 source tree |

A fully custom build:

```bash
cmake -S . -B build/custom -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DLEGAIN_BUILD_TESTS=ON \
  -DLEGAIN_BUILD_PREVIEW=ON \
  -DLEGAIN_ENABLE_LV2=ON \
  -DJUCE_DIR="$HOME/JUCE"
cmake --build build/custom --parallel
xvfb-run -a ctest --test-dir build/custom --output-on-failure
```

## 5. Running and installing

### Standalone

```bash
./build/linux/LeGain_artefacts/Release/Standalone/LeGain
open build/macos-universal/LeGain_artefacts/Release/Standalone/LeGain.app
.\build\windows-ninja\LeGain_artefacts\Release\Standalone\LeGain.exe
```

### Plug-in folders

Copy the built bundles into your user plug-in folder and rescan in your DAW:

| Platform | VST3 | Other |
| --- | --- | --- |
| Linux | `~/.vst3/LeGain.vst3` | `~/.lv2/LeGain.lv2` for LV2 |
| macOS | `~/Library/Audio/Plug-Ins/VST3/LeGain.vst3` | `~/Library/Audio/Plug-Ins/Components/LeGain.component` for AU |
| Windows | `C:\Program Files\Common Files\VST3\LeGain.vst3` | — |

On Windows the copy usually needs an elevated Explorer or PowerShell session.

## 6. Tests

`LeGainTests` is a self-contained console executable (no external test
framework). It covers:

- parameter names, labels, range, step, defaults, formatting and parsing;
- exact dry passthrough with settled bypass, including mid-stream bypass;
- gain accuracy at −60, −12, 0, +12 and +60 dB;
- stereo linking and identical per-sample gain on both channels;
- 20 ms click-free gain ramping and 6 ms bypass cross-fades;
- gain changes made during bypass being applied on re-activation;
- finite, bounded output under extreme settings at 192 kHz;
- state round trip and rejection of corrupt state;
- editor launch size (512 × 512), design canvas, knob/lamp coordinates, embedded
  assets, aspect-ratio constraint and resize scaling;
- knob click (toggles bypass without changing gain) vs. drag (changes gain
  without toggling), lamp brightness synchronization and keyboard control.

```bash
ctest --preset linux-ninja --output-on-failure
# or run the binary directly:
./build/linux-preview/LeGainTests_artefacts/Release/LeGainTests
```

GUI components are created inside the test binary, so a display connection is
required. On CI and headless Linux use `xvfb-run -a`.

## 7. Rendering documentation screenshots

Build the preview preset, then run `LeGainPreview`:

```bash
./Scripts/build-linux.sh linux-preview

preview=./build/linux-preview/LeGainPreview_artefacts/Release/LeGainPreview
$preview docs/screenshot.png 1.0
$preview docs/screenshot-bypassed.png 1.0 --gain -12.5 --bypassed
$preview docs/screenshot-compact.png 1.0 --compact --gain 6
```

Usage:

```text
LeGainPreview [output.png] [scale] [--compact] [--bypassed] [--gain DB] [--hover]
```

- `output.png` is resolved relative to the current working directory.
- `scale` is between 0.5 and 2.0 and multiplies the chosen editor size.
- `--compact` uses the 512 × 512 opening size; without it the 1024 × 1024
  artwork size is used.
- `--bypassed` snaps the lamp and readout to the bypassed appearance.
- `--hover` gives the knob keyboard focus so its focus halo is rendered.

## 8. Regenerating the panel bitmap (optional)

`Assets/LeGainPanel.png` is already committed and embedded by CMake. It is
produced from the supplied `Assets/artwork/Gain_skin.jpg` by removing the baked
printed “0” label so the live readout can occupy that spot. To regenerate it
(Python 3 with Pillow and NumPy):

```bash
python3 Tools/prepare_assets.py
```

The script does not modify the rest of the photograph. The original is kept
unchanged in `Assets/artwork/Gain_skin.jpg`.

## 9. Continuous integration

`.github/workflows/build.yml` builds and runs the tests on every push to `main`
and every pull request:

- **Linux** (`ubuntu-24.04`): installs the packages above and runs
  `./Scripts/build-linux.sh linux-ninja` (the script uses `xvfb-run` because the
  runner has no display).
- **macOS** (`macos-14`): runs `./Scripts/build-macos.sh macos-ninja`.
- **Windows** (`windows-2022`): runs
  `.\Scripts\build-windows.ps1 -Preset windows-vs2022`.

Each job uploads its built VST3/Standalone (and AU on macOS) as a workflow
artefact.

## 10. Troubleshooting

**`Could not find a package configuration file provided by "JUCE"`** — this
project adds JUCE as a subdirectory, so this usually means `JUCE_DIR` points to
an incomplete tree. Point it at the JUCE source root containing
`CMakeLists.txt`, or unset it so CMake fetches JUCE 9.0.7.

**Tests fail immediately with a display/X11 error** — run them under a virtual
display:

```bash
xvfb-run -a ctest --preset linux-ninja --output-on-failure
```

**CMake cannot find ALSA / FreeType / X11 headers on Linux** — install the
`-dev` packages from section 1 and reconfigure in a fresh build directory.

**No LV2 bundle on Linux** — LV2 is opt-in. Use `./Scripts/build-linux.sh
linux-lv2` or configure with `-DLEGAIN_ENABLE_LV2=ON`.

**Windows cannot find `cl.exe` or `ninja.exe`** — let
`Scripts/build-windows.ps1` find Visual Studio for you, or run the commands
from a Developer PowerShell for VS 2022. If Ninja is installed but the script
still cannot see MSVC, install the “Desktop development with C++” workload.

**Stale build after changing presets or JUCE path** — delete that build
directory and reconfigure, for example `rm -rf build/linux`.
