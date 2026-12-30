#!/usr/bin/env bash
#
# Configures, builds and tests LeGain on Linux.
#
#   ./Scripts/build-linux.sh                # release build (VST3 + Standalone + tests)
#   ./Scripts/build-linux.sh linux-ninja    # same, explicit preset
#   ./Scripts/build-linux.sh linux-lv2      # release build adding LV2
#   ./Scripts/build-linux.sh linux-preview  # release build with the preview renderer
#
set -euo pipefail

preset="${1:-linux-ninja}"
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root"

case "$preset" in
    linux-ninja)   binaryDir="build/linux" ;;
    linux-lv2)     binaryDir="build/linux-lv2" ;;
    linux-preview) binaryDir="build/linux-preview" ;;
    *)
        echo "Unknown preset '$preset'. Use one of: linux-ninja, linux-lv2, linux-preview." >&2
        exit 2
        ;;
esac

if [[ -z "${JUCE_DIR:-}" && -d "$HOME/JUCE" ]]; then
    export JUCE_DIR="$HOME/JUCE"
fi

echo "==> Configuring preset '$preset' (JUCE_DIR=${JUCE_DIR:-FetchContent})"
cmake --preset "$preset"

echo "==> Building"
cmake --build --preset "$preset" --parallel

echo "==> Running tests"
if [[ "$preset" == "linux-ninja" ]]; then
    testCmd=(ctest --preset "$preset" --output-on-failure)
else
    testCmd=(ctest --test-dir "$binaryDir" --output-on-failure)
fi

# The editor tests render JUCE components off-screen and need a display
# connection. Fall back to a virtual display on headless machines.
if [[ -z "${DISPLAY:-}" && -z "${WAYLAND_DISPLAY:-}" ]] && command -v xvfb-run >/dev/null 2>&1; then
    xvfb-run -a "${testCmd[@]}"
elif [[ -z "${DISPLAY:-}" && -z "${WAYLAND_DISPLAY:-}" ]]; then
    echo "No display found. Install xvfb (sudo apt install xvfb) or run inside a desktop session." >&2
    exit 1
else
    "${testCmd[@]}"
fi

echo "==> Done. Artefacts live in $binaryDir/LeGain_artefacts/Release/"
echo "    VST3:       $binaryDir/LeGain_artefacts/Release/VST3/LeGain.vst3"
echo "    Standalone: $binaryDir/LeGain_artefacts/Release/Standalone/LeGain"
if [[ "$preset" == "linux-lv2" ]]; then
    echo "    LV2:        $binaryDir/LeGain_artefacts/Release/LV2/LeGain.lv2"
fi
if [[ "$preset" == "linux-preview" ]]; then
    echo "    Preview:    $binaryDir/LeGainPreview_artefacts/Release/LeGainPreview"
fi
