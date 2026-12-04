#!/bin/sh
# Name:        soak.sh
# Description: hands-off testing (DoDonPachi Recomp's, for DonPachi): the test tools built with AddressSanitizer and
#              UBSan (a bad read or write, or undefined behaviour, stops a run at its line, even where the program
#              would have gone on), then run through the game: the options menu's entries (menu_check), whole games
#              with the HQ music on each disc in music/ (hq_music_check: both loops, and a game lost to its
#              continue), the replays recorded and played back (replay_check), a save state's game played again the
#              same (state_slowdown_check), the slowdown frame by frame against the last run's (slowdown_check), and
#              each run's inputs kept (.inp: build/bin's, and tests/harness/bin/soak/runs/) played again to where they
#              ended last time (replay_crash). A line a check at the end, PASS, FAIL or SKIP; its exit code 0 when
#              none failed
# Version:     0.1.0
# Created:     03-12-2026
#
# license:BSD-3-Clause
#
# Run it in WSL or Linux (gcc, SDL2's development files: or SDL2_INCLUDE and SDL2_LIB set), from anywhere, with the
# ROM set in rom/donpachi.zip and the decompiled program in src/ (python tools/decompile.py):
#     sh tests/harness/soak.sh             everything: about 20 minutes after its first build (that one longer)
#     QUICK=1 sh tests/harness/soak.sh     a few minutes: the menu, a stage or two of each disc's music, short replays
#     ONLY="menu music" sh tests/harness/soak.sh    those checks alone (menu, music, replays, states, slowdown, runs)
# Its own build is in tests/harness/bin/soak (objects built again when their .c or a header changes); what each
# check printed in tests/harness/bin/soak/logs; the last run's slowdown and .inp ends in tests/harness/bin/soak/baseline
# (deleted, the next run makes them again: after a change that is meant to change the game). The discs: every .chd,
# .cue or .zip in music/ and its folders (the player's own: never committed), or SOAK_DISCS (paths, one a line); one
# this program can't read (a .zip of a .cue and .bin) is skipped.
set -u
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
OUT="$ROOT/tests/harness/bin/soak"
OBJ="$OUT/obj"
LOGS="$OUT/logs"
BASE="$OUT/baseline"
ROM="$ROOT/rom/donpachi.zip"
export DONPACHI_ROM="$ROM"
CHDR="$ROOT/runtime/port/third_party/libchdr"
SDL_INC=${SDL2_INCLUDE:-$(sdl2-config --cflags 2>/dev/null | sed 's/-I//;s/ .*//')}
SDL_LIB=${SDL2_LIB:-$(sdl2-config --libs 2>/dev/null || echo -lSDL2)}
# (not alignment: the 68000 reads and writes its longs at any even address, and the translated program does so on
# the PC, as x86 and ARM64 allow)
SAN="-fsanitize=address,undefined -fno-sanitize=alignment -fno-sanitize-recover=undefined -fno-omit-frame-pointer -g"
CFLAGS="-std=gnu11 -O1 -w -fno-strict-aliasing $SAN -I$ROOT/runtime/include -I$ROOT/runtime/src -I$ROOT/src \
-I$ROOT/ports/sdl2 -I$ROOT/runtime/port -I$CHDR/include -I$SDL_INC -DCAVE_PORT_FOLDER=\"DonPachi\" \
-DCAVE_PORT_STEM=\"donpachi\" -DDONPACHI_VERSION=\"test\""
# (detect_stack_use_after_return off: newer sanitizers turn it on, moving locals off the stack, where the save states
# find the game task's stack by a local's address)
export ASAN_OPTIONS=detect_leaks=0:detect_stack_use_after_return=0 UBSAN_OPTIONS=print_stacktrace=1
if [ -n "${QUICK:-}" ]; then
	HQ_FRAMES=15000; MORTAL_FRAMES=15000; REPLAY_FRAMES=12000; SLOWDOWN_FRAMES=18000
else
	HQ_FRAMES=312000; MORTAL_FRAMES=30000; REPLAY_FRAMES=40000; SLOWDOWN_FRAMES=100000
fi
mkdir -p "$OBJ" "$LOGS" "$BASE" "$OUT/runs"
SUMMARY="$OUT/summary.txt"
: > "$SUMMARY"
FAILED=0
began=$(date +%s)

