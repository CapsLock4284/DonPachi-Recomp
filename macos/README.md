# DonPachi on Apple Silicon

This build produces a native macOS ARM64 application from the same US ROM set and decompiled C as the Windows and Linux builds. It uses SDL2-compat with SDL3; the automatic accelerated renderer selected Metal on the Mac tested. The bundle includes both SDL libraries, so the resulting app does not depend on Homebrew at runtime.

## Build locally

Install Xcode Command Line Tools if needed (`xcode-select --install`), then install the build dependencies:

```sh
brew install cmake ninja python sdl2-compat sdl3
git clone --recursive https://github.com/CapsLock4284/DonPachi-Recomp.git
cd DonPachi-Recomp
bash macos/build.sh /path/to/donpachi.zip
open build/macos-package/DonPachi.app
```

Supply your own US ROM set. The build translates the arcade program locally, then compiles and packages the application. On first launch the existing ROM importer is used if no extracted game data is available. The application stores game data, settings and saves in `~/Library/Application Support/DonPachi/`, outside the signed bundle.

The bundle is signed ad hoc for local use, not notarized. The minimum macOS version is derived from the compiled executable and bundled libraries; the tested build requires macOS 27.2 or newer. No ROM, generated C, extracted game data or game executable is included in this repository.

The Linux/Windows update check is disabled on macOS until there is an appropriate macOS update package. The app's files kept outside the bundle and the NEON compositor are part of Cave68kSDK (the `runtime` submodule), so every Cave Recomp port has them.

## ARM64 NEON

The per-layer video compositor (Cave68kSDK's `video_compose`) processes four packed pixels at a time with ARM NEON intrinsics on any 64-bit ARM build; `-DCAVE_DISABLE_NEON` leaves it out. The existing scalar path is retained for other platforms and the remaining pixels. Game logic, timing, audio and the original rotation routine are unchanged.

Run the ROM-free composition regression test and benchmark on Apple Silicon:

```sh
bash macos/test-neon.sh
```

The test compares the scalar and vector implementations pixel by pixel, including non-multiple-of-four lengths. It reports the median of five alternating measurements. This is a microbenchmark of the compositor, not a whole-game frame rate.

## Validation

Tested on an Apple M1 Pro running macOS 27.3. Native ARM64 executable, Metal rendering and bundled SDL libraries verified. A 3,600-frame US-ROM regression run with recorded input produced byte-identical state hashes, WAV output and two sampled images versus the scalar build. The Japanese version, physical controller play and a full playthrough have not been verified. Windows and Linux were not retested on this Mac; their existing build paths are left intact.

Thanks to CapsLock4284 and the original arcade-decomp and Cave68kSDK contributors for making this possible.
