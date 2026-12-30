#!/usr/bin/env bash
#
# Configures, builds and tests LeGain on macOS (VST3, AU and Standalone).
#
#   ./Scripts/build-macos.sh                    # universal release build (Xcode)
#   ./Scripts/build-macos.sh macos-ninja        # Apple Silicon release build
#   ./Scripts/build-macos.sh macos-universal    # universal release build (Xcode)
#
set -euo pipefail

preset="${1:-macos-universal}"
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root"

case "$preset" in
    macos-ninja)     binaryDir="build/macos"; configDir="Release" ;;
    macos-universal) binaryDir="build/macos-universal"; configDir="Release" ;;
    *)
        echo "Unknown preset '$preset'. Use one of: macos-ninja, macos-universal." >&2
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
ctest --preset "$preset" --output-on-failure

echo "==> Done. Artefacts live in $binaryDir/LeGain_artefacts/$configDir/"
echo "    VST3:       $binaryDir/LeGain_artefacts/$configDir/VST3/LeGain.vst3"
echo "    AU:         $binaryDir/LeGain_artefacts/$configDir/AU/LeGain.component"
echo "    Standalone: $binaryDir/LeGain_artefacts/$configDir/Standalone/LeGain.app"