# a check's line: "PASS name what", "FAIL ...", "SKIP ..."
result()
{
	printf '%-5s %-22s %s\n' "$1" "$2" "$3" | tee -a "$SUMMARY"
	[ "$1" = FAIL ] && FAILED=$((FAILED + 1))
	return 0
}

# ---- the build ----

echo "soak: building with the sanitizers (the first time: several minutes)"
# (a header changed since the last build: every object again, as the .c files don't say which they read)
STAMP="$OBJ/.stamp"
[ "$(cat "$OBJ/.flags" 2>/dev/null)" = "$SAN" ] || { rm -f "$OBJ"/*.o; printf '%s\n' "$SAN" > "$OBJ/.flags"; }
if [ -f "$STAMP" ] && [ -n "$(find "$ROOT/runtime" "$ROOT/ports/sdl2" "$ROOT/src" "$ROOT/tests/harness" -name '*.h' \
		-newer "$STAMP" 2>/dev/null | head -n 1)" ]; then
	rm -f "$OBJ"/*.o
fi
JPN="$ROOT/src_jpn"
[ -f "$JPN/jpn_names.h" ] && CFLAGS="$CFLAGS -DDONPACHI_JAPAN_PROGRAM"
build_ok=1
JOBS=${JOBS:-$(nproc 2>/dev/null || echo 2)}
: > "$LOGS/build.log"
# the sources in 'list' (a line each: source, then its object) not built since they changed: built, JOBS at once
# (each object written under another name first: a build stopped part way leaves none half made)
compile_list()    # flags
{
	while read -r src obj; do
		[ "$obj" -nt "$src" ] || printf '%s\n%s\n' "$src" "$obj"
	done < "$OUT/list.txt" | SOAK_FLAGS="$1" SOAK_LOG="$LOGS/build.log" xargs -r -n 2 -P "$JOBS" sh -c \
		'gcc $SOAK_FLAGS -c "$0" -o "$1.part" 2>> "$SOAK_LOG" && mv "$1.part" "$1" || echo "  could not build $0"' \
		| tee -a "$LOGS/build.log"
	grep -q 'could not build' "$LOGS/build.log" && build_ok=0
	return 0
}
objects()    # the objects of list.txt, in a line
{
	while read -r src obj; do printf ' %s' "$obj"; done < "$OUT/list.txt"
}
: > "$OUT/list.txt"
for f in "$ROOT"/runtime/src/*.c "$ROOT"/runtime/src/boards/*.c "$ROOT"/src/*.c "$ROOT"/src/*/*.c; do
	[ -f "$f" ] && echo "$f $OBJ/$(echo "$f" | sed "s|$ROOT/||;s|/|_|g;s|\.c$|.o|")" >> "$OUT/list.txt"
done
compile_list "$CFLAGS"
GAME=$(objects)
if [ -f "$JPN/jpn_names.h" ]; then
	: > "$OUT/list.txt"
	for f in "$JPN"/*.c "$JPN"/*/*.c; do
		[ -f "$f" ] && echo "$f $OBJ/jpn_$(echo "$f" | sed "s|$JPN/||;s|/|_|g;s|\.c$|.o|")" >> "$OUT/list.txt"
	done
	compile_list "-std=gnu11 -O1 -w -fno-strict-aliasing $SAN -include $JPN/jpn_names.h -I$JPN \
-I$ROOT/runtime/include"
	GAME="$GAME $(objects)"
fi
# the port's parts the tools use (tests/harness/build.sh's, and the HQ music's)
: > "$OUT/list.txt"
for f in ports/sdl2/settings.c ports/sdl2/pads.c ports/sdl2/menu.c ports/sdl2/widgets.c ports/sdl2/training.c \
		ports/sdl2/achievements.c ports/sdl2/rom_drop.c ports/sdl2/hitbox.c ports/sdl2/ui_sound.c ports/sdl2/stats.c \
		runtime/port/updater.c ports/sdl2/replay.c runtime/port/paths.c ports/sdl2/own_cheats.c runtime/port/crt.c \
		runtime/port/scaler.c ports/sdl2/autobomb.c ports/sdl2/ai_player.c ports/sdl2/fast_timing.c \
		runtime/port/layer_filter.c runtime/port/file_save.c runtime/port/gadget_canvas.c ports/sdl2/gadgets.c \
		runtime/port/cd_audio.c runtime/port/hq_music.c ports/sdl2/hq_songs.c; do
	echo "$ROOT/$f $OBJ/$(echo "$f" | sed 's|/|_|g;s|\.c$|.o|')" >> "$OUT/list.txt"
done
compile_list "$CFLAGS"
PORT=$(objects)
# libchdr (the .chd and FLAC): without the sanitizers, its own code not ours (ASan still sees our use of its memory)
CHDR_FLAGS="-O2 -w -DWANT_RAW_DATA_SECTOR=1 -DWANT_SUBCODE=1 -DVERIFY_BLOCK_CRC=1 -DMINIZ_NO_ARCHIVE_APIS \
-DMINIZ_NO_DEFLATE_APIS -DMINIZ_NO_STDIO -DMINIZ_NO_TIME -DZSTDLIB_VISIBLE=ZSTDLIB_HIDDEN \
-DZSTDERRORLIB_VISIBLE=ZSTDERRORLIB_HIDDEN -I$CHDR/include -I$CHDR/deps/lzma-26.02/include -I$CHDR/deps/miniz-3.1.2 \
-I$CHDR/deps/zstd-1.6.0"
: > "$OUT/list.txt"
for f in "$CHDR"/src/libchdr_*.c "$CHDR"/deps/lzma-26.02/src/LzmaDec.c "$CHDR"/deps/miniz-3.1.2/miniz.c \
		"$CHDR"/deps/zstd-1.6.0/zstddeclib.c; do
	echo "$f $OBJ/chdr_$(basename "$f" .c).o" >> "$OUT/list.txt"
done
compile_list "$CHDR_FLAGS"
CHDR_OBJS=$(objects)
link()    # tool, its objects
{
	gcc $CFLAGS "$ROOT/tests/harness/$1.c" $2 $SDL_LIB -lm -lpthread -o "$OUT/$1" 2>> "$LOGS/build.log" \
		|| { echo "  could not link $1"; build_ok=0; }
}
for tool in menu_check hq_music_check replay_check state_slowdown_check slowdown_check replay_crash; do
	link $tool "$GAME $PORT $CHDR_OBJS"
done
touch "$STAMP"
if [ "$build_ok" = 0 ]; then
	result FAIL build "see tests/harness/bin/soak/logs/build.log"
	echo "soak: $FAILED FAILED"
	exit 1
fi
result PASS build "the tools with AddressSanitizer and UBSan"

# ---- the checks (each run in tests/harness/bin/soak/run: what they write stays there) ----

mkdir -p "$OUT/run" && cd "$OUT/run" || exit 1
# a tool run: its output in logs/NAME.log; its exit code back
run()    # its log's name, then the command
{
	log_name=$1
	shift
	"$@" > "$LOGS/$log_name.log" 2>&1
}
# a check asked for (ONLY: its name in it; or every one)
wanted()
{
	[ -z "${ONLY:-}" ] && return 0
	case " $ONLY " in *" $1 "*) return 0 ;; esac
	return 1
}
# a failed check's last lines, to see why at once
why()
{
	tail -n 12 "$LOGS/$1.log" | sed 's/^/        /'
}

