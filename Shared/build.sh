#!/usr/bin/env bash
# Linux cross-build of the same Windows x64 packages as build.bat.
set -euo pipefail
folder="$(basename "$PWD")"
source=src/plugin.c
manifest=plugin.json
compiler=mingw
for option in "$@"; do
    case "$option" in
        --mingw) compiler=mingw ;;
        --zig) compiler=zig ;;
        *) echo "Usage: bash build.sh [--mingw or --zig]" >&2; exit 2 ;;
    esac
done
mkdir -p obj release
work=$(mktemp -d obj/build-XXXXXXXX)
stage="$work/package"
target="release/$folder"
cleanup() {
    if [[ -d "$work/previous" && ! -e "$target" ]]; then
        mv "$work/previous" "$target" || { echo "Previous package kept in $work/previous" >&2; return; }
    fi
    rm -rf -- "$work"
}
trap cleanup EXIT
mkdir "$stage"
if [[ $compiler == zig ]]; then
    cc=(zig cc -target x86_64-windows-gnu)
else
    if [[ -z "${CC:-}" ]] && ! command -v x86_64-w64-mingw32-gcc >/dev/null; then CC=x86_64-w64-mingw32-gcc-posix; fi
    cc=("${CC:-x86_64-w64-mingw32-gcc}" -static)
    [[ $("${cc[0]}" -dumpmachine) == x86_64-w64-mingw32 ]] || { echo 'Use MinGW-w64 x64.' >&2; exit 1; }
fi
"${cc[@]}" -std=c11 -O2 -shared -s "$source" -o "$work/StreamPadPlugin.dll" -lshlwapi -ladvapi32 -lwinhttp -lcrypt32 -lbcrypt -lgdi32 -luser32 -lshell32
mv "$work/StreamPadPlugin.dll" "$stage/StreamPadPlugin.dll"
"${HOSTCC:-cc}" -std=gnu11 -O2 ../Shared/SDK/Package.c ../Shared/SDK/vendor/cJSON.c -lm -o "$work/pack"
cp "$manifest" "$stage/plugin.json"
"$work/pack" "$stage/plugin.json" "$stage"
if [[ -e "$target" ]]; then
    [[ -f "$target/plugin.json" && -f "$target/StreamPadPlugin.dll" && ! -L "$target" ]] || { echo "Unexpected output folder: $target" >&2; exit 1; }
    mv "$target" "$work/previous"
fi
mv "$stage" "$target"
echo "Built $target"
if [[ -d "$target/images" ]]; then echo "Artwork: $target/images"; fi
