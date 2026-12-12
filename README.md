<p align="center"><img src="ports/sdl2/icon/donpachi.png" width="96" alt="DonPachi Recomp icon"></p>

# DonPachi Recomp

*A huge thank you to [cheviman](https://github.com/cheviman), author of
[arcade-decomp](https://github.com/cheviman/arcade-decomp): without it, this project would never have started.*

A native Windows, Linux and macOS (Apple Silicon) port of Cave's 1995 arcade shooter **DonPachi** (US version), made by decompiling the
arcade board's 68000 program into C and running it on a model of the Cave hardware. No emulator: the game's own logic
runs natively, frame for frame the same as the arcade original.

**This repository contains no game data.** You need your own copy of the arcade ROM set (MAME's `donpachi.zip`).
The game reads its graphics, sound and data from it.

## The arcade's slowdown, exactly

In DonPachi, slowdown is part of the game. When the screen fills with bullets, the board's 16 MHz 68000 can't finish
a frame's work before the screen refreshes, so the game waits a frame and everything slows for a moment. Players
lean on it to thread the densest patterns, and the boss fights feel different without it.

A native port normally runs the game's code in no time at all, so it never slows down. DonPachi Recomp puts the
slowdown back the way the board makes it:

- **Every instruction counts its time.** The decompiled C carries each 68000 instruction's cycle count, including the
  ones that depend on their data (multiplies, divides, shifts) and on which way a branch goes.
- **The VBLANK lands between the same two instructions as on the board.** The 68000 decides whether to take an
  interrupt at one step inside each instruction; the port knows that point for every instruction form, taken from
  MAME's cycle-exact 68000 core.
- **Checked against MAME, frame by frame:** about 29 minutes of play (100,000 screen refreshes), and every one of the
  96,389 frames of the game matched MAME's 68000: the same board state, the same frames slowed down, every interrupt
  on the same cycle.

It's on by default. GAME OPTIONS > SLOWDOWN turns it off if you'd rather play at full speed all the time.

## Screenshots

<p align="center">
  <img src="docs/screenshots/area3.png" width="49%" alt="Area 3, with the classic side panels: chain gauge, rank, run statistics, bees, score graph and stage progress">
  <img src="docs/screenshots/boss.png" width="49%" alt="Area 1's boss, with its health bar in the right panel">
</p>
<p align="center">
  <img src="docs/screenshots/area4.png" width="49%" alt="Area 4">
  <img src="docs/screenshots/menus.png" width="49%" alt="The main menu and the training page">
</p>
<p align="center">
  <img src="docs/screenshots/gadgets_area3.png" width="49%" alt="Area 3 with the gadget side panels: GET POINT, rank, areas against your best, bees, input and session on the left; score, last scored, score graph, area progress, board and the nearest achievements on the right">
  <img src="docs/screenshots/gadgets_boss.png" width="49%" alt="Area 1's boss with the gadget side panels: its health in the AREA gadget">
</p>

## Download and play

For macOS, build the local ARM64 application from source using the [macOS instructions](macos/README.md).
The published Windows and Linux downloads are unchanged.

1. Get the latest release from [**Releases**](https://github.com/CapsLock4284/DonPachi-Recomp/releases/latest):
   `DonPachi-x.y.z-win64.zip` for Windows, `DonPachi-x.y.z-linux-x64.tar.gz` for Linux.
2. **Windows:** unzip it somewhere you can write to (not inside *Program Files*) and run `donpachi.exe`.
   Windows may show *"Windows protected your PC"* because the program isn't signed: click **More info → Run anyway**.<br>
   **Linux:** unpack it (`tar xzf DonPachi-x.y.z-linux-x64.tar.gz`) and run `./donpachi`. It uses the system's SDL2
   (`sudo apt install libsdl2-2.0-0` on Debian/Ubuntu, `libsdl2-compat` on Ubuntu 25.10 and later, `dnf install SDL2`
   on Fedora, `pacman -S sdl2` on Arch, if it isn't there already).
3. On the first run a window asks for the ROM set: drag `donpachi.zip` onto it. The game extracts what it needs once
   (`donpachi_usa.dat`, beside the program on Windows/Linux, or in Application Support on macOS); after that the .zip isn't needed. Merged and non-merged MAME sets both work.

**The Japanese version:** VERSION on the main menu switches to the original Japanese release (MAME's `donpachij`,
Ver. 1.01, with its smaller hitbox). Its data is taken on the first run with the US one when the set is there: a
merged `donpachi.zip` (with donpachij's files in it) or `donpachij.zip` beside it in the `rom` folder; the first run's
window, after the US set, asks for `donpachij.zip` too (or skip it). Otherwise choosing it the first time asks for
`donpachij.zip` (dropped on the window that asks). It is extracted to `donpachi_jpn.dat`. Each version keeps its own high scores and
arcade settings; achievements and statistics are shared. To build it in, decompile it too:
`python tools/decompile.py --set japan` (writes `src_jpn/`), then build as usual.

**Cheats:** the Cheats page (Settings > Game Options > Cheats) has the game's own: infinite lives, infinite bombs,
invincibility, MAX power and an endless chain, for each player. For more, add MAME's cheat file for DonPachi (not
included): take `donpachi.xml` out of MAME's `cheat.7z` (from [Pugsy's Cheats](https://www.mamecheat.co.uk)) and put
it in a `cheats` folder beside the program, as `cheats/donpachi.xml`; its cheats are listed after the game's own.
The Cheats page also has **AI PLAYER 2**.

**Updates:** from version 0.10.0 on, the game looks up the newest release as it starts and offers it on the main
menu (UPDATE TO V...): it asks first, then downloads it, checks it and starts again, keeping your settings, scores,
replays and the ROM data. GAME OPTIONS > CHECK FOR UPDATES turns the look-up off.

The release's `README.txt` has the controls, hotkeys and the list of files the game keeps. What's new in each
version: [CHANGELOG.md](CHANGELOG.md).

## Features

- **The arcade game, exactly:** checked frame by frame against MAME's 68000 core through both loops
- **The arcade's slowdown**, at exactly the same moments as the real board (see above); can be turned off
- **Low input lag** by default, with the board's own timing as an option
- **Main menu** with **Training**: start at any area, any point part way through it (5-95% of the way to the boss),
  its mid-boss, its boss or area 10's true boss, with your choice of ship, power (any level, or "on pace" for that point), bombs and difficulty, and retry on a miss
- **Side panels** on wide screens, in two looks: CLASSIC (chain (GP) gauge, rank, run statistics, bees collected,
  score graph against the top score, stage progress and boss and mid-boss health) or GADGETS (the same as blue
  brushed-steel gadgets drawn sharp at your screen's resolution, plus each area against your best score for it, the
  last points scored and the achievements you're nearest to)
- **AI player 2**: the computer flies player 2 beside you, joining by itself (it counts as a cheat)
- **Save states** in 100 slots, named and listed (in training too), fast forward, hitbox display, high scores saved between sessions
- **Bullet points** (GAME OPTIONS > BULLETS HITBOX): each enemy bullet's one point the game tests, a white pixel in a
  green cross; a bullet hits only when that point gets inside your hitbox, however big it looks
- **26 achievements**, with a pop-up when one is earned (arcade games only: not training, cheats or save states)
- **Replays**: every arcade game (and training run) is recorded; save it as a small file you can share, and watch
  them from the main menu's REPLAYS, with pause and frame-by-frame stepping; rename or delete them there
- **Lifetime statistics**: games, play time, clears, bosses, deaths, bombs, bees, best chain and scores, per ship and
  per area (arcade games only)
- **HQ music**: the Saturn's or PlayStation's soundtrack in place of the arcade's (SETTINGS > SOUND > HQ MUSIC),
  from your own disc (`.chd`, `.cue`/`.bin`, a `.zip` of its WAV tracks as Final Burn's, or WAV/FLAC files) in a
  `music` folder beside the game: each song starts and loops where the arcade's does. EXTRACT MUSIC copies a
  disc's music there as FLAC files (drop the disc on the window)
- **Menu tooltips** on the side panel, explaining each option
- **Graphics:** a CRT look (a curved screen with scanlines, phosphor stripes and glow), pixel-art filters (Scale2x,
  Scale3x, xBR 2x/3x/4x, MMPX), on the whole picture or on each layer and the sprites apart, scaling modes,
  smoothing, scanlines, vsync, TATE rotation, borderless or exclusive full screen
- **Game options:** difficulty, autobomb (a bomb set off when you are about to be hit), C auto fire (button C's rapid
  fire, the arcade's C BUTTON FULL-AUTO, on by default), the arcade's own settings (continues, lives, extends,
  coins, demo sound: its test menu's, in the port's menu), free play, the arcade's hidden big HIT display,
  cheats (built in, and MAME's cheat file's)
- Keyboard and gamepads (Xbox layout, two players), everything remappable, settings in `donpachi.ini`. Any other
  gamepad or arcade stick works too: those SDL knows by their layout (more of them from `gamecontrollerdb.txt`,
  shipped beside the program), and any other read as it is: its d-pad and stick move, buttons 1-3 are shot, bomb
  and C, its last two coin and start, and its buttons, hats and axes can be bound on the CONTROLS page (BTN 3,
  HAT UP, AXIS 2+). `donpachi.log` names each device found and how it is read

### Graphics settings

SETTINGS > GRAPHICS (and `[video]` in `donpachi.ini`). None of them change the game itself, only how its picture is
shown. The help panel on the right explains the chosen one as well.

| Setting | Choices | What it does |
|---|---|---|
| SCALING | FIT, INTEGER, STRETCH | FIT: as large as the window allows, in the arcade's shape. INTEGER: whole multiples of the arcade's pixels only, so every pixel is the same size (the sharpest; may leave a border). STRETCH: fills the whole window, out of shape |
| SMOOTHING | OFF, ON | Softens the pixels' edges as the picture is scaled up; off, the pixels stay sharp squares |
| FILTER | OFF, SCALE2X, SCALE3X, XBR 2X, XBR 3X, XBR 4X, MMPX | A pixel-art scaler: a larger copy of the picture whose jagged edges are smoothed while the art stays sharp. Scale2x and Scale3x are the lightest, MMPX keeps the art's own look (thin lines and single pixels kept), xBR is the smoothest. Not used with the CRT look |
| BY LAYER | OFF, ON | Runs FILTER on each of the game's layers and its sprites on their own, then puts them back together as the arcade board does: sprite outlines stay clean instead of smearing into a busy background, and lines that cross keep their shape. Scale2x, Scale3x and MMPX only: with xBR it shows NO (XBR) and xBR stays on the whole picture. Costs a few more milliseconds a frame |
| SCANLINES | OFF, LIGHT, MEDIUM, HEAVY | Dark lines like an arcade monitor's. They run up and down the picture, as the cabinet's monitor stands on its side; none when the picture is too small for them |
| CRT | OFF, 10% to 100% | The arcade monitor's look: a curved screen with its lines, phosphor stripes and glow, as strong as the percentage (SCANLINES and FILTER are set aside while it is on). Steps of 10 in the menu; `crt` in the ini takes any number from 0 to 100 (the old `light` and `full` read as 60 and 100). Best in full screen |
| CRT CURVE | AS CRT, FLAT, 10% to 100% | How much the CRT look's screen bends, on its own: AS CRT follows CRT, FLAT keeps the lines and glow on a flat screen. `crt_curve` in the ini: `as_crt`, `flat` or 0 to 100 |
| BACKGROUND DIM | OFF, 10% to 70% | Darkens the backgrounds so bullets and sprites stand out; the sprites and the score stay at full brightness |
| VSYNC | OFF, ON | On: no tearing, the picture waits for the monitor (a little more delay). Off (the default): the least delay |
| RENDERER | AUTO, DIRECT3D, DIRECT3D11, DIRECT3D12, OPENGL, SOFTWARE | How the picture reaches the screen, used from the next start. AUTO is Direct3D 12 on Windows, the quickest to show |
| FPS METER | OFF, ON | The frame rate and the PC's time a frame (F9 too): on the right side panel, never over the game; over the picture's corner only when the panels are off or the picture is rotated. While it is on, each second is also written to `donpachi_fps.log` beside the program |
| ROTATE | OFF, RIGHT, LEFT | Turns the picture for a monitor on its side (TATE); the side panels are hidden then |
| SIDE PANELS | CLASSIC, GADGETS, OFF | Panels in the empty space beside the picture on a wide screen. CLASSIC: the chain, rank, the loop's area scores (each against your best, as the gadgets' AREAS; then VS BEST for the area being played and the session's best score), the area's bees and your controls on the left; the score graph, stage progress or the boss's health, and the settings in use (with the game's frames a second and the bullets on screen) on the right. GADGETS: the same as blue gadgets, sharp at your screen's resolution, in Chakra Petch: left, GET POINT (the chain's hits, its time left, its points and the best; one for each player when two play), RANK, AREAS (the loop's areas against your best score for each: gold for a new best, the difference in red when below it, kept in `donpachi.stages` from clean games only: no cheats, save states, training, replays or autobomb, the slowdown on, one player, no continue in the area), BEES, INPUT and SESSION (since you started the program: the time played, games, credits and your best score); right, SCORE (the high score place you're chasing and how much more), LAST SCORED, SCORE GRAPH, AREA (its way to the boss, then the mid-boss's or boss's health), BOARD (frames a second, bullets, the settings in use; the FPS meter's figures with F9) and ACHIEVEMENTS (the five you're nearest to and haven't earned, with how far to go). CLASSIC by default; `side_panels` in `donpachi.ini` (`classic`, `gadgets` or `off`). They widen to fill the screen; the game's picture keeps its size |
| WINDOW SIZE | 1X to 8X | The window's size, as times the arcade's picture (3X by default) |
| FULL SCREEN | OFF, BORDERLESS, EXCLUSIVE | BORDERLESS: a window over the whole screen, quick to switch away from. EXCLUSIVE: the display is the game's alone, which may lag a little less. F11 or Alt+Enter switches it too |
| MONITOR | MAIN, 1 to 8 | The monitor the game opens on (its window, full screen too, and the ROM window): MAIN is Windows' main display; the others are shown with their size ("2: 1080X1920"), so a monitor turned on its side for TATE is the one taller than wide. The game moves there as soon as it is chosen. `[window] monitor` in `donpachi.ini` (`main` or a number), or `--monitor N` for one run. A monitor that isn't connected: the main one |

The FPS meter shows, each second: GAME, the game's own frames (fewer while the game slows down, as the arcade board
does); BOARD, the board's frames run (57.55 a second, the arcade's rate: fewer means the PC can't keep up); WINDOW,
the pictures shown; LATE, the frames the PC ran late; and WORK, a frame's milliseconds on average and at most.
`donpachi_fps.log` adds the time each part of a frame takes: RUN the game, LOOK autobomb's look-ahead, DRAW the
picture, SHOW putting it in the window, with FILTER (the pixel-art filter), UPLOAD (the pictures given to the
graphics card) and PRESENT inside it.

## Display lag on Windows

How the picture reaches the screen matters as much as the game's own timing. GRAPHICS > RENDERER (`[video] renderer`,
used from the next start) picks it; AUTO is Direct3D 12 on Windows. Measured with PresentMon on the owner's PC
(60 Hz monitor, vsync off, 20 seconds of play each, the first 2 seconds left out while the window took the focus):

| Renderer and window | How Windows shows it | Finished frame to screen (median) | 95th percentile | Frames a second |
|---|---|---|---|---|
| direct3d, borderless (SDL's own choice before) | through the compositor | 27.0 ms | 34.4 ms | 57.55 |
| direct3d11, borderless or exclusive | waits for the monitor's refresh | 10.2 ms | 17.6 ms | 54.4 (drops frames) |
| direct3d, exclusive | straight to the screen | 2.1 ms | 2.2 ms | 57.55 |
| opengl, borderless | straight to the screen | 1.8 ms | 1.9 ms | 57.55 |
| **direct3d12, borderless** (the default on Windows: auto) | straight to the screen | **1.7 ms** | 2.1 ms | 57.55 |

- direct3d (Direct3D 9) in a window: Windows' compositor copies each picture before it is shown.
- direct3d11: past the compositor, but it waits for the monitor's refresh as if vsync were on, and so falls behind
  the board's 57.55 frames a second.
- direct3d12 and opengl: straight to the screen in borderless full screen, as quick as exclusive full screen.

With vsync off the picture can tear (a line where two frames meet); VSYNC ON stops that for a little delay.

## Building from source

The decompiled C isn't in the repository (it comes from the ROM), so a build makes it from your own ROM set first.

**Windows needs:** Git, Python 3, CMake 3.20+, Visual Studio 2022 (C), and SDL2's development package
(`SDL2-devel-2.x.x-VC.zip` from [libsdl.org](https://github.com/libsdl-org/SDL/releases)).

```powershell
git clone --recursive https://github.com/CapsLock4284/DonPachi-Recomp.git
cd DonPachi-Recomp
# 1. your ROM set:            rom\donpachi.zip
# 2. SDL2's package unpacked: build\downloads\sdl2\SDL2-2.x.x\
python tools/decompile.py                       # writes src\ (the game's C) from the ROM
cmake -S . -B build/msvc
cmake --build build/msvc --config Release      # build\bin\donpachi.exe
```

**Linux needs:** Git, Python 3, CMake 3.20+, gcc or clang, and SDL2's development files (WSL's Ubuntu works too):

```sh
sudo apt install git python3 cmake build-essential libsdl2-dev     # (Debian / Ubuntu; on Ubuntu 25.10 and later: libsdl2-compat-dev)
git clone --recursive https://github.com/CapsLock4284/DonPachi-Recomp.git
cd DonPachi-Recomp
# your ROM set: rom/donpachi.zip
python3 tools/decompile.py                                         # writes src/ (the game's C) from the ROM
cmake -S . -B build/linux -DCMAKE_BUILD_TYPE=Release
cmake --build build/linux -j                                       # build/bin-linux/donpachi
```

`tools\make_release.ps1` (Windows) and `tools/make_release.sh` (Linux) package a release (an allow list of files,
checked for anything from the ROM before it's packed). `tools/make_appimage.sh` can make a Linux AppImage (SDL2 built
from source inside it; not part of the releases for now).

**macOS (Apple Silicon) needs:** Xcode Command Line Tools, Git, Python 3.10+, CMake, Ninja, Homebrew's SDL2
compatibility library and SDL3. See [macOS build and test instructions](macos/README.md) for a native ARM64 .app
with the Metal renderer and bundled SDL libraries.

### Playtest: the whole game, by itself

To see a new build go all the way through without playing it, start it with `--playtest`:

```powershell
build\bin\donpachi.exe --playtest      # every ship, one after another
build\bin\donpachi.exe --playtest B    # or one: A, B or C
```

The game plays itself as fast as the PC can run it, showing the picture now and then, with player 1 kept from harm
and at MAX power: both loops, area 10's true last boss and the ending, for each ship. The window's title shows where
it is, and a message at the end says whether every run passed, with each area's time in `donpachi_playtest.txt`
beside the program. It uses the board's own settings and saves nothing (no high scores, achievements, statistics,
replays or settings). Esc stops it. A run takes this player about an hour of the game's time; at about 50 times the
arcade's speed, all three take around 4 minutes. It fails if the ship is lost, the game ends early, the ending comes
without the true last boss, or an area doesn't move on for 30 minutes of the game's time.

### Hands-off testing

`tests/harness/soak.sh` (WSL or Linux, with SDL2's development files) builds the test tools with AddressSanitizer and
UBSan, so a bad read or write stops a run at its line even where the game would have gone on, then runs them: every
options menu entry pressed left and right, two entries changing the same setting failing (`menu_check`); whole games
with the HQ music on, for each disc in `music/`, and a game lost to its continue (`hq_music_check`); replays recorded
and played back (`replay_check`); a save state's game played again the same (`state_slowdown_check`); the slowdown,
frame by frame, against its last run (`slowdown_check`); and each kept run's inputs (`build/bin/*.inp`) played to
where they ended last time (`replay_crash`). A PASS, FAIL or SKIP line a check at the end; logs in
`tests/harness/bin/soak/logs`. The commands: `tests/harness/SOAK.md`.

### Against the real MAME's own picture and sound

`tools/mame/dp_check.lua` plays a game in MAME itself (its header has the command line) and keeps MAME's picture
with all of the board's video memories every 2,500 VBLANKs, a log of its inputs, and its sound (`-wavwrite`).
`tests/harness/mame_check build/mame_dp` draws each of those states with the port's renderer and compares it with
MAME's picture pixel by pixel (the two games needn't stay in step, so it covers the whole game); with `SOUND=1` it
plays the port with MAME's inputs and writes its sound, and `tests/harness/sound_compare.py build/mame_dp SECONDS`
compares the two second by second. On MAME 0.289 (26-11-2026): all 80 pictures the same, areas 1 to 9; the sound,
over the first 100 seconds (where the two games stay together: the attract mode, the start and area 1), the same
loudness and the same balance in every band from 20 Hz up to within 0.3 dB. MAME's recording keeps the sound chips'
DC offset, which the port's speaker filter takes out, and MAME plays each chip at a whole number of samples a second,
53 parts in a million slower than its crystal; neither can be heard.

## Project layout

| Folder | What's in it |
|---|---|
| `runtime/` | Cave68kSDK: the board model (memory map, video (tile layers, sprites), sound (two OKI M6295s, NMK112), EEPROM, ROM set reader), and its port kit (`runtime/port`: the scalers, CRT look, gadget drawing, file paths, saving and the updater, shared with DoDonPachi Recomp) |
| `ports/sdl2/` | the game (Windows and Linux): window, menus, settings, training, side panels, save states |
| `ports/headless/` | a windowless build for testing and frame-by-frame checks |
| `tools/` | the decompiler's game profile, analysis tools, the reference checker (`tools/cref`), packaging |
| `symbols.txt` | names for the program's functions and RAM (addresses and names only) |
| `TODO.md` | the plan, and notes on what's been found in the game |

`rom/`, `src/`, `assets/`, `build/`, `release/` and `*.dat` are git-ignored: anything derived from the ROM stays on
your own machine.

## Credits

- **DonPachi** is © 1995 Cave / Atlus. This is an unofficial fan project, not connected with or endorsed by them.
- The decompiler core is [arcade-decomp](https://github.com/cheviman/arcade-decomp) (in `tools/core`, from
  [a fork](https://github.com/CapsLock4284/arcade-decomp/tree/timing-model) that adds the 68000's timing for the
  slowdown); the runtime and build follow tmntarcade-decomp's (Sebastian Toyos, BSD-3-Clause).
- The hardware model follows [MAME](https://github.com/mamedev/mame)'s Cave drivers (Luca Elia and the MAME team,
  BSD-3-Clause).
- [SDL2](https://www.libsdl.org/) (zlib license).
- The FILTER setting's scalers are this project's own code, after the published algorithms: Scale2x/Scale3x (EPX, as
  AdvanceMAME describes it), xBR (Hyllian, whose shaders are under the MIT license) and MMPX (Morgan McGuire and Mara
  Gagiu, 2021, MIT license).
- Bee counts from the [shmups wiki](https://shmups.wiki/library/DonPachi).
- The gadget side panels' font is [Chakra Petch](https://github.com/cadsondemak/Chakra-Petch) (SIL Open Font
  License 1.1, Copyright 2018 The Chakra Petch Project Authors: `runtime/port/fonts/OFL-ChakraPetch.txt`), its
  outlines built into the program by Cave68kSDK's `tools/make_gadget_font.py`.

## License

The project's own code is under the BSD 3-Clause license (see each file's header). The game itself is not included and
not covered by it.
