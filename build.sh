#!/bin/bash
# Re-Tune — one-step build & install for macOS.
# Builds the VST3 (and AU) and installs them into ~/Library/Audio/Plug-Ins.
set -e
cd "$(dirname "$0")"

say() { printf "\n\033[1;36m==> %s\033[0m\n" "$1"; }

# 1. Apple's Command Line Tools (compiler)
if ! xcode-select -p >/dev/null 2>&1; then
    say "Installing Apple Command Line Tools — click 'Install' in the window that appears."
    xcode-select --install || true
    echo "When that install finishes, run this script again."
    exit 1
fi

# 2. CMake (uses yours if installed, otherwise a private copy inside this folder)
if command -v cmake >/dev/null 2>&1; then
    CMAKE=cmake
else
    if [ ! -x .tools/bin/cmake ]; then
        say "Fetching CMake (one-time, stays inside this folder)"
        python3 -m venv .tools
        .tools/bin/pip install --quiet --upgrade pip
        .tools/bin/pip install --quiet cmake
    fi
    CMAKE="$PWD/.tools/bin/cmake"
fi

# 3. Build (first run also downloads the JUCE framework, ~a few minutes)
say "Configuring"
"$CMAKE" -S . -B build -DCMAKE_BUILD_TYPE=Release

say "Building Re-Tune (VST3 + AU) — this takes a few minutes the first time"
"$CMAKE" --build build --config Release -j "$(sysctl -n hw.ncpu)"

# 4. Install (the build already copied them; make sure they're signed for local use)
# remove any earlier build under the old name (SnapTune)
rm -rf "$HOME/Library/Audio/Plug-Ins/VST3/SnapTune.vst3" "$HOME/Library/Audio/Plug-Ins/Components/SnapTune.component"

VST3="$HOME/Library/Audio/Plug-Ins/VST3/Re-Tune.vst3"
AU="$HOME/Library/Audio/Plug-Ins/Components/Re-Tune.component"
for p in "$VST3" "$AU"; do
    if [ -d "$p" ]; then
        xattr -cr "$p" 2>/dev/null || true
        codesign --force --deep --sign - "$p" >/dev/null 2>&1 || true
    fi
done
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true   # refresh macOS's AU list

if [ -d "$VST3" ]; then
    say "Done! Installed:"
    echo "   $VST3"
    [ -d "$AU" ] && echo "   $AU"
    echo
    echo "Now open Ableton Live and rescan plug-ins (see README)."
else
    echo "Build finished but the plug-in wasn't found in ~/Library/Audio/Plug-Ins/VST3."
    echo "Look in: build/ReTune_artefacts/Release/VST3/"
    exit 1
fi
