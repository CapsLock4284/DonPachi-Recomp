#!/bin/bash
# ROM-free ARM64 video compositor test and benchmark.
# license:BSD-3-Clause
set -euo pipefail
cd "$(dirname "$0")/.."
[[ $(uname -s) == Darwin && $(uname -m) == arm64 ]] || { echo 'Run on Apple Silicon macOS.' >&2; exit 1; }
root="$PWD"
git submodule update --init --recursive
if ! git -C runtime apply --reverse --check "$root/macos/video-neon.patch" 2>/dev/null; then
  git -C runtime apply --check "$root/macos/video-neon.patch"
  git -C runtime apply "$root/macos/video-neon.patch"
fi
mkdir -p build
out="$(mktemp -d "$root/build/neon-test.XXXXXX")"
flags=(-O3 -DNDEBUG -arch arm64 -std=gnu11 -I runtime/include -I runtime/src)
clang "${flags[@]}" -DCAVE_DISABLE_MAC_NEON \
  -Dvideo_set_dim=baseline_video_set_dim \
  -Dvideo_draw=baseline_video_draw \
  -Dvideo_draw_planes=baseline_video_draw_planes \
  -Dvideo_latch_sprites=baseline_video_latch_sprites \
  -Dvideo_compose=baseline_video_compose \
  -Dvideo_rotated=baseline_video_rotated \
  -c runtime/src/video.c -o "$out/video-scalar.o"
objects=()
for src in machine video rom_set inflate cheats sound free_play boards/donpachi; do
  obj="$out/${src##*/}.o"
  clang "${flags[@]}" -c "runtime/src/$src.c" -o "$obj"
  objects+=("$obj")
done
ar rcs "$out/runtime.a" "${objects[@]}"
clang "${flags[@]}" macos/neon-benchmark.c "$out/video-scalar.o" "$out/runtime.a" -lm -o "$out/neon-benchmark"
"$out/neon-benchmark"
