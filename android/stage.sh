#!/usr/bin/env bash
# Stages what the APK carries from a CMake build for the android target (docs/build/android/README.md):
#   <build>/apk/lib/arm64-v8a  libmain.so, libSDL3.so, libMUniqueClientLibrary.so, without debug info but with their
#                              symbols, so that simpleperf names the functions
#   <build>/apk/assets         the game's content: Data, fonts, shaders, config.ini.template, the icon
# Usage: android/stage.sh [build-dir]   (default out/build/android-arm64)
set -euo pipefail

repo="$(cd "$(dirname "$0")/.." && pwd)"
build="$(cd "${1:-$repo/out/build/android-arm64}" && pwd)"
# The NDK the build used: its toolchain file is <ndk>/build/cmake/android.toolchain.cmake.
toolchain="$(sed -n 's/^CMAKE_TOOLCHAIN_FILE:[A-Z]*=//p' "$build/CMakeCache.txt")"
ndk="${ANDROID_NDK_HOME:-${toolchain%/build/cmake/android.toolchain.cmake}}"
strip_tool="$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip"
runtime="$build/src"
stage="$build/apk"

rm -rf "$stage"
mkdir -p "$stage/lib/arm64-v8a" "$stage/assets"

for library in libmain.so libSDL3.so libMUniqueClientLibrary.so; do
  found="$(find "$build" -name "$library" -not -path "*/apk/*" -not -path "*/dotnet_out/*" | head -n 1)"
  if [[ -z "$found" ]]; then
    echo "stage.sh: $library is missing from $build; build the android target first." >&2
    exit 1
  fi
  "$strip_tool" --strip-debug -o "$stage/lib/arm64-v8a/$library" "$found"
done

# The content, as the build copied it beside the game; the shop's download cache and per-user files are not content.
for folder in Data fonts shaders; do
  if [[ -d "$runtime/$folder" ]]; then
    cp -r "$runtime/$folder" "$stage/assets/"
  elif [[ -d "$repo/src/bin/$folder" ]]; then
    cp -r "$repo/src/bin/$folder" "$stage/assets/"
  fi
done

# The shipped defaults of config.ini and the window icon, read as content from the root.
for file in config.ini.template MuMainIcon.png; do
  if [[ -f "$runtime/$file" ]]; then
    cp "$runtime/$file" "$stage/assets/"
  fi
done
# A phone's defaults: VSync held the 60 Hz screen's frames to 60, 30 or 20 per second, so a frame a little over 33 ms
# waited for the next one, 20 fps; without it the game is held to 60 instead, to keep the phone cool.
if [[ -f "$stage/assets/config.ini.template" ]]; then
  # No language either: the game takes the phone's until the player chooses one.
  sed -i -e 's/^VSync=1/VSync=0/' -e 's/^FpsCap=-1/FpsCap=60/' -e '/^Locale=/d' "$stage/assets/config.ini.template"
fi

# Leftovers of the original client with Korean (CP949) names, which the game never opens and Gradle cannot hash: a
# backup model and a Windows shortcut.
LC_ALL=C find "$stage/assets" -name '*[^ -~]*' -print -delete

du -sh "$stage/lib" "$stage/assets"
