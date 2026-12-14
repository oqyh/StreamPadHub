#!/usr/bin/env bash
# Linux cross-build of the same Windows x64 packages as build.bat.
set -euo pipefail
cd "$(dirname "$0")"
folder=VoiceMeeter
source=src/plugin.c
manifest=plugin.json
compiler=mingw
for option in "$@"; do
    case "$option" in
        --mingw) compiler=mingw ;;
        --zig) compiler=zig ;;
        --example) folder=StudioControls; source=Example/plugin.c; manifest=Example/plugin.json ;;
        *) echo "Usage: bash build.sh [--mingw or --zig] [--example]" >&2; exit 2 ;;
    esac
done
mkdir -p obj release
work=$(mktemp -d obj/build-XXXXXXXX)
trap 'rm -rf -- "$work"' EXIT
target="release/$folder"
if [[ $compiler == zig ]]; then
    cc=(zig cc -target x86_64-windows-gnu)
else
    cc=("${CC:-x86_64-w64-mingw32-gcc}" -static)
    [[ $("${cc[0]}" -dumpmachine) == x86_64-w64-mingw32 ]] || { echo 'Use MinGW-w64 x64.' >&2; exit 1; }
fi
"${cc[@]}" -std=c11 -O2 -shared -s "$source" -o "$work/StreamPadPlugin.dll" -lshlwapi -ladvapi32
cp "$manifest" "$work/plugin.json"
mkdir -p "$target"
if [[ -f PLUGIN-LICENSE.md ]]; then cp PLUGIN-LICENSE.md "$target/"; fi
if [[ $folder == VoiceMeeter ]]; then cp LICENSE.md README.md assets/{mixer.png,toggle.png,active.gif,muted.gif,music-on.gif,music-off.gif,speaker-on.gif,speaker-off.gif} "$target/"; fi
mv -f "$work/StreamPadPlugin.dll" "$work/plugin.json" "$target/"
echo "Built $target"