# the menu
if ! wanted menu; then
	:
elif run menu env MENU_CHECK_INI="$OUT/menu_check.ini" "$OUT/menu_check"; then
	result PASS menu "$(tail -n 1 "$LOGS/menu.log")"
else
	result FAIL menu "$(grep -c '^FAIL' "$LOGS/menu.log") problems (logs/menu.log)"
	why menu
fi

# the HQ music: each disc through both loops (QUICK: past stage 2's first loop), then a game lost (the first disc)
if ! wanted music; then
	: > "$OUT/discs.txt"
elif [ -n "${SOAK_DISCS:-}" ]; then
	printf '%s\n' "$SOAK_DISCS" > "$OUT/discs.txt"
else
	find "$ROOT/music" -maxdepth 2 -type f \( -iname '*.chd' -o -iname '*.cue' -o -iname '*.zip' \) 2>/dev/null \
		| sort > "$OUT/discs.txt"
fi
discs=0
while IFS= read -r disc; do
	[ -n "$disc" ] || continue
	discs=$((discs + 1))
	label="music $discs"
	if run "music$discs" env DONPACHI_MUSIC="$disc" "$OUT/hq_music_check" "$HQ_FRAMES" -; then
		tracks=$(grep -c 'a track plays' "$LOGS/music$discs.log")
		kind=$(grep '^disc:' "$LOGS/music$discs.log" | sed 's/disc: //')
		if [ "$tracks" -gt 0 ]; then
			result PASS "$label" "$kind, $HQ_FRAMES frames, $tracks songs from the disc ($(basename "$disc"))"
		else
			result FAIL "$label" "no song played from $(basename "$disc")"
		fi
	elif ! grep -q '^disc:' "$LOGS/music$discs.log"; then
		result SKIP "$label" "$(basename "$disc"): $(grep -m 1 'hq music' "$LOGS/music$discs.log" | sed 's/.*: //')"
		discs=$((discs - 1))
		continue
	else
		result FAIL "$label" "$(basename "$disc") (logs/music$discs.log)"
		why "music$discs"
	fi
	if [ "$discs" = 1 ]; then
		if run mortal env DONPACHI_MUSIC="$disc" MORTAL=1 "$OUT/hq_music_check" "$MORTAL_FRAMES" -; then
			result PASS "music, a game lost" "the continue's and its end's songs, $(basename "$disc")"
		else
			result FAIL "music, a game lost" "logs/mortal.log"
			why mortal
		fi
	fi
