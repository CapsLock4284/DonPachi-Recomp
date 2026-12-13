#!/bin/bash
# Build and package DonPachi for macOS ARM64 using a locally supplied ROM.
# license:BSD-3-Clause
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
if [[ $# -lt 1 || $# -gt 2 ]]; then echo "Usage: $0 /path/to/donpachi.zip [output-directory]" >&2; exit 2; fi
[[ $(uname -s) == Darwin && $(uname -m) == arm64 ]] || { echo 'Run on Apple Silicon macOS.' >&2; exit 1; }
ROM="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
[[ -f "$ROM" ]] || { echo 'ROM not found.' >&2; exit 1; }
unzip -tq "$ROM"
OUT="${2:-$ROOT/build/macos-package}"
mkdir -p "$OUT"; OUT="$(cd "$OUT" && pwd)"
[[ ! -e "$OUT/DonPachi.app" ]] || { echo 'Output app already exists; choose a fresh directory.' >&2; exit 1; }
BREW="$(command -v brew)"
SDL2_ROOT="$($BREW --prefix sdl2-compat)"
SDL3_ROOT="$($BREW --prefix sdl3)"
PYTHON="${PYTHON:-python3}"
for tool in git cmake ninja clang install_name_tool otool vtool sips iconutil codesign; do
  command -v "$tool" >/dev/null || { echo "Missing tool: $tool" >&2; exit 1; }
done
VERSION="$(sed -n 's/^project(donpachi VERSION \([0-9][0-9.]*\) LANGUAGES C).*/\1/p' CMakeLists.txt)"
[[ -n "$VERSION" ]] || { echo 'Cannot read the project version from CMakeLists.txt.' >&2; exit 1; }

"$PYTHON" -c 'import sys; assert sys.version_info >= (3,10), "Python 3.10+ required"'
git submodule update --init --recursive
if git -C runtime apply --reverse --check "$ROOT/macos/runtime.patch" 2>/dev/null; then
  echo 'macOS runtime patch already applied.'
else
  git -C runtime apply --check "$ROOT/macos/runtime.patch"
  git -C runtime apply "$ROOT/macos/runtime.patch"
fi
if git -C runtime apply --reverse --check "$ROOT/macos/video-neon.patch" 2>/dev/null; then
  echo 'ARM64 NEON video patch already applied.'
else
  git -C runtime apply --check "$ROOT/macos/video-neon.patch"
  git -C runtime apply "$ROOT/macos/video-neon.patch"
fi
mkdir -p rom
if [[ -f rom/donpachi.zip ]]; then
  cmp -s "$ROM" rom/donpachi.zip || { echo 'A different ROM already exists in rom/donpachi.zip; use a clean checkout.' >&2; exit 1; }
else
  cp "$ROM" rom/donpachi.zip
fi
if [[ ${DONPACHI_REUSE_DECOMPILED:-0} == 1 && -f src/game/program.c ]]; then
  echo 'Reusing local generated code (same ROM archive).'
else
  "$PYTHON" tools/decompile.py
fi
cmake -S . -B build/macos -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 -DSDL2_DIR="$SDL2_ROOT/lib/cmake/SDL2" -DCMAKE_PREFIX_PATH="$($BREW --prefix)"
cmake --build build/macos --target donpachi donpachi_headless -j "${JOBS:-4}"
BIN="$ROOT/build/bin-darwin/donpachi"
STAGE="$(mktemp -d "$OUT/.stage.XXXXXX")"
APP="$STAGE/DonPachi.app"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Frameworks" "$APP/Contents/Resources/Licenses"
cp "$BIN" "$APP/Contents/MacOS/DonPachi"
cp -L "$SDL2_ROOT/lib/libSDL2-2.0.0.dylib" "$APP/Contents/Frameworks/libSDL2-2.0.0.dylib"
cp -L "$SDL3_ROOT/lib/libSDL3.0.dylib" "$APP/Contents/Frameworks/libSDL3.dylib"
chmod u+w "$APP/Contents/Frameworks/"*.dylib
LINKED_SDL="$(otool -L "$BIN" | awk '/libSDL2-2.0.0.dylib/{print $1; exit}')"
[[ -n "$LINKED_SDL" ]] || { echo 'SDL2 link not found.' >&2; exit 1; }
install_name_tool -change "$LINKED_SDL" @executable_path/../Frameworks/libSDL2-2.0.0.dylib "$APP/Contents/MacOS/DonPachi"
install_name_tool -id @rpath/libSDL2-2.0.0.dylib "$APP/Contents/Frameworks/libSDL2-2.0.0.dylib"
install_name_tool -id @rpath/libSDL3.dylib "$APP/Contents/Frameworks/libSDL3.dylib"
cp ports/sdl2/release/gamecontrollerdb.txt "$APP/Contents/Resources/"
cp ports/sdl2/release/{NOTICES.txt,gamecontrollerdb-LICENSE.txt,README.txt} "$APP/Contents/Resources/Licenses/"
cp "$SDL2_ROOT/LICENSE.txt" "$APP/Contents/Resources/Licenses/SDL2-compat.txt"
cp "$SDL3_ROOT/LICENSE.txt" "$APP/Contents/Resources/Licenses/SDL3.txt"
cp runtime/port/third_party/libchdr/LICENSE.txt "$APP/Contents/Resources/Licenses/libchdr.txt"
cp runtime/port/third_party/libchdr/deps/zstd-1.6.0/LICENSE "$APP/Contents/Resources/Licenses/zstd.txt"
cp runtime/LICENSE "$APP/Contents/Resources/Licenses/Cave68kSDK.txt"
cp runtime/LICENSE.tmnt-runtime "$APP/Contents/Resources/Licenses/tmntarcade-runtime.txt"
cp runtime/port/fonts/OFL-ChakraPetch.txt "$APP/Contents/Resources/Licenses/ChakraPetch-OFL.txt"
cp CHANGELOG.md "$APP/Contents/Resources/CHANGELOG.md"
cp ports/sdl2/release/music-README.txt "$APP/Contents/Resources/music-README.txt"
"$PYTHON" - "$APP" "$VERSION" <<'PY'
import plistlib, subprocess, sys
from pathlib import Path
app=Path(sys.argv[1])
version=sys.argv[2]
files=[app/'Contents/MacOS/DonPachi',*sorted((app/'Contents/Frameworks').glob('*.dylib'))]
versions=[]
for f in files:
    text=subprocess.check_output(['vtool','-show-build',str(f)],text=True)
    versions += [line.split()[1] for line in text.splitlines() if line.strip().startswith('minos ')]
minimum=max(versions,key=lambda v:tuple(map(int,v.split('.'))))
(app/'Contents/Info.plist').write_bytes(plistlib.dumps({'CFBundleName':'DonPachi','CFBundleDisplayName':'DonPachi','CFBundleExecutable':'DonPachi','CFBundleIdentifier':'org.donpachi.recomp','CFBundlePackageType':'APPL','CFBundleShortVersionString':version,'CFBundleVersion':version,'CFBundleIconFile':'DonPachi.icns','LSMinimumSystemVersion':minimum,'LSApplicationCategoryType':'public.app-category.arcade-games','NSHighResolutionCapable':True,'NSHumanReadableCopyright':'DonPachi © 1995 CAVE / Atlus; recompilation project by CapsLock4284.'}))
PY
ICONSET="$STAGE/DonPachi.iconset"; mkdir "$ICONSET"
for sz in 16 32 128 256 512; do
  sips -z "$sz" "$sz" ports/sdl2/icon/donpachi.png --out "$ICONSET/icon_${sz}x${sz}.png" >/dev/null
  double=$((sz*2)); sips -z "$double" "$double" ports/sdl2/icon/donpachi.png --out "$ICONSET/icon_${sz}x${sz}@2x.png" >/dev/null
done
iconutil -c icns "$ICONSET" -o "$APP/Contents/Resources/DonPachi.icns"
codesign --force --sign - "$APP/Contents/Frameworks/libSDL3.dylib"
codesign --force --sign - "$APP/Contents/Frameworks/libSDL2-2.0.0.dylib"
codesign --force --sign - "$APP"
codesign --verify --deep --strict "$APP"
plutil -lint "$APP/Contents/Info.plist"
mv "$APP" "$OUT/DonPachi.app"
echo "App built: $OUT/DonPachi.app"
echo 'First launch: supply your own ROM via the ROM drop window.'
echo 'This is a local, ad-hoc signed build, not a notarized or official release.'
