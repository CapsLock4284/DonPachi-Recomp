# Hands-off testing: `tests/harness/soak.sh`

One command that builds DonPachi Recomp's test tools with AddressSanitizer and UBSan and runs them through the game,
ending with a PASS, FAIL or SKIP line for each check. With the sanitizers, a bad read or write (or undefined
behaviour) stops a run at the line that did it, even where the game would have carried on as if nothing happened.
It runs on your own machine (it needs the ROM set), in WSL or Linux.

## Once: what it needs

In WSL (Ubuntu), a compiler and SDL2's development files:

```sh
sudo apt install build-essential libsdl2-dev
```

And, in the project: the ROM set in `rom/donpachi.zip`, and the decompiled program in `src/` (`python tools/decompile.py`,
as for a build).

## The commands

From the project's folder in WSL (on Windows, a drive is under `/mnt/`: `J:\Project\X` is `/mnt/j/Project/X`):

```sh
QUICK=1 sh tests/harness/soak.sh              # a few minutes: before a commit
sh tests/harness/soak.sh                      # everything, about 20 minutes: before a release, or overnight
ONLY="menu" sh tests/harness/soak.sh          # some checks only (menu, music, replays, states, slowdown, runs)
QUICK=1 ONLY="menu" sh tests/harness/soak.sh  # they go together
```

From PowerShell, without opening WSL first (the path: this project's folder):

```powershell
wsl -e sh -c "cd /mnt/j/Project/mygame-decomp && QUICK=1 sh tests/harness/soak.sh"
```

The first run builds the whole game with the sanitizers and takes longer (several minutes). After that only the
files that changed are built again (all of them when a header changed, or the sanitizer flags).

## Its options

| Setting | What it does |
|---|---|
| `QUICK=1` | The short version: shorter games and replays. |
| `ONLY="a b"` | Only the checks named (menu, music, replays, states, slowdown, runs). The build always runs. |
| `SOAK_DISCS="path"` | The discs to play the HQ music from (one path a line), not the ones found in `music/`. |
| `JOBS=4` | How many files it compiles at once (all the PC's cores by default). |
| `SDL2_INCLUDE`, `SDL2_LIB` | Where SDL2 is, if `sdl2-config` can't say (not needed with `libsdl2-dev`). |

## The checks

| Check | What it does |
|---|---|
| `build` | The test tools built with AddressSanitizer and UBSan. A FAIL here: `logs/build.log`. |
| `menu` | Every options menu entry pressed left and right (the options in a game, SOUND, GAME OPTIONS, GRAPHICS, CONTROLS, the main menu's SETTINGS and TRAINING). Fails if two entries change the same setting, or one changes the setting in use and not the saved one. |
| `music` | For each disc in `music/` (a `.chd`, `.cue` or `.zip`, in it or one folder down): a whole game with HQ MUSIC on (both loops; QUICK: a stage or two). Then, on the first disc, a game lost to its continue. A disc it can't read (a `.zip` of a `.cue` and `.bin`, say) is a SKIP. |
| `replays` | A game recorded as the port records it, played back, its checks and its end the same. |
| `states` | A save state taken part way through a game, the game played on, the state loaded and the same frames played again: the same game both times. |
| `slowdown` | The game played through, each game frame's VBLANK and the board's state compared with the last run's. The first run keeps them to compare with. |
| `runs` | Each run's inputs kept (`build/bin/*.inp`, and any `.inp` you put in `tests/harness/bin/soak/runs/`) played again, the end compared with the last run's. |

## Its results

Everything is in `tests/harness/bin/soak/` (never committed):

| File | What it is |
|---|---|
| `summary.txt` | The PASS / FAIL / SKIP lines and the time taken: what the run ended with. |
| `logs/` | What each check printed, a file each (`menu.log`, `slowdown.log`, ...). A sanitizer's report is there, with the file, line and calls that led to it. |
| `baseline/` | The last runs' slowdown and ends, to compare with. Delete it after a change that is meant to change the game: the next run keeps new ones. |
| `runs/` | Put a `.inp` here (a run the game wrote: `*_crash_*.inp` beside the program) to have it played every time. |
| `obj/` | The sanitizer build. Delete it to build everything again. |

Each run writes over the last one's summary and logs. A FAIL shows the last lines of its log under it in the
summary too; the script's exit code is 0 only when nothing failed.

## When a check fails

- **build**: `logs/build.log` has the compiler's errors.
- **A sanitizer's report** (`ERROR: AddressSanitizer` or `runtime error`): the first lines under it name the file and
  line where it happened, and the calls that led there.
- **menu**: the FAIL lines name the entries that change the same setting.
- **slowdown** (or **runs**): the game no longer does what it did on the last run, frame for frame. If that was
  meant (the game was changed on purpose), delete `tests/harness/bin/soak/baseline/` and run it again.