done < "$OUT/discs.txt"
[ "$discs" = 0 ] && wanted music && result SKIP music "no disc in music/ (a .chd, .cue or .zip; or SOAK_DISCS)"

# the replays: recorded as the port records them, played back, the board's checks compared all the way
if ! wanted replays; then
	:
elif run replays "$OUT/replay_check" "$REPLAY_FRAMES"; then
	result PASS replays "$(tail -n 1 "$LOGS/replays.log")"
else
	result FAIL replays "logs/replays.log"
	why replays
fi

# a save state taken part way through a game, the game played on, the state loaded: the same game again
if ! wanted states; then
	:
elif run states "$OUT/state_slowdown_check"; then
	result PASS states "$(tail -n 1 "$LOGS/states.log")"
else
	result FAIL states "logs/states.log"
	why states
fi

# the slowdown: each game frame's VBLANK and the board's state, against the last run's
if ! wanted slowdown; then
	:
elif run slowdown "$OUT/slowdown_check" "$SLOWDOWN_FRAMES"; then
	known="$BASE/slowdown_$SLOWDOWN_FRAMES.txt"
	if [ ! -f "$known" ]; then
		cp slowdown_waits.txt "$known"
		result PASS slowdown "$(tail -n 1 "$LOGS/slowdown.log") (the first run: kept to compare with)"
	elif cmp -s slowdown_waits.txt "$known"; then
		result PASS slowdown "$(tail -n 1 "$LOGS/slowdown.log"), every frame as the last run's"
	else
		first=$(cmp slowdown_waits.txt "$known" | sed 's/.*line //')
		result FAIL slowdown "not as the last run's from line $first of slowdown_waits.txt (game frame, VBLANK, state)"
	fi
else
	result FAIL slowdown "logs/slowdown.log"
	why slowdown
fi
# the runs' inputs kept: played again, each to where it ended the last time
runs=0
for inp in "$ROOT"/build/bin/*.inp "$OUT"/runs/*.inp; do
	[ -f "$inp" ] && wanted runs || continue
	runs=$((runs + 1))
	name=$(basename "$inp" .inp)
	if run "inp_$name" "$OUT/replay_crash" "$inp"; then
		end=$(grep -i 'to the end\|to its end' "$LOGS/inp_$name.log")
		known="$BASE/inp_$name.txt"
		if [ ! -f "$known" ]; then
			printf '%s\n' "$end" > "$known"
			result PASS "run $runs" "$name: played to its end (the first run: kept to compare with)"
		elif [ "$(cat "$known")" = "$end" ]; then
			result PASS "run $runs" "$name: the same end as the last run"
		else
			result FAIL "run $runs" "$name: $end (was: $(cat "$known"))"
		fi
	else
		result FAIL "run $runs" "$name (logs/inp_$name.log)"
		why "inp_$name"
	fi
done
[ "$runs" = 0 ] && wanted runs && result SKIP runs "no .inp in build/bin or tests/harness/bin/soak/runs"

minutes=$(( ($(date +%s) - began + 59) / 60 ))
if [ "$FAILED" = 0 ]; then
	echo "soak: all passed ($minutes min)" | tee -a "$SUMMARY"
else
	echo "soak: $FAILED FAILED ($minutes min; logs in tests/harness/bin/soak/logs)" | tee -a "$SUMMARY"
fi
[ "$FAILED" = 0 ]
