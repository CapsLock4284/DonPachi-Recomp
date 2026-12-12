/**
 *    Name:        main.c
 *    Description: DonPachi in a window, on SDL2: the decompiled program, its picture, its sound, the keyboard
 *    Version:     0.1.0 (draft)
 *    Created:     09-11-2026
 *
 *    license:BSD-3-Clause
 *    Usage: donpachi [--settings PATH] [--rom PATH] [--scale N] [--monitor N] [--no-sound] [--no-free-play]
 *                    [--eeprom PATH] [--arcade-timing] [--cheats FILE] [--cheat NAME ...] [--list-cheats]
 *                    [--playtest [WHICH]]
 *      --settings PATH the settings file (default: donpachi.ini beside the program (paths.h); settings.h): the options below
 *                      and the keys and gamepad buttons of both players. Written with the defaults when it is not
 *                      there; the options below go over it for the run
 *      --rom    the ROM set: MAME's donpachi.zip, or a folder holding it or its files (default: rom). Read on the
 *               first run only: its contents are kept in donpachi_usa.dat beside the program, read from then on;
 *               given on the command line, the set is read and extracted again
 *      --scale  the window's size, in times the picture's 240 x 320 (default 3)
 *      --monitor N     opens on monitor N (1 to 8, as SETTINGS > GRAPHICS > MONITOR numbers them; 0: the main one),
 *                      for this run ([window] monitor in the settings keeps one)
 *      --no-sound      plays no sound
 *      --no-free-play  the coins as on the board (5, 6). By default Start drops in a coin first when the game has no
 *                      credit (cave/free_play.h): DonPachi itself has no free play setting
 *      --arcade-timing shows each picture when the board does: as the game's vblank interrupt returns, with the
 *                      sprites latched as VBLANK began (as MAME). Without it (the default) each picture is shown as
 *                      soon as the game's frame is done, a frame sooner: movement and shots on the 2nd picture after
 *                      the controls are read instead of the 3rd, bombs on the 1st instead of the 2nd. The game runs the
 *                      same either way (tools/latency.py measures both)
 *      --eeprom PATH   where the EEPROM is kept: the test mode's settings (default: donpachi.eeprom beside the
 *                      program). 128 bytes, as MAME's nvram/donpachi/eeprom, which can be copied there. A new one
 *                      starts from the ROM set's with the home defaults (eeprom_home_defaults)
 *      --cheat NAME    turns on the cheat of the cheat file whose name holds NAME ("p1 infinite lives"), as many
 *                      times as there are cheats; NAME=VALUE picks a value where the cheat asks for one
 *      --cheats FILE   the cheat file, MAME's format (default: cheats/donpachi.xml)
 *      --list-cheats   lists the cheat file's cheats
 *      --playtest [WHICH]  plays the game through by itself, as fast as the PC goes, player 1 kept from harm, to see
 *                      a build go all the way (playtest.h): every ship (all, the default) or one (A, B or C); nothing
 *                      saved; the report in donpachi_playtest.txt; Esc stops it
 *
 *    Controls (the defaults: donpachi.ini changes them): keys arrows, Z shot, X bomb, C button C, 1 start, 5 coin,
 *          F2 the test mode (held while the game starts, as on the board); player 2 R F D G, A S Q, 2, 6. Gamepads
 *          (the first plugged in is player 1's, the second player 2's; the Xbox layout's names): d-pad or left stick
 *          move, X shot (held: the laser), A bomb, B button C (the board's rapid fire, with "C BUTTON FULL-AUTO",
 *          the home default), Start start; View opens the options menu. Keys and gamepads work together.
 *          F3 resets the game, F4 resets it into the test mode (the service menu: the service switch held for you),
 *          F11 or Alt+Enter full screen.
 *    The options menu (menu.h): the gamepad's View button or Escape. The game is paused while it is open; Quit is
 *          there.
 *    Hitbox: the options menu's HITBOX (or [game] hitbox) shows each ship's hitbox as a white glowing dot (hitbox.h).
 *    Fast forward: held, LB on the gamepad or Tab ([hotkeys] fast_forward; [game] fast_forward_speed, 4 by default).
 *    Main menu: as the program starts (START GAME, TRAINING, SETTINGS, QUIT TO DESKTOP; [game] main_menu), and from
 *          the options' MAIN MENU. The game starts (from its reset) with START GAME.
 *    Training: the main menu's TRAINING (training.h; [training]): an area, its start or its boss (area 10's true
 *          boss too), the ship and power; the game goes straight there, a save state made there, and a miss goes
 *          back to it (retry_on_miss); F5 keeps another place to go back to (in its slot). No high scores.
 *    Save states: F5 keeps the game as it is now, F8 goes back to it ([hotkeys] save_state, load_state; or the
 *          options menu), in the chosen slot of 100 (F6 / F7; the options' STATE SLOT lists them, to name or
 *          delete), in memory until the program closes; in a training game too (loaded, the training goes on from
 *          it, RETRY to its own place). A game that went back to one keeps no high score.
 *    High scores: kept in donpachi.hiscore beside the program (hiscore.h; the options menu's SAVE HIGH SCORES, or
 *          [game] save_high_scores); not saved in a game that had a cheat on or went back to a save state.
 *    Cheats: the options menu's GAME OPTIONS > CHEATS turns them on and off for the run (or --cheat): the port's own
 *    (own_cheats.c: AI PLAYER 2, player 2 flown by the computer (ai_player.c); lives, bombs, invincibility, MAX power,
 *    an endless chain), then the cheat file's, if it is there. The developers' debug mode and RAM editor, still in
 *    the program (own_cheats.c), are cheats as well; their menu page (DEBUG TOOLS) is off the game options for now.
 */
#include "cave/cheats.h"
#include "own_cheats.h"
#include "crt.h"
#include "scaler.h"
#include "autobomb.h"
#include "crash_log.h"
#include "layer_filter.h"
#include "file_save.h"
#include "ai_player.h"
#include "game_mode.h"
#include "fast_timing.h"
#include "cave/board.h"
#include "cave/free_play.h"
#include "cave/machine.h"
#include "cave/program.h"
#include "cave/rom_set.h"
#include "cave/video.h"

#include "achievements.h"
#include "hiscore.h"
#include "hq_music.h"
#include "hq_songs.h"
#include "music_extract.h"
#include "rom_drop.h"
#include "hitbox.h"
#include "training.h"
#include "updater.h"
#include "replay.h"
#include "stats.h"
#include "ui_sound.h"
#include "menu.h"
#include "widgets.h"
#include "gadgets.h"
#include "window_icon.h"
#include "settings.h"
#include "pads.h"
#include "playtest.h"
#include "paths.h"

#include <SDL.h>
#include <math.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* the settings: donpachi.ini, then the command line (settings.h); the file's own, which the menu changes and saves */
static settings options, file_options;
static char settings_path[1024];
static SDL_Window *window;
static int running = 1;
static bool fast_forwarding;

/* ---- the gamepads (pads.h) ---- */

static pad_device pads[2];    /* player 1's, player 2's: the first two plugged in */

static uint16_t pad_inputs(int player)
{
	return pads_board_inputs(&pads[player], (const pad_input (*)[BINDINGS_MAX])options.buttons[player],
		options.left_stick[player], options.stick_dead[player]);
}

/* ---- the hotkeys: what the port does itself ([hotkeys]) ---- */

#define SERVICE_MENU_FRAMES 240    /* the service switch held after the service menu's reset, counted from the end
                                      of the board's self-test (about 246 frames): the game goes into its test mode
                                      when it is still held about 130 frames after that (tests/harness/service_probe) */

static unsigned service_held;      /* frames the service switch is still held for the player (after the self-test) */
static bool hotkey_was_down[HOTKEYS];

static void state_action(bool save);
static void state_slot_hotkey(int step);
static bool training_active;       /* this game is training's (training.h): a miss goes back to the place */

static bool hotkey_down(int hotkey)
{
	const Uint8 *const keys = SDL_GetKeyboardState(NULL);

	for (int binding = 0; binding < BINDINGS_MAX; binding++)
	{
		const SDL_Scancode key = options.hot_keys[hotkey][binding];

		if (key != SDL_SCANCODE_UNKNOWN && keys[key])
			return true;
		for (int player = 0; player < 2; player++)
			if (pads_pressed(&pads[player], options.hot_buttons[hotkey][binding]))
				return true;
	}
	return false;
}

static bool big_hit_set;    /* (the big HIT display's flags set by the port, to clear when the option goes off) */

/* The board's power-on self-test, after each reset: the program clears and checks its work RAM, sets up the video
   chips and adds up the whole program ROM byte by byte against its checksum (reset, 03425A), about 247 frames of a
   black screen (4.3 seconds) with its interrupts off. The port checked the ROM set as it loaded it, so the test can't
   fail: its frames are run unseen, at once (all of them, as the board runs them: the game the same, replays too).
   Over once the vblank interrupt counts its first frame (frame_counter, $101260) */
#define BOOT_FRAMES_MOST 400

static bool booting(void)
{
	return program_frames_since_reset() < BOOT_FRAMES_MOST && *(const uint16_t *)cave_work_ram_at(0x101260u, 2) == 0u;
}

/* A hotkey pressed (not held from before): the reset, or the reset into the test mode (fast forward is held: the
   main loop asks hotkey_down) */
static void hotkeys(void)
{
	for (int hotkey = HOTKEY_RESET; hotkey <= HOTKEY_SERVICE_MENU; hotkey++)
	{
		const bool down = hotkey_down(hotkey);

		if (down && !hotkey_was_down[hotkey])
		{
			replay_keep(false);    /* (a game reset part way: not kept) */
			program_reset();
			replay_reset();
			crash_log_reset(program_slowdown(), (int)rom_set.version);
			free_play_reset();
			hiscore_reset();
			ai_player_reset();
			autobomb_reset();
			big_hit_set = false;
			training_active = false;
			service_held = hotkey == HOTKEY_SERVICE_MENU ? SERVICE_MENU_FRAMES : 0;
		}
		hotkey_was_down[hotkey] = down;
	}
	for (int hotkey = HOTKEY_SAVE_STATE; hotkey <= HOTKEY_SLOT_NEXT; hotkey++)
	{
		const bool down = hotkey_down(hotkey);

		if (down && !hotkey_was_down[hotkey])
		{
			if (hotkey == HOTKEY_SLOT_PREVIOUS || hotkey == HOTKEY_SLOT_NEXT)
				state_slot_hotkey(hotkey == HOTKEY_SLOT_NEXT ? 1 : -1);
			else
				state_action(hotkey == HOTKEY_SAVE_STATE);
		}
		hotkey_was_down[hotkey] = down;
	}
}

/* what the player holds on their keys and gamepad: the board's input bits, 1 = held */
static uint16_t held_inputs(int player)
{
	const Uint8 *const keys = SDL_GetKeyboardState(NULL);
	uint16_t pressed = pad_inputs(player);

	for (int action = 0; action < ACTIONS; action++)
		for (int binding = 0; binding < BINDINGS_MAX; binding++)
			if (options.keys[player][action][binding] != SDL_SCANCODE_UNKNOWN
					&& keys[options.keys[player][action][binding]])
				pressed |= settings_action_bits[action];
	return pressed;
}

/* what the game does not see until it is let go: what was held as the menu closed (the A that chose "Resume" is
   no bomb) */
static uint16_t ignored[2];

static void ignore_held_inputs(void)
{
	ignored[0] = held_inputs(0);
	ignored[1] = held_inputs(1);
}

/* The inputs from the keys and the gamepads held: active low */
/* Left and right held together, or up and down: the one pressed last counts while both are held (the other again
   once it is let go), as a keyboard player expects (DoDonPachi Recomp issue #3). Both pressed in the same frame:
   neither wins, both go to the board as before. Off ([game] last_direction_wins false): the board gets both, as the
   arcade's own wiring gives them (the game stops the ship). On the inputs as the board gets them: replays have it */
static uint16_t last_direction(int player, uint16_t held)
{
	static uint16_t before[2], last[2];    /* last frame's, and the direction of each pair pressed last */
	static const uint16_t pairs[2][2] = { { CAVE_LEFT, CAVE_RIGHT }, { CAVE_UP, CAVE_DOWN } };
	const uint16_t pressed = (uint16_t)(held & ~before[player]);

	before[player] = held;
	for (int pair = 0; pair < 2; pair++)
	{
		const uint16_t a = pairs[pair][0], b = pairs[pair][1];

		if ((pressed & a) && !(pressed & b))
			last[player] = (uint16_t)((last[player] & ~b) | a);
		else if ((pressed & b) && !(pressed & a))
			last[player] = (uint16_t)((last[player] & ~a) | b);
		if (options.last_direction_wins && (held & a) && (held & b) && (last[player] & (a | b)))
			held = (uint16_t)(held & ~(a | b)) | (last[player] & (a | b));
	}
	return held;
}

/* ---- a new game from a reset of its own (the owner, 07-12-2026: a replay begun at its game, not at the board's
   switch-on): a Start outside a game resets the board and runs it, unseen, to the ship select (quick_start), so the
   replay's inputs from that reset are only the short way there however long the session has been ---- */

#define QUICK_START_MOST   3000u    /* frames at most from the reset to the ship select (it takes about 430) */

static int quick_start_wanted = -1;    /* the player whose Start began a new game this frame, or -1 */
static bool quick_starting;            /* its frames running: none drawn */

static unsigned credits_now(void)
{
	return cave_board_description->credits
		? *(const uint16_t *)cave_work_ram_at(cave_board_description->credits->credits, 2u) : 0u;
}

static unsigned credits_needed(void)
{
	const cave_credits_desc *const c = cave_board_description->credits;

	return c && (*cave_work_ram_byte(c->two_credits) >> c->two_credits_bit & 1u) ? 2u : 1u;
}

/* a Start now would begin a new game: none going (the attract mode or the title: modes 0-5 and 9, not the test
   mode's $D), the board past its self-test, and a credit for it or free play */
static bool quick_start_now(void)
{
	const unsigned mode = game_mode_raw();

	if (replay_playing() || training_active || booting() || !cave_board_description->credits
			|| game_mode_playing() || !(mode <= 5u || mode == 9u))
		return false;
	return options.free_play || credits_now() >= credits_needed();
}

static void read_keys(void)
{
	uint16_t pressed[2];
	static bool start_before[2];

	for (int player = 0; player < 2; player++)
	{
		const uint16_t held = last_direction(player, held_inputs(player));

		ignored[player] &= held;    /* (let go: seen again) */
		pressed[player] = (uint16_t)(held & ~ignored[player]);
	}
	for (int player = 0; player < 2; player++)
	{
		const bool start = (pressed[player] & CAVE_START) != 0;

		if (start && !start_before[player] && quick_start_wanted < 0 && quick_start_now())
			quick_start_wanted = player;    /* (main's loop: quick_start, before this frame runs) */
		start_before[player] = start;
	}
	if (service_held)
	{
		pressed[0] |= CAVE_SERVICE;
		if (!booting())
			service_held--;    /* (held all through the self-test: its frames are run at once since 0.10.0) */
	}
	cave_board.in0 = (uint16_t)~pressed[0];
	cave_board.in1 = (uint16_t)~pressed[1];
}

static void show_problem(const char *problem)
{
	fprintf(stderr, "The game does not start: %s\n", problem);
	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "DonPachi", problem, NULL);
}

/* ---- the game's data: extracted from the ROM set on the first run, read from then on (no .zip needed) ---- */

/* beside the program: each version's set's contents (never in the repository) */
static const char *const data_files[DONPACHI_VERSIONS] = { "donpachi_usa.dat", "donpachi_jpn.dat" };

static bool data_extracted;
static bool version_fell_back;    /* the settings' Japanese version not there at the start: the US one */

/* the US data just extracted (the first run): the Japanese version's too if its set is there, so that choosing JAPAN
   later needs no window (a build without the Japanese program: nothing). Not when its data is there already */
static bool japan_wanted(const char *japan_path)
{
	FILE *const file = program_has_version(DONPACHI_JAPAN) ? fopen(japan_path, "rb") : NULL;

	if (file)
		fclose(file);
	return program_has_version(DONPACHI_JAPAN) && !file;
}

/* The version's extracted data beside the program; without it (the first run, or a damaged file), the ROM set ('rom'
   in the settings), then its contents saved as the data for next time. 'rom_given': the command line's --rom, read
   (and extracted) whatever data there is. The Japanese set shares 7 of its 9 chips with the US one: with only
   donpachij.zip at hand, the rest is the US set's (its data, read first: rom_set_load_japan_over) */
static const char *game_data_open(int version, bool rom_given)
{
	char path[1024], japan_path[1024];
	const char *data_problem = "--rom given", *rom_problem, *save_problem;

	snprintf(path, sizeof(path), "%s%s", paths_folder(), data_files[version]);
	if (!rom_given && (data_problem = rom_set_load_data_version(path, (donpachi_version)version)) == NULL)
		return NULL;
	if ((rom_problem = rom_set_load_version(options.rom, (donpachi_version)version)) != NULL
			&& version == DONPACHI_JAPAN)
	{
		/* (the clone's .zip alone: the US set's other chips, from its data or its set) */
		if ((rom_set.program && rom_set.version == DONPACHI_US) || game_data_open(DONPACHI_US, false) == NULL)
			rom_problem = rom_set_load_japan_over(options.rom);
	}
	if (rom_problem != NULL)
	{
		/* no data and no set: a window asks for the set to be dropped onto it */
		bool saved;

		fprintf(stderr, "%s (%s): the ROM set is asked for\n", rom_problem, data_problem);
		snprintf(japan_path, sizeof(japan_path), "%s%s", paths_folder(), data_files[DONPACHI_JAPAN]);
		if (version == DONPACHI_US && japan_wanted(japan_path))
		{
			/* (the first run: the US set, then the Japanese one in the same window, or both from a merged set) */
			bool japan_saved;

			if (!rom_drop_screen_both(path, japan_path, "NO DONPACHI_USA.DAT, AND NO DONPACHI.ZIP IN THE 'ROM' FOLDER",
					&saved, &japan_saved))
				return "";
		}
		else if (!rom_drop_screen_version(path, version == DONPACHI_JAPAN
				? "NO DONPACHI_JPN.DAT, AND NO DONPACHIJ.ZIP IN THE 'ROM' FOLDER"
				: "NO DONPACHI_USA.DAT, AND NO DONPACHI.ZIP IN THE 'ROM' FOLDER", &saved, version))
			return "";    /* (the window closed: no game, no message) */
		data_extracted = saved;
		return NULL;
	}
	if ((save_problem = rom_set_save_data(path)) != NULL)
		fprintf(stderr, "the game's data was not saved: %s (the ROM set is read again next time)\n", save_problem);
	else
	{
		data_extracted = true;
		fprintf(stderr, "the game's data extracted from %s into %s\n", options.rom, path);
		snprintf(japan_path, sizeof(japan_path), "%s%s", paths_folder(), data_files[DONPACHI_JAPAN]);
		if (version == DONPACHI_US && japan_wanted(japan_path))
			rom_drop_japan_too(options.rom, path, japan_path);    /* (a merged set, or donpachij.zip beside it) */
	}
	return NULL;
}

/* ---- the pace: the board's frames 57.55 a second ---- */

/* The time the next frame is due, after the one due at 'due' (now 'now', a frame 'period' long). A frame the PC
   finished late (a hitch: another program busy, Windows' own work) is made up a tenth of a frame at a time: the
   frames after it come a little sooner (the game at most 11% fast, for a moment) until the board's time is caught
   up. Before 0.13.2 the next frames were run at once, one after another, until it was: two or three frames in one
   refresh of the screen, a jump forward ("as fast forward", a player's report on DoDonPachi Recomp). Late by more
   than 4 frames (the PC away: a window dragged, a breakpoint), the time is let go instead */
static Uint64 pace_next(Uint64 now, Uint64 due, Uint64 period)
{
	const Uint64 late = now > due ? now - due : 0u, made_up = late < period / 10u ? late : period / 10u;

	if (late > 4u * period)
		return now + period;
	return now + period - made_up;
}

/* ---- the sound: the board's samples (cave/sound.h), queued to SDL's audio device a frame at a time ---- */

#define AUDIO_AHEAD_MS     50u     /* silence queued at the start: what the device plays from while frames come */
#define AUDIO_MOST_MS      200u    /* past this much queued (the device's clock slower than the frame's), it starts
                                      again from AUDIO_AHEAD_MS: a skip, rarely */

static SDL_AudioDeviceID audio;

#define HQ_LEVEL           0.75f   /* the home versions' music against the arcade's (hq_songs.h): about as loud */
#define FRAME_OUTPUTS      ((unsigned)(CAVE_SOUND_RATE * (uint64_t)CAVE_FRAME_USEC / 1000000u))    /* (a frame's) */

/* (the output is stereo: the board's sound in both, the home versions' music in its own left and right) */
static Uint32 audio_bytes(unsigned milliseconds)
{
	return (Uint32)(CAVE_SOUND_RATE * milliseconds / 1000u * 2u * sizeof(int16_t));
}

static void audio_open(void)
{
	SDL_AudioSpec want, have;

	if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
	{
		fprintf(stderr, "no sound: %s\n", SDL_GetError());
		return;
	}
	SDL_zero(want);
	want.freq = (int)CAVE_SOUND_RATE;
	want.format = AUDIO_S16SYS;
	want.channels = 2;
	want.samples = 512;
	audio = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);    /* (SDL converts to what the device takes) */
	if (!audio)
	{
		fprintf(stderr, "no sound: %s\n", SDL_GetError());
		return;
	}
	SDL_PauseAudioDevice(audio, 0);
}

/* silence, so the device has something to play while the frames come */
static void audio_restart(void)
{
	static const int16_t silence[CAVE_SOUND_RATE * AUDIO_AHEAD_MS / 1000u * 2u];

	SDL_ClearQueuedAudio(audio);
	SDL_QueueAudio(audio, silence, (Uint32)sizeof(silence));
}

/* mono to stereo, the volume over it all, to the device */
static void audio_put(const int16_t *mono, int16_t *stereo, unsigned count)
{
	for (unsigned index = 0; index < count; index++)
		stereo[index * 2u] = stereo[index * 2u + 1u] = mono[index];
}

static void audio_send(int16_t *stereo, unsigned count)
{
	if (options.volume < 100)
		for (unsigned index = 0; index < count * 2u; index++)
			stereo[index] = (int16_t)(stereo[index] * options.volume / 100);
	SDL_QueueAudio(audio, stereo, (Uint32)(count * 2u * sizeof(int16_t)));
}

/* a frame of the game run unheard (fast forward, the boot's): its sound dropped, the home versions' music on as far */
static void audio_unheard(void)
{
	hq_songs_frame(options.hq_music);
	cave_sound_drop();
	hq_music_skip(FRAME_OUTPUTS);
}

/* the frame's samples to the device */
static void audio_queue(void)
{
	int16_t samples[2048], stereo[4096];
	unsigned count;

	hq_songs_frame(options.hq_music);    /* (the game's song: its track played in place of the arcade's) */
	if (!audio)
	{
		cave_sound_drop();
		return;
	}
	if (SDL_GetQueuedAudioSize(audio) > audio_bytes(AUDIO_MOST_MS))
		audio_restart();
	/* (the groups' levels, for the board's next sound: the SOUND page's; the music chip not heard at all with HQ MUSIC
	   on and a disc: its tracks play in its place, a moment of quiet while one is read, never the arcade's song
	   first; issue #8. The arcade's only for a song whose track couldn't be read) */
	cave_sound_set_level(CAVE_SOUND_MUSIC, hq_songs_mute_arcade(options.hq_music) ? 0.0f
		: (float)options.music_volume / 100.0f);
	cave_sound_set_level(CAVE_SOUND_EFFECTS, (float)options.effects_volume / 100.0f);
	cave_sound_set_level(CAVE_SOUND_VOICES, (float)options.voices_volume / 100.0f);
	while ((count = cave_sound_take(samples, 2048u)) > 0)
	{
		ui_sound_mix(samples, count);    /* (the port's own: the menus', the achievement pop-up's) */
		audio_put(samples, stereo, count);
		hq_music_mix(stereo, count, HQ_LEVEL * (float)options.music_volume / 100.0f);
		audio_send(stereo, count);
	}
}

/* the menu's frame, the game paused: its sounds (ui_sound.h) queued, with silence between them */
static void audio_menu_frame(void)
{
	static uint64_t made;    /* (the output's samples, kept exact from frame to frame) */
	int16_t samples[2048] = { 0 }, stereo[4096];
	unsigned count;

	if (!audio)
		return;
	made += (uint64_t)CAVE_SOUND_RATE * CAVE_FRAME_USEC;
	count = (unsigned)(made / 1000000u);
	made %= 1000000u;
	if (count > 2048u)
		count = 2048u;
	if (SDL_GetQueuedAudioSize(audio) > audio_bytes(AUDIO_MOST_MS))
		audio_restart();
	ui_sound_mix(samples, count);
	{
		/* (the SOUND page's example, at the level being set: the music's for VOLUME's too) */
		const float levels[UI_PREVIEWS] = { (float)options.music_volume / 100.0f,
			(float)options.effects_volume / 100.0f, (float)options.voices_volume / 100.0f };

		ui_sound_mix_preview(samples, count, levels);
	}
	audio_put(samples, stereo, count);
	audio_send(stereo, count);
}

/* ---- the EEPROM's file: loaded before the first frame, saved soon after the game changes it, and at the end ---- */

#define EEPROM_CHECK_FRAMES 60u    /* how often it is checked for changes: about a second */

static char eeprom_path[1024];
static uint16_t eeprom_saved[CAVE_EEPROM_WORDS];

/* The home defaults, for a new EEPROM: "C BUTTON FULL-AUTO" (test mode, configuration item 3: the board's own rapid
   fire on button C). Words 1 and 4 as the test mode writes them when that is the only setting changed from the ROM
   set's EEPROM: word 4's bit 2 is the setting (the game reads it at 034488 into $101287); word 1 goes from FFFB to
   FFFF (the game does not check it) */
static void eeprom_keep(bool always);

static void eeprom_home_defaults(void)
{
	cave_board.eeprom.words[1] = 0xFFFFu;
	cave_board.eeprom.words[4] |= 0x0004u;
}

/* each version's own EEPROM and high scores, beside the program (the settings' or --eeprom's EEPROM: the US one's) */
static const char *const eeprom_files[DONPACHI_VERSIONS] = { "donpachi.eeprom", "donpachi_jpn.eeprom" };
static const char *const hiscore_files[DONPACHI_VERSIONS] = { "donpachi.hiscore", "donpachi_jpn.hiscore" };

static void eeprom_open(const char *path)
{
	if (path && rom_set.version == DONPACHI_US)
		snprintf(eeprom_path, sizeof(eeprom_path), "%s", path);
	else
		snprintf(eeprom_path, sizeof(eeprom_path), "%s%s", paths_folder(), eeprom_files[rom_set.version]);
	switch (cave_eeprom_load(eeprom_path))
	{
	case 1:
		break;    /* (the player's own settings) */
	case 0:
		eeprom_home_defaults();
		eeprom_keep(true);
		break;
	default:
		fprintf(stderr, "%s is not an EEPROM of 128 bytes: the ROM set's is used (and saved over it)\n", eeprom_path);
		eeprom_home_defaults();
		break;
	}
	memcpy(eeprom_saved, cave_board.eeprom.words, sizeof(eeprom_saved));
}

static void eeprom_keep(bool always)
{
	const char *problem;

	if (!always && !memcmp(eeprom_saved, cave_board.eeprom.words, sizeof(eeprom_saved)))
		return;
	if ((problem = cave_eeprom_save(eeprom_path)) != NULL)
		fprintf(stderr, "%s: %s\n", eeprom_path, problem);
	else
		memcpy(eeprom_saved, cave_board.eeprom.words, sizeof(eeprom_saved));
}

/* ---- the picture ---- */

static uint32_t frame[VIDEO_WIDTH * VIDEO_HEIGHT], picture[VIDEO_WIDTH * VIDEO_HEIGHT];
static SDL_Renderer *renderer;
static SDL_Texture *texture;

/* the PC's time in each part of a frame, for the FPS meter's log (counter ticks, added up over its second) */
enum { SPENT_RUN, SPENT_LOOK_AHEAD, SPENT_DRAW, SPENT_SHOW, SPENT_PRESENT, SPENT_FILTER, SPENT_UPLOAD, SPENT_PARTS };
static Uint64 spent[SPENT_PARTS], spent_most[SPENT_PARTS];
static Uint64 spent_frame[SPENT_PARTS];    /* (this frame's, all its calls added: its most is a whole frame's too) */

static void spend(int part, Uint64 since)
{
	const Uint64 ticks = SDL_GetPerformanceCounter() - since;

	spent[part] += ticks;
	spent_frame[part] += ticks;
}

/* the picture from the board's memories, with the sprites latched last */
static void draw_picture(void)
{
	const Uint64 began = SDL_GetPerformanceCounter();

	video_set_dim(options.background_dim, 0x3u /* (layers 0 and 1: layer 2 is the text) */);    /* (GRAPHICS > BACKGROUND DIM) */
	/* (GRAPHICS > BY LAYER with a filter that can: the same picture, its layers and sprites kept apart too) */
	if (options.filter_layers && scaler_by_layer(options.filter) && options.crt == CRT_OFF)
		layer_filter_draw(frame, picture);
	else
	{
		video_draw(frame);
		video_rotated(frame, picture);
		layer_filter_forget();
	}
	spend(SPENT_DRAW, began);
}

/* ---- the renderer's guard (Cave68kSDK #1: old graphics cards, as CRT Emudriver's, crashing at once with the
   renderers other than the software one): donpachi.renderer beside the program holds the renderer from just before the
   window is made until its first GUARD_FRAMES pictures are shown, or the program ends as it should. Found at the next
   start, that start crashed (or was ended) first: the software renderer is set then, and saved ---- */
#define GUARD_FRAMES 120    /* (two seconds) */
static char guard_path[1100];
static int guard_frames;           /* pictures to show until the guard's file is taken away; 0 none */
static bool renderer_fell_back;    /* the last start's file found: the software renderer now (the menu says so) */

static void renderer_guard_clear(void)
{
	if (guard_frames > 0)
	{
		guard_frames = 0;
		remove(guard_path);
	}
}

static void renderer_guard_start(void)
{
	FILE *file;
	char name[32] = "";

	snprintf(guard_path, sizeof(guard_path), "%sdonpachi.renderer", paths_folder());
	if ((file = fopen(guard_path, "rb")) != NULL)
	{
		const size_t length = fread(name, 1, sizeof(name) - 1, file);

		name[length] = '\0';
		fclose(file);
		remove(guard_path);
		if (options.renderer != RENDERERS - 1)
		{
			fprintf(stderr, "renderer: the last start (%s) ended before its first pictures: the software renderer now "
				"([video] renderer = software; SETTINGS > GRAPHICS > RENDERER sets it back)\n", name[0] ? name : "?");
			options.renderer = file_options.renderer = RENDERERS - 1;
			settings_save(&file_options, settings_path);
			renderer_fell_back = true;
		}
	}
	if (options.renderer == RENDERERS - 1 || (file = fopen(guard_path, "wb")) == NULL)
		return;
	fputs(settings_renderer_names[options.renderer], file);
	fclose(file);
	guard_frames = GUARD_FRAMES;
	atexit(renderer_guard_clear);    /* (a crash ends the program without it: the file stays) */
}

/* the window's picture shown (with vsync, the wait for the monitor is here) */
static void present(void)
{
	const Uint64 began = SDL_GetPerformanceCounter();

	SDL_RenderPresent(renderer);
	spend(SPENT_PRESENT, began);
	if (guard_frames > 0 && --guard_frames == 0)
		remove(guard_path);    /* (the renderer works) */
}

/* The picture with the ships' hitboxes over it, when they are shown (hitbox.h): the boxes of the frame whose
   sprites the picture has, a frame back (two with arcade timing) */
static const uint32_t *with_hitboxes(const uint32_t *pixels)
{
	static uint32_t marked[VIDEO_WIDTH * VIDEO_HEIGHT];

	const bool ships = options.hitbox || (training_active && options.training_hitbox);

	if (!ships && !options.bullets)
		return pixels;
	memcpy(marked, pixels, sizeof(marked));
	hitbox_draw(marked, options.arcade_timing ? 2 : 1, ships, options.bullets);
	return marked;
}

/* ---- the picture in the window ([video]: scaling, smoothing, the pixel-art filter, scanlines or the CRT look,
   rotation) ---- */

/* the side panels beside the picture (widgets.h): when they are on, and the picture is not turned. Their width, in
   the game's pixels, is worked out from the screen's shape as each picture is shown: WIDGET_W at least, wider to
   fill a wider screen (as DoDonPachi Recomp's). The game's picture is never changed by them: it stays the arcade's
   240 x 320, at the same scale, between them */
static bool panels_shown(void)
{
	return options.panels != PANELS_OFF && options.rotate == ROTATE_NONE;
}

static SDL_Texture *panel_textures[2];          /* (WIDGET_MAX_W wide: the panel's width of them used) */
static uint32_t panel_pixels[2][WIDGET_MAX_W * WIDGET_H];
static int panel_width = WIDGET_W;

/* the picture's size on the screen, in the game's pixels: 240 x 320, or 320 x 240 turned for a monitor on its side;
   with the side panels, the panels' ('panels' wide) and their gaps' width too */
static int shown_width_with(int panels)
{
	if (panels_shown())
		return VIDEO_HEIGHT + 2 * (panels + WIDGET_GAP);
	return options.rotate == ROTATE_NONE ? VIDEO_HEIGHT : VIDEO_WIDTH;
}

static int shown_width(void)
{
	return shown_width_with(panel_width);
}

/* the panels' width for a screen of out_w x out_h: the scale is the picture's (the most the height allows, or the
   width with the narrowest panels), then the panels take the width left over at that scale */
static int panel_width_for(int out_w, int out_h)
{
	const float least = (float)(VIDEO_HEIGHT + 2 * (WIDGET_W + WIDGET_GAP));
	float scale = (float)out_h / (float)VIDEO_WIDTH;
	int width;

	if (options.scaling == VIDEO_STRETCH)
		return WIDGET_W;    /* (stretched to the whole window anyway) */
	if ((float)out_w / least < scale)
		scale = (float)out_w / least;
	if (options.scaling == VIDEO_INTEGER && scale >= 1.0f)
		scale = (float)(int)scale;
	if (scale <= 0.0f)
		return WIDGET_W;
	width = ((int)((float)out_w / scale) - VIDEO_HEIGHT) / 2 - WIDGET_GAP;
	return width < WIDGET_W ? WIDGET_W : width > WIDGET_MAX_W ? WIDGET_MAX_W : width;
}

/* ---- the gadget panels (gadgets.h): drawn at k of the screen's pixels a game's pixel, k the scale rounded (2 to
   5), so they are sharp; shown smoothed to the picture's scale. Only the gadgets that changed are drawn again and
   given to the graphics card (gadgets_dirty) ---- */

static uint32_t *gadget_pixels[2];
static SDL_Texture *gadget_textures[2];
static int gadget_k;

/* ready for k: false if there is no memory or no texture for them (the classic panels then) */
static bool gadgets_ready(int k)
{
	if (k == gadget_k && gadget_pixels[0] && gadget_textures[0] && gadget_textures[1])
		return true;
	for (int side = 0; side < 2; side++)
	{
		free(gadget_pixels[side]);
		gadget_pixels[side] = NULL;
		if (gadget_textures[side])
			SDL_DestroyTexture(gadget_textures[side]);
		gadget_textures[side] = NULL;
	}
	gadget_k = 0;
	for (int side = 0; side < 2; side++)
		if (!(gadget_pixels[side] = malloc((size_t)WIDGET_MAX_W * (size_t)k * (size_t)WIDGET_H * (size_t)k * 4u))
				|| !(gadget_textures[side] = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
					SDL_TEXTUREACCESS_STREAMING, WIDGET_MAX_W * k, WIDGET_H * k)))
			return false;
	gadget_k = k;
	gadgets_invalidate();    /* (new textures: drawn whole) */
	return true;
}

static bool draw_gadgets(const SDL_FRect *left, const SDL_FRect *right, float scale)
{
	/* (k: the scale rounded, 3 at 1080p's 3.375; drawn finer than the screen above that is not seen) */
	int k = (int)(scale + 0.5f);
	const char *title, *text;
	gadgets_dirty dirty;

	k = k < 2 ? 2 : k > 5 ? 5 : k;
	if (!gadgets_ready(k))
		return false;
	gadgets_draw(gadget_pixels[0], gadget_pixels[1], panel_width, k, &dirty);
	if (menu_help(&title, &text))
	{
		const gadgets_rect whole = { 0, 0, panel_width * k, WIDGET_H * k };

		gadgets_draw_help(gadget_pixels[1], panel_width, k, title, text);
		dirty.rect[1][0] = whole;
		dirty.count[1] = 1;
	}
	for (int side = 0; side < 2; side++)
	{
		const SDL_Rect source = { 0, 0, panel_width * k, WIDGET_H * k };
		const int pitch = panel_width * k;
		const Uint64 began = SDL_GetPerformanceCounter();

		for (int at = 0; at < dirty.count[side]; at++)
		{
			const gadgets_rect *const r = &dirty.rect[side][at];
			const SDL_Rect place = { r->x, r->y, r->w, r->h };

			SDL_UpdateTexture(gadget_textures[side], &place,
				gadget_pixels[side] + (size_t)r->y * (size_t)pitch + (size_t)r->x, pitch * (int)sizeof(uint32_t));
		}
		spend(SPENT_UPLOAD, began);
		SDL_SetTextureScaleMode(gadget_textures[side], SDL_ScaleModeLinear);
		SDL_RenderCopyF(renderer, gadget_textures[side], &source, side ? right : left);
	}
	return true;
}

static int shown_height(void)
{
	return options.rotate == ROTATE_NONE ? VIDEO_WIDTH : VIDEO_HEIGHT;
}

/* a point of the unturned picture's rectangle, turned about the centre (cx, cy) as the picture is */
static void turn(float x, float y, float cx, float cy, float *out_x, float *out_y)
{
	if (options.rotate == ROTATE_RIGHT)
	{
		*out_x = cx - (y - cy);
		*out_y = cy + (x - cx);
	}
	else if (options.rotate == ROTATE_LEFT)
	{
		*out_x = cx + (y - cy);
		*out_y = cy - (x - cx);
	}
	else
	{
		*out_x = x;
		*out_y = y;
	}
}

/* the picture made larger by the settings' pixel-art scaler (scaler.h), in a texture of its own; NULL when it is
   off (or there is no memory for it: the plain picture then). 'shown_w': the picture's width on the screen: where
   that is less than the copy's, the copy is shrunk smoothly whatever SMOOTHING says (sharp, it would lose lines) */
static SDL_Texture *filtered_picture(const uint32_t *pixels, float shown_w)
{
	static SDL_Texture *filtered;
	static uint32_t *filtered_pixels;
	static int filtered_factor;
	const int factor = scaler_factor(options.filter);

	if (factor <= 1)
		return NULL;
	if (factor != filtered_factor)
	{
		if (filtered)
			SDL_DestroyTexture(filtered);
		free(filtered_pixels);
		filtered_factor = 0;
		filtered_pixels = malloc((size_t)VIDEO_WIDTH * VIDEO_HEIGHT * (size_t)(factor * factor) * sizeof(uint32_t));
		filtered = filtered_pixels ? SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
			VIDEO_HEIGHT * factor, VIDEO_WIDTH * factor) : NULL;
		if (!filtered)
		{
			fprintf(stderr, "filter %s: %s\n", scaler_key(options.filter), filtered_pixels ? SDL_GetError() : "no memory");
			free(filtered_pixels);
			filtered_pixels = NULL;
			options.filter = SCALER_OFF;    /* (for this run: the plain picture) */
			return NULL;
		}
		filtered_factor = factor;
	}
	{
		Uint64 began = SDL_GetPerformanceCounter();

		/* (by layer when it is on and can be: else over the whole picture) */
		if (!options.filter_layers || !layer_filter_scale(options.filter, pixels, picture, filtered_pixels))
			scaler_run(options.filter, pixels, VIDEO_HEIGHT, VIDEO_WIDTH, filtered_pixels);
		spend(SPENT_FILTER, began);
		began = SDL_GetPerformanceCounter();
		SDL_UpdateTexture(filtered, NULL, filtered_pixels, VIDEO_HEIGHT * factor * (int)sizeof(uint32_t));
		spend(SPENT_UPLOAD, began);
	}
	SDL_SetTextureScaleMode(filtered, options.smooth || shown_w < (float)(VIDEO_HEIGHT * factor) - 0.5f
		? SDL_ScaleModeLinear : SDL_ScaleModeNearest);
	return filtered;
}

static void show_picture(const uint32_t *pixels)
{
	static const Uint8 darkness[4] = { 0, 70, 120, 170 };    /* (the scanlines' dark half: off, light, medium, heavy) */
	int out_w, out_h;
	float scale_x, scale_y, w, h, x, y, cx, cy;
	SDL_FRect unturned;

	{
		const Uint64 began = SDL_GetPerformanceCounter();

		SDL_UpdateTexture(texture, NULL, pixels, VIDEO_HEIGHT * (int)sizeof(uint32_t));
		spend(SPENT_UPLOAD, began);
	}
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	SDL_RenderClear(renderer);
	SDL_GetRendererOutputSize(renderer, &out_w, &out_h);
	if (panels_shown())
		panel_width = panel_width_for(out_w, out_h);
	scale_x = (float)out_w / (float)shown_width();
	scale_y = (float)out_h / (float)shown_height();
	if (options.scaling != VIDEO_STRETCH)
	{
		scale_x = scale_y = scale_x < scale_y ? scale_x : scale_y;
		if (options.scaling == VIDEO_INTEGER && scale_x >= 1.0f)
			scale_x = scale_y = (float)(int)scale_x;
	}
	w = (float)shown_width() * scale_x;
	h = (float)shown_height() * scale_y;
	x = ((float)out_w - w) / 2.0f;
	y = ((float)out_h - h) / 2.0f;
	if (options.scaling == VIDEO_INTEGER)
	{
		x = (float)(int)x;    /* (whole pixels: every game pixel the same size) */
		y = (float)(int)y;
	}
	if (panels_shown())
	{
		/* the panels at the sides, the picture between them: all at the picture's scale */
		const SDL_Rect source = { 0, 0, panel_width, WIDGET_H };
		const SDL_FRect left = { x, y, (float)panel_width * scale_x, WIDGET_H * scale_y };
		const SDL_FRect right = { x + w - (float)panel_width * scale_x, y, (float)panel_width * scale_x, WIDGET_H * scale_y };

		if (options.panels == PANELS_GADGETS && draw_gadgets(&left, &right, scale_y))
		{
			x += (float)(panel_width + WIDGET_GAP) * scale_x;
			w = VIDEO_HEIGHT * scale_x;
		}
		else
		{
			widgets_draw(panel_pixels[0], panel_pixels[1], panel_width);
			{
				/* (the menu up: its chosen entry explained on the right panel) */
				const char *title, *text;

				if (menu_help(&title, &text))
					widgets_draw_help(panel_pixels[1], panel_width, title, text);
			}
			for (int side = 0; side < 2; side++)
			{
				const Uint64 began = SDL_GetPerformanceCounter();

				SDL_UpdateTexture(panel_textures[side], &source, panel_pixels[side], panel_width * (int)sizeof(uint32_t));
				spend(SPENT_UPLOAD, began);
				SDL_SetTextureScaleMode(panel_textures[side], options.smooth ? SDL_ScaleModeLinear : SDL_ScaleModeNearest);
				SDL_RenderCopyF(renderer, panel_textures[side], &source, side ? &right : &left);
			}
			x += (float)(panel_width + WIDGET_GAP) * scale_x;
			w = VIDEO_HEIGHT * scale_x;
		}
	}
	cx = x + w / 2.0f;
	cy = y + h / 2.0f;
	/* the texture's rectangle before it is turned: 240 x 320 in its own shape */
	unturned.w = options.rotate == ROTATE_NONE ? w : h;
	unturned.h = options.rotate == ROTATE_NONE ? h : w;
	unturned.x = cx - unturned.w / 2.0f;
	unturned.y = cy - unturned.h / 2.0f;
	/* the arcade monitor's look (crt.c), when it is on and the renderer can: its own lines, not the scanlines */
	crt_set_curve(options.crt_curve < 0 ? CRT_CURVE_AS_LEVEL : options.crt_curve);
	if (options.crt != CRT_OFF && crt_draw(renderer, texture, pixels, unturned,
			options.rotate == ROTATE_RIGHT ? 90 : options.rotate == ROTATE_LEFT ? 270 : 0, options.crt))
	{
		present();
		return;
	}
	{
		/* the picture, or its pixel-art scaler's larger copy (the same size on the screen) */
		SDL_Texture *const filtered = filtered_picture(pixels, unturned.w);

		SDL_RenderCopyExF(renderer, filtered ? filtered : texture, NULL, &unturned,
			options.rotate == ROTATE_RIGHT ? 90.0 : options.rotate == ROTATE_LEFT ? 270.0 : 0.0, NULL, SDL_FLIP_NONE);
	}

	/* the scanlines: the arcade monitor's lines are the board's rows, the picture's columns (the monitor stands on
	   its side in the cabinet): the dark half of each, turned with the picture; none when a line is under 2 pixels */
	if (options.scanlines > 0 && unturned.w / VIDEO_HEIGHT >= 2.0f)
	{
		static SDL_FRect lines[VIDEO_HEIGHT];
		const float band = unturned.w / VIDEO_HEIGHT;

		for (int line = 0; line < VIDEO_HEIGHT; line++)
		{
			const float x0 = unturned.x + band * (float)line + band * 0.5f, x1 = unturned.x + band * (float)(line + 1);
			float ax, ay, bx, by;

			turn(x0, unturned.y, cx, cy, &ax, &ay);
			turn(x1, unturned.y + unturned.h, cx, cy, &bx, &by);
			lines[line].x = ax < bx ? ax : bx;
			lines[line].y = ay < by ? ay : by;
			lines[line].w = ax < bx ? bx - ax : ax - bx;
			lines[line].h = ay < by ? by - ay : ay - by;
		}
		SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
		SDL_SetRenderDrawColor(renderer, 0, 0, 0, darkness[options.scanlines & 3]);
		SDL_RenderFillRectsF(renderer, lines, VIDEO_HEIGHT);
	}
	present();
}

/* ---- the FPS meter (F9, or the graphics options' FPS METER: [video] show_fps) ---- */

/* Counted over about a second, then shown: the game's own frames (the board's less its frames of slowdown), the
   board's frames run (57.55 a second at the board's pace; fewer: the PC can't keep up), the pictures shown, the
   frames the PC came to its frame's time late (its work and the picture's took longer than a frame), and the
   milliseconds a frame's work and picture take the PC, on average and at most */
static struct
{
	Uint64 since;                   /* the counter when this second began */
	unsigned game_frames, board_frames, windows, late;
	Uint64 work, work_most;         /* (counter ticks) */
	char lines[3][32];
	widgets_meter shown;            /* the last second's, for the side panel (widgets.h) */
} meter;

static void meter_board_frame(void)
{
	meter.board_frames++;
	if (!program_frame_lagged())
		meter.game_frames++;
}

static void meter_log_second(double seconds);

/* At the frame's end, before its wait: 'began' when its work began, 'next' when the next frame is due */
static void meter_frame_end(Uint64 began, Uint64 next)
{
	const Uint64 frequency = SDL_GetPerformanceFrequency(), now = SDL_GetPerformanceCounter();
	const Uint64 work = now - began;

	for (int part = 0; part < SPENT_PARTS; part++)
	{
		/* (a part's most: the frame's whole time in it, as its average is a frame's: the uploads are several) */
		if (spent_frame[part] > spent_most[part])
			spent_most[part] = spent_frame[part];
		spent_frame[part] = 0;
	}
	meter.windows++;
	meter.work += work;
	if (work > meter.work_most)
		meter.work_most = work;
	if (now > next)
		meter.late++;
	if (!meter.since)
		meter.since = now;
	else if (now - meter.since >= frequency)
	{
		const double seconds = (double)(now - meter.since) / (double)frequency;
		const double ms = 1000.0 / (double)frequency;

		snprintf(meter.lines[0], sizeof(meter.lines[0]), "GAME %.1f FPS", meter.game_frames / seconds);
		snprintf(meter.lines[1], sizeof(meter.lines[1]), "BOARD %.1f  WINDOW %.1f", meter.board_frames / seconds,
			meter.windows / seconds);
		snprintf(meter.lines[2], sizeof(meter.lines[2]), "LATE %u  WORK %.1f/%.1fMS", meter.late,
			meter.windows ? (double)meter.work * ms / meter.windows : 0.0, (double)meter.work_most * ms);
		meter.shown.game = meter.game_frames / seconds;
		meter.shown.board = meter.board_frames / seconds;
		meter.shown.windows = meter.windows / seconds;
		meter.shown.late = meter.late;
		meter.shown.work = meter.windows ? (double)meter.work * ms / meter.windows : 0.0;
		meter.shown.work_most = (double)meter.work_most * ms;
#ifdef METER_LOG
		fprintf(stderr, "%s | %s | %s\n", meter.lines[0], meter.lines[1], meter.lines[2]);
#endif
		if (options.show_fps)
			meter_log_second(seconds);
		memset(spent, 0, sizeof(spent));
		memset(spent_most, 0, sizeof(spent_most));
		meter.since = now;
		meter.game_frames = meter.board_frames = meter.windows = meter.late = 0;
		meter.work = meter.work_most = 0;
	}
}

/* The log: while the meter is on, its second written to donpachi_fps.log beside the program (started again each
   run), with the settings and the renderer at its top, and the PC's time in each part of a frame: RUN the game's
   frames (with their sound), LOOK autobomb's look-ahead (autobomb.h), DRAW the pictures drawn, SHOW the picture put in
   the window (the filter, the CRT look, PRESENT: with vsync the wait for the monitor) */
static FILE *meter_log;

static void meter_log_open(void)
{
	char path[1024];
	SDL_RendererInfo info;
	SDL_DisplayMode mode;
	int w = 0, h = 0, out_w = 0, out_h = 0;
	const time_t now = time(NULL);
	char when[64];

	snprintf(path, sizeof(path), "%sdonpachi_fps.log", paths_folder());
	if (!(meter_log = fopen(path, "w")))
		return;
	strftime(when, sizeof(when), "%Y-%m-%d %H:%M:%S", localtime(&now));
	fprintf(meter_log, "DonPachi FPS log, %s\n", when);
	if (renderer && SDL_GetRendererInfo(renderer, &info) == 0)
		fprintf(meter_log, "renderer %s%s%s\n", info.name, info.flags & SDL_RENDERER_ACCELERATED ? " accelerated" : "",
			info.flags & SDL_RENDERER_PRESENTVSYNC ? " vsync" : "");
	fprintf(meter_log, "renderer setting %s\n", settings_renderer_names[options.renderer]);
	if (window)
	{
		SDL_GetWindowSize(window, &w, &h);
		if (SDL_GetWindowDisplayMode(window, &mode) == 0)
			fprintf(meter_log, "display %dx%d at %d Hz\n", mode.w, mode.h, mode.refresh_rate);
	}
	if (renderer)
		SDL_GetRendererOutputSize(renderer, &out_w, &out_h);
	fprintf(meter_log, "window %dx%d (drawn %dx%d)%s\n", w, h, out_w, out_h, options.fullscreen ? " full screen" : "");
	fprintf(meter_log, "settings: vsync %s, crt %d%%, filter %s, scaling %s, smooth %s, scanlines %s, rotate %s, "
		"input timing %s, slowdown %s, sound %s\n", options.vsync ? "on" : "off", options.crt,
		scaler_key(options.filter), settings_scaling_names[options.scaling], options.smooth ? "on" : "off",
		settings_scanline_names[options.scanlines & 3], settings_rotate_names[options.rotate],
		options.arcade_timing ? "arcade" : "fast", options.slowdown ? "on" : "off", audio ? "on" : "off");
	fputs("each second: GAME the game's frames, BOARD the board's (57.55), WINDOW the pictures shown, LATE the frames"
		" the PC ran late, WORK a frame's ms (average / most); then each part's ms a frame (average / most); SHOW"
		" holds PRESENT, FILTER (the pixel-art scaler) and UPLOAD (the pictures given to the graphics card)\n",
		meter_log);
	fflush(meter_log);
}

static void meter_log_second(double seconds)
{
	const double ms = 1000.0 / (double)SDL_GetPerformanceFrequency();
	static const char *const names[SPENT_PARTS] = { "run", "look", "draw", "show", "present", "filter", "upload" };
	const unsigned windows = meter.windows ? meter.windows : 1u;
	char when[16];
	const time_t now = time(NULL);

	if (!meter_log)
		meter_log_open();
	if (!meter_log)
		return;
	strftime(when, sizeof(when), "%H:%M:%S", localtime(&now));
	fprintf(meter_log, "%s  game %5.1f  board %5.1f  window %5.1f  late %2u  work %5.2f/%5.2f |", when,
		meter.game_frames / seconds, meter.board_frames / seconds, meter.windows / seconds, meter.late,
		(double)meter.work * ms / windows, (double)meter.work_most * ms);
	for (int part = 0; part < SPENT_PARTS; part++)
		fprintf(meter_log, "  %s %5.2f/%5.2f", names[part], (double)spent[part] * ms / windows,
			(double)spent_most[part] * ms);
	fputc('\n', meter_log);
	fflush(meter_log);
}

/* The picture with the meter over its corner, when it is on and there are no side panels to show it on (owner: never
   over the game when it can be beside it): with them, on the right panel (widgets_set_meter) */
static const uint32_t *with_meter(const uint32_t *pixels)
{
	static uint32_t out[VIDEO_WIDTH * VIDEO_HEIGHT];
	const char *const lines[3] = { meter.lines[0], meter.lines[1], meter.lines[2] };

	meter.shown.on = options.show_fps && meter.lines[0][0] && panels_shown();
	widgets_set_meter(&meter.shown);
	if (!options.show_fps || !meter.lines[0][0] || panels_shown())
		return pixels;
	memcpy(out, pixels, sizeof(out));
	menu_put_meter(out, lines, 3);
	return out;
}

/* ---- the big HIT display: the game's own hidden option, set without its stick command ---- */

/* $101738 (a byte): bit 0 player 1's, bit 1 player 2's, set by Up + Left then A + Start during a game (Down + Right then A +
   Start clears it; the game clears both as a game starts): the GP window's HIT count in the large font all the time,
   and the best chain shown between chains (draw_chain_hud). Cosmetic only. With the option on the bits are kept set
   while a game is played; turned off, they are cleared once, and the command works as on the board again */
#define BIG_HIT_FLAGS 0x101738u

static void big_hit_frame(void)
{
	uint8_t *const flags = cave_work_ram_byte(BIG_HIT_FLAGS);    /* (a byte) */

	if (options.big_hit && *(const uint16_t *)cave_work_ram_at(0x1018ECu, 2) == 7u)
	{
		*flags |= 3u;
		big_hit_set = true;
	}
	else if (!options.big_hit && big_hit_set)
	{
		*flags &= (uint8_t)~3u;
		big_hit_set = false;
	}
}

/* ---- what the options menu does (menu.h's menu_host) ---- */

static void menu_reset(bool service_menu)
{
	if (replay_playing())
		replay_stop();    /* (the player's own EEPROM back) */
	replay_keep(false);    /* (one waiting was answered before this: see the menu's MAIN MENU) */
	program_reset();
	replay_reset();
	crash_log_reset(program_slowdown(), (int)rom_set.version);
	free_play_reset();
	hiscore_reset();
	ai_player_reset();
	autobomb_reset();
	big_hit_set = false;
	training_active = false;
	service_held = service_menu ? SERVICE_MENU_FRAMES : 0;
}

/* full screen as the settings have it: borderless (a window over the desktop) or exclusive */
static Uint32 fullscreen_flag(void)
{
	return options.exclusive ? SDL_WINDOW_FULLSCREEN : SDL_WINDOW_FULLSCREEN_DESKTOP;
}

static void set_fullscreen(void)
{
	const Uint32 now = SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN_DESKTOP;

	if (now == fullscreen_flag())
		return;
	if (now)
		SDL_SetWindowFullscreen(window, 0);    /* (from one kind to the other: out of it first) */
	if (options.exclusive)
	{
		/* the desktop's own mode: no change of resolution or refresh rate */
		SDL_DisplayMode desktop;
		const int display = SDL_GetWindowDisplayIndex(window);

		if (display >= 0 && SDL_GetDesktopDisplayMode(display, &desktop) == 0)
			SDL_SetWindowDisplayMode(window, &desktop);
	}
	SDL_SetWindowFullscreen(window, fullscreen_flag());
}

/* the monitor the window was last put on (settings.monitor): moved only when the setting changes, so a window
   dragged to another monitor stays there otherwise */
static int monitor_shown;

/* the window to the monitor the settings name: out of full screen, then its size and centred there (full screen
   again after, by menu_apply_window) */
static void window_to_monitor(void)
{
	int display;

	monitor_shown = options.monitor;
	settings_monitor_use(options.monitor);
	display = settings_monitor_display();
	if (SDL_GetWindowDisplayIndex(window) == display)
		return;
	if (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN_DESKTOP)
		SDL_SetWindowFullscreen(window, 0);
	SDL_SetWindowSize(window, shown_width_with(WIDGET_W) * options.scale, shown_height() * options.scale);
	SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED_DISPLAY(display), SDL_WINDOWPOS_CENTERED_DISPLAY(display));
}

static void menu_apply_window(void)
{
	if (options.monitor != monitor_shown)
		window_to_monitor();
	if (options.fullscreen)
		set_fullscreen();
	else
	{
		SDL_SetWindowFullscreen(window, 0);
		SDL_SetWindowSize(window, shown_width_with(WIDGET_W) * options.scale, shown_height() * options.scale);
	}
}

/* the filter and vsync, as the settings have them */
static void menu_apply_video(void)
{
	SDL_SetTextureScaleMode(texture, options.smooth ? SDL_ScaleModeLinear : SDL_ScaleModeNearest);
	if (SDL_RenderSetVSync(renderer, options.vsync ? 1 : 0) != 0)
		fprintf(stderr, "vsync: %s\n", SDL_GetError());
}

/* As the vblank interrupt returns: the debug tools (own_cheats.h), and the picture drawn there with arcade timing */
static void after_vblank(void)
{
	own_cheats_after_vblank();
	if (options.arcade_timing && !quick_starting)
		draw_picture();
}

/* The game options' C AUTO FIRE: the test mode's "C BUTTON FULL-AUTO", word 4's bit 2 of the EEPROM (kept in its
   file), and the game's copy of it ($101287 bit 2, read from the EEPROM at boot, looked at each frame: button C's
   shot every other frame) at once. A replay: the write kept in it (replay_patch); a crash log can't have it. Not
   while a replay plays: its EEPROM is the replay's */
static void menu_set_c_auto(bool on)
{
	uint8_t *const settings_byte = cave_work_ram_byte(0x101287u);

	if (replay_playing())
		return;
	cave_board.eeprom.words[4] = (uint16_t)(on ? cave_board.eeprom.words[4] | 0x0004u
		: cave_board.eeprom.words[4] & ~0x0004u);
	if (!(*settings_byte & 4u) != !on)
	{
		*settings_byte = (uint8_t)(on ? *settings_byte | 4u : *settings_byte & ~4u);
		replay_patch(0x101287u, 1u);
		crash_log_not_replayable("C AUTO FIRE changed part way");
	}
}

static void menu_apply_timing(void)
{
	if (options.arcade_timing)
		draw_picture();    /* (the picture until the next interrupt draws it) */
}

/* ---- the save states (cave/program.h): STATE_SLOTS of them, in memory, until the program closes ---- */

/* a training game's place (RETRY TRAINING goes back to it), with its setup (its attempts' replays begin there): shared
   by the training and the save states taken in it, kept while one of them is; one of those loaded, the training goes
   on from it (save states in training, as DoDonPachi Recomp's issue #7) */
typedef struct
{
	program_state *state;
	void *panels;               /* (the side panels' run there: widgets.h) */
	training_setup setup;
	int refs;
} kept_place;

static kept_place *training_now;    /* the training game's (or the last one's) */

static kept_place *place_kept(kept_place *place)
{
	if (place)
		place->refs++;
	return place;
}

static void place_let_go(kept_place *place)
{
	if (place && --place->refs == 0)
	{
		program_state_free(place->state);
		free(place->panels);
		free(place);
	}
}

static struct
{
	program_state *state;
	void *panels;                   /* (the side panels' run, as it was: widgets.h) */
	char name[STATE_NAME_MAX + 1];
	char made[STATE_NAME_MAX + 1];  /* the name made from the game (the name again when the player's is cleared) */
	bool named;                     /* the player's own name (kept when the slot is saved over), not the one made */
	kept_place *place;              /* saved in a training game: its place (NULL: an arcade game's) */
	char detail[2][32];             /* what it holds, for the menu: the ship and area, the score and when */
} slots[STATE_SLOTS];
static int state_slot;             /* the slot save and load use */
static int training_retry = -1;    /* a training game's: the slot a miss goes back to (the last saved or loaded in it,
                                      as F5 always set it), or -1: its place */
static bool state_loaded;          /* this game went back to a save state, or had a cheat on: its scores are not kept
                                      (hiscore.h) */
static bool ship_was_alive;
static int retry_in;               /* frames to the retry, after a miss */
static unsigned training_stage;    /* the stage the training game is in: when it changes (past the area's BONUS
                                      screen), the training game is over */

static void state_put_back(const program_state *state, const void *panels);

/* A new game for 'player' from a reset of its own: the board reset (as F3), then run unseen with the port's own
   inputs, a coin (as free play's: held 6 frames, let go 6) until it has the credits a game takes, then Start the same
   way until the game takes one, then on to the ship select. Every frame as the main loop runs one (recorded with its
   flags and the high score table's patch, the panels, the achievements), none drawn: about 430 frames, a tenth of a
   second. The replay of this game begins at this reset (replay.c: its game's first frame, the select) */
static void quick_start(int player)
{
	uint16_t *const port = player ? &cave_board.in1 : &cave_board.in0;
	unsigned taken_from = 0;
	int phase = 0;    /* (0 the coins, 1 Start, 2 taken: on to the select) */

	replay_keep(false);    /* (one waiting was answered: the question comes at the game over) */
	program_reset();
	replay_reset();
	crash_log_reset(program_slowdown(), (int)rom_set.version);
	free_play_reset();
	hiscore_reset();
	ai_player_reset();
	autobomb_reset();
	big_hit_set = false;
	service_held = 0;
	quick_starting = true;
	for (unsigned frame = 0; frame < QUICK_START_MOST; frame++)
	{
		const bool held = frame % 12u < 6u;

		if (frame > 0u && !program_frame_lagged() && game_mode_raw() == 0xBu)
			break;
		cave_board.in0 = cave_board.in1 = 0xFFFFu;
		if (frame > 0u && !booting())
		{
			if (phase == 0 && credits_now() >= credits_needed())
			{
				phase = 1;
				taken_from = credits_now();
			}
			if (phase == 1 && credits_now() < taken_from)
				phase = 2;
			if (phase == 0 && held)
				*port &= (uint16_t)~CAVE_COIN;
			else if (phase == 1 && held)
				*port &= (uint16_t)~CAVE_START;
		}
		replay_input(cave_board.in0, cave_board.in1, options.big_hit ? REPLAY_BIG_HIT : 0u);
		crash_log_frame(options.big_hit ? CRASH_LOG_BIG_HIT : 0u);
		program_run_frame();
		big_hit_frame();
		cheats_apply();
		if (cheats_any_on())
		{
			replay_taint();
			crash_log_not_replayable("a cheat was on");
		}
		audio_unheard();
		widgets_set_clean(!state_loaded && !cheats_any_on() && !options.autobomb && program_slowdown());
		widgets_frame();
		hiscore_frame(options.save_high_scores, !state_loaded);
		if (hiscore_take_put_back())
		{
			replay_patch(0x101846u, 0x5Au);    /* (the table) */
			replay_patch(0x101782u, 4u);       /* (the HUD's HIGH) */
			crash_log_table(hiscore_put_back_table());
		}
		achievements_frame(!state_loaded && !cheats_any_on());
		stats_frame(!state_loaded && !cheats_any_on(), widgets_take_defeats());
		replay_after_frame();
	}
	quick_starting = false;
	free_play_reset();
	ignore_held_inputs();    /* (the Start that began it, still held, chooses nothing at the select) */
	video_latch_sprites();
}

static void slot_clear(int slot)
{
	program_state_free(slots[slot].state);
	free(slots[slot].panels);
	place_let_go(slots[slot].place);
	memset(&slots[slot], 0, sizeof(slots[slot]));
	if (training_retry == slot)
		training_retry = -1;
}

static unsigned ram_word(uint32_t address)
{
	return *(const uint16_t *)cave_work_ram_at(address, 2);
}

/* a score as the game shows it, with commas */
static void score_with_commas(uint32_t value, char *out, size_t size)
{
	char digits[16], grouped[24];
	const int length = snprintf(digits, sizeof(digits), "%lu", (unsigned long)value);
	int put = 0;

	for (int at = 0; at < length; at++)
	{
		grouped[put++] = digits[at];
		if ((length - 1 - at) % 3 == 0 && at < length - 1)
			grouped[put++] = ',';
	}
	grouped[put] = '\0';
	snprintf(out, size, "%s", grouped);
}

/* the slot's name made from the game as it is (its area and ship; TR for a training game's), and its lines for the
   menu */
static void slot_describe(int slot)
{
	const unsigned stage = ram_word(0x101A40u), loop = ram_word(0x101A42u);
	const unsigned ship = ram_word(0x102158u + 0x1Cu) % 3u;
	const bool playing = game_mode_playing(), training = slots[slot].place != NULL;
	const uint32_t bcd = ram_word(0x10177Au) << 16 | ram_word(0x10177Cu);
	uint32_t points = 0;
	char where[16], score[24];
	const time_t now = time(NULL);
	const struct tm *const local = localtime(&now);

	for (int digit = 7; digit >= 0; digit--)
		points = points * 10u + (bcd >> (digit * 4) & 15u);
	if (!playing)
		snprintf(where, sizeof(where), "NO GAME");
	else if (stage < 5u && loop < 2u)
		snprintf(where, sizeof(where), "AREA %u", loop * 5u + stage + 1u);
	else
		snprintf(where, sizeof(where), "ALL CLEAR");    /* (past area 10: its ending) */
	if (playing)
		snprintf(slots[slot].name, sizeof(slots[slot].name), "%s%s TYPE-%c", training ? "TR " : "", where, 'A' + ship);
	else
		snprintf(slots[slot].name, sizeof(slots[slot].name), "NO GAME");
	snprintf(slots[slot].made, sizeof(slots[slot].made), "%s", slots[slot].name);
	slots[slot].named = false;
	score_with_commas(points, score, sizeof(score));
	if (playing)
		snprintf(slots[slot].detail[0], sizeof(slots[slot].detail[0]), "%sTYPE-%c  %s", training ? "TRAINING  " : "",
			'A' + ship, where);
	else
		snprintf(slots[slot].detail[0], sizeof(slots[slot].detail[0]), "NO GAME");
	if (local)
		snprintf(slots[slot].detail[1], sizeof(slots[slot].detail[1]), "%s  %02d:%02d", score, local->tm_hour,
			local->tm_min);
	else
		snprintf(slots[slot].detail[1], sizeof(slots[slot].detail[1]), "%s", score);
}

/* A save state taken in a training game, loaded when that training isn't the one going on: its training again, from
   its place (RETRY to it, its attempts' replays from it), the state put back after */
static void training_go_on(kept_place *place)
{
	place_let_go(training_now);
	training_now = place_kept(place);
	program_state_load(place->state);
	replay_begin_training(&place->setup);    /* (at the place: the next attempt's replay begins there) */
	training_active = true;
	training_stage = ram_word(0x101A40u);
}

static void slot_load(int slot)
{
	kept_place *const place = slots[slot].place;

	if (place && (!training_active || place != training_now))
		training_go_on(place);
	else if (!place)
		training_active = false;    /* (an arcade game's state: not a training game now) */
	state_put_back(slots[slot].state, slots[slot].panels);
	if (place)
	{
		training_retry = slot;    /* (a miss comes back here, as to the place before) */
		ship_was_alive = true;
		retry_in = 0;
	}
}

static void state_action(bool save)
{
	char text[48];

	if (save)
	{
		program_state *const state = program_state_save();
		void *const panels = widgets_state_save();
		char name[STATE_NAME_MAX + 1];
		const bool named = slots[state_slot].named;

		if (!state || !panels)
		{
			program_state_free(state);
			free(panels);
			menu_notice("NO MEMORY FOR A SAVE STATE");
			return;
		}
		snprintf(name, sizeof(name), "%s", slots[state_slot].name);
		slot_clear(state_slot);
		slots[state_slot].state = state;
		slots[state_slot].panels = panels;
		slots[state_slot].place = training_active ? place_kept(training_now) : NULL;
		slot_describe(state_slot);
		if (named)
		{
			/* (the player's name kept: saved over, it is still theirs) */
			snprintf(slots[state_slot].name, sizeof(slots[state_slot].name), "%s", name);
			slots[state_slot].named = true;
		}
		if (training_active)
			training_retry = state_slot;    /* (a miss goes back here now: F5 in training, as before) */
		snprintf(text, sizeof(text), "STATE SAVED (SLOT %d)", state_slot + 1);
		menu_notice(text);
		return;
	}
	if (!slots[state_slot].state)
	{
		snprintf(text, sizeof(text), "SLOT %d IS EMPTY", state_slot + 1);
		menu_notice(text);
		return;
	}
	slot_load(state_slot);
	snprintf(text, sizeof(text), "STATE LOADED (SLOT %d)", state_slot + 1);
	menu_notice(text);
}

/* The save states' slot, moved by 'step' (0: as it is): the one now (the menu's STATE SLOT, F6 / F7) */
static int state_slot_step(int step)
{
	state_slot = ((state_slot + step) % STATE_SLOTS + STATE_SLOTS) % STATE_SLOTS;
	return state_slot;
}

static bool state_slot_used(int slot)
{
	return slot >= 0 && slot < STATE_SLOTS && slots[slot].state != NULL;
}

static const char *state_slot_name(int slot)
{
	return state_slot_used(slot) ? slots[slot].name : "";
}

static const char *state_slot_detail(int slot, int line)
{
	return state_slot_used(slot) && line >= 0 && line < 2 && slots[slot].detail[line][0] ? slots[slot].detail[line]
		: NULL;
}

static void state_slot_rename(int slot, const char *name)
{
	if (!state_slot_used(slot))
		return;
	if (name[0])
	{
		snprintf(slots[slot].name, sizeof(slots[slot].name), "%s", name);
		slots[slot].named = true;
	}
	else
	{
		/* (no name: the one made from the game again) */
		snprintf(slots[slot].name, sizeof(slots[slot].name), "%s", slots[slot].made);
		slots[slot].named = false;
	}
}

static void state_slot_delete(int slot)
{
	if (slot >= 0 && slot < STATE_SLOTS)
		slot_clear(slot);
}

/* F6 / F7: the slot before or after, told on the screen (its name, or EMPTY) */
static void state_slot_hotkey(int step)
{
	char text[48];

	state_slot_step(step);
	snprintf(text, sizeof(text), "SLOT %d: %s", state_slot + 1, slots[state_slot].state ? slots[state_slot].name
		: "EMPTY");
	menu_notice(text);
}

/* The options' MAIN MENU: the game reset and paused, the main menu up (menu.c), until START GAME */
static void menu_main_menu(void)
{
	menu_reset(false);
	widgets_reset();
	state_loaded = false;
	memset(picture, 0, sizeof(picture));
	if (audio)
		audio_restart();
}

/* ---- training (training.h): the game to a place of the player's choosing, a save state there ---- */

/* A state put back: the game, the side panels' run, the picture and sound (no high score from the game after) */
static void state_put_back(const program_state *state, const void *panels)
{
	program_state_load(state);
	ai_player_reset();
	autobomb_reset();
	replay_taint();    /* (not a replay: the inputs before it are not this game's) */
	crash_log_not_replayable("a save state was put back");
	widgets_state_load(panels);
	free_play_reset();
	hiscore_state_loaded();
	video_latch_sprites();    /* (the sprites the state's picture had) */
	draw_picture();
	if (audio)
		audio_restart();
	state_loaded = true;
}

static bool in_training(void)
{
	return training_active;
}

static bool menu_training(void)
{
	const training_setup setup = { options.training_area, options.training_point, options.training_ship,
		options.training_power, options.training_max_bombs, options.training_difficulty, options.training_percent };
	const char *problem;

	hiscore_reset();
	free_play_reset();
	service_held = 0;
	replay_taint();    /* (training: run to the place by the port, not a replay) */
	crash_log_not_replayable("a training game (the game run to its place unrecorded)");
	if ((problem = training_prepare(&setup)) != NULL)
	{
		fprintf(stderr, "training: %s\n", problem);
		menu_reset(false);    /* (the main menu's START GAME: from the board's reset) */
		return false;
	}
	hiscore_frame(options.save_high_scores, false);    /* (the saved table back, the HUD's HIGH with it) */
	training_hud();
	widgets_reset();
	widgets_begin_game();
	state_loaded = true;    /* (no high score from training) */
	place_let_go(training_now);
	if ((training_now = calloc(1, sizeof(*training_now))) != NULL)
	{
		training_now->state = program_state_save();
		training_now->panels = widgets_state_save();
		training_now->setup = setup;
		training_now->refs = 1;
	}
	training_retry = -1;    /* (a miss goes back to the place, until F5 keeps another) */
	replay_begin_training(&setup);    /* (each attempt from the place recorded, to keep as a replay) */
	training_active = true;
	ship_was_alive = true;
	retry_in = 0;
	training_stage = *(const uint16_t *)cave_work_ram_at(0x101A40u, 2);
	video_latch_sprites();
	draw_picture();
	if (audio)
		audio_restart();
	{
		char text[48];

		snprintf(text, sizeof(text), "TRAINING: %s", training_name(&setup));
		menu_notice(text);
	}
	return true;
}

/* The options' RETRY TRAINING: the training game's place again */
static void menu_retry_training(void)
{
	if (!training_active || !training_now || !training_now->state)
		return;
	state_put_back(training_now->state, training_now->panels);
	replay_training_retry();
	retry_in = 0;
	ship_was_alive = true;
	menu_notice("RETRY");
}

/* The options' SAVE REPLAY in a training game */
static void menu_save_training_replay(void)
{
	menu_notice(replay_save_training() ? "REPLAY SAVED" : "NO REPLAY TO SAVE");
}

/* After each frame of a training game: a miss (the ship down) goes back to the place a moment later; the area
   cleared (its BONUS screen over: the game moves on to the next stage) or the game over, back to the training page */
static bool training_frame(void)
{
	const bool alive = (*(const uint16_t *)cave_work_ram_at(0x102158u, 2) & 0x8000u) != 0;
	const unsigned mode = game_mode_now();    /* (7: a game played, by one player or both) */

	if (!training_active)
		return false;
	if (retry_in == 0 && (*(const uint16_t *)cave_work_ram_at(0x101A40u, 2) != training_stage || mode != 7u))
	{
		/* (the attempt's replay kept or not first, if it is one: then the training page) */
		replay_hold_training();
		if (replay_waiting())
			menu_ask_save_replay(MENU_AFTER_TRAINING_PAGE);
		else
		{
			menu_main_menu();    /* (the game reset: the training page next) */
			menu_open_training();
		}
		return true;
	}
	if (!options.training_retry)
		return false;
	if (retry_in > 0)
	{
		if (--retry_in == 0)
		{
			const int slot = training_retry;

			if (slot >= 0 && slots[slot].state && slots[slot].place == training_now)
				state_put_back(slots[slot].state, slots[slot].panels);    /* (the one F5 or F8 left in it) */
			else if (training_now && training_now->state)
			{
				state_put_back(training_now->state, training_now->panels);
				replay_training_retry();    /* (from the place again: a new attempt) */
			}
			menu_notice("RETRY");
			ship_was_alive = true;
		}
		return false;
	}
	if (ship_was_alive && !alive && mode == 7u)
		retry_in = 45;    /* (the ship's explosion seen first) */
	ship_was_alive = alive;
	return false;
}

/* ---- the game's version (rom_set.h): the US one or the Japanese one, each with its own data, EEPROM and high
   scores (the statistics and achievements: shared) ---- */

static void hiscores_open(void)
{
	char path[1024];
	const char *problem;

	snprintf(path, sizeof(path), "%s%s", paths_folder(), hiscore_files[rom_set.version]);
	if ((problem = hiscore_open(path)) != NULL)
		fprintf(stderr, "%s: %s\n", path, problem);
}

static void window_title(void)
{
	if (window)
		SDL_SetWindowTitle(window, fast_forwarding
			? (rom_set.version == DONPACHI_JAPAN ? "DonPachi (Japan, fast forward)" : "DonPachi (fast forward)")
			: (rom_set.version == DONPACHI_JAPAN ? "DonPachi (Japan)" : "DonPachi"));
}

static int menu_version(void)
{
	return (int)rom_set.version;
}

/* The game to the other version, from its reset: its data (extracted the first time: game_data_open), its
   program, EEPROM and high scores; the save states gone (another program's). False if it could not be (the version
   as it was, told on the screen) */
static bool switch_version(int version)
{
	const int was = (int)rom_set.version;
	const char *problem;

	if (version == was)
		return true;
	if (!program_has_version(version))
	{
		menu_notice("NO JAPANESE PROGRAM IN THIS BUILD");
		return false;
	}
	if (replay_playing())
		replay_stop();    /* (the player's own EEPROM back, to save) */
	replay_keep(false);
	eeprom_keep(false);
	data_extracted = false;
	problem = game_data_open(version, false);
	pads_scan(pads);    /* (a device plugged in while the ROM drop window was up: pads.h) */
	if (problem != NULL || (problem = program_switch()) != NULL)
	{
		if (problem[0])
			fprintf(stderr, "the %s version: %s\n", rom_set_version_name((donpachi_version)version), problem);
		if (rom_set.version != (donpachi_version)was || !rom_set.program)
			game_data_open(was, false);
		program_switch();
		/* (program_switch put the ROM set's EEPROM on the board for the game's reset: the player's own back, and its
		   high scores, as a switch that works has them. Without it the next check saved the ROM set's over the
		   player's file: DonPachi Recomp #9, button C's rapid fire and the test mode's settings gone after choosing a
		   version whose ROM set isn't there) */
		eeprom_open(options.eeprom[0] ? options.eeprom : NULL);
		hiscores_open();
		menu_notice(version == DONPACHI_JAPAN ? "NO JAPANESE ROM SET" : "NO US ROM SET");
		return false;
	}
	eeprom_open(options.eeprom[0] ? options.eeprom : NULL);
	hiscores_open();
	for (int slot = 0; slot < STATE_SLOTS; slot++)
		slot_clear(slot);
	place_let_go(training_now);
	training_now = NULL;
	training_retry = -1;
	menu_main_menu();
	options.version = file_options.version = version;
	settings_save(&file_options, settings_path);
	window_title();
	menu_notice(data_extracted ? "ROM DATA EXTRACTED" : version == DONPACHI_JAPAN ? "JAPANESE VERSION" : "US VERSION");
	return true;
}

/* ---- replays (replay.h) ---- */

static bool replay_paused;         /* playback paused: Space or A; Right or the d-pad's right a frame on */
static bool replay_step;

/* The main menu's REPLAYS: the replay played from its game's start (the frames before it run at once, unseen) */
static bool menu_play_replay(const char *file)
{
	const char *problem;
	const int version = replay_version(file);

	if (version >= 0 && version != (int)rom_set.version && !switch_version(version))
		return false;    /* (the replay's version not there: told on the screen) */
	hiscore_reset();
	if ((problem = replay_play(file)) != NULL)
	{
		fprintf(stderr, "replay %s: %s\n", file, problem);
		menu_main_menu();    /* (the board back to its own start) */
		menu_notice("REPLAY NOT PLAYABLE");
		return false;
	}
	crash_log_reset(program_slowdown(), (int)rom_set.version);
	crash_log_not_replayable("a replay playing (its own file plays it again)");
	free_play_reset();
	widgets_reset();
	if (replay_playing_training())
		widgets_begin_game();    /* (the panels on the game at once, as for training) */
	state_loaded = true;    /* (no scores, achievements or statistics from it) */
	training_active = false;
	big_hit_set = false;
	replay_paused = replay_step = false;
	video_latch_sprites();
	draw_picture();
	if (audio)
		audio_restart();
	menu_notice("REPLAY  (SPACE: PAUSE)");
	return true;
}

static bool in_replay(void)
{
	return replay_playing();
}

/* The menu's answer to "SAVE THE REPLAY?" */
static void menu_keep_replay(bool keep)
{
	if (replay_keep(keep))
		menu_notice("REPLAY SAVED");
}

/* A frame of the replay being played: false at its end (the replays page up again) */
static bool replay_frame(bool fast)
{
	if (!replay_next(NULL))
	{
		menu_main_menu();    /* (the player's EEPROM back, the board reset) */
		menu_open_replays();
		return false;
	}
	program_run_frame();
	if (!replay_after_playback_frame())
		menu_notice("REPLAY OUT OF STEP");
	if (fast)
		audio_unheard();
	else
		audio_queue();
	video_latch_sprites();    /* (VBLANK: the 013 takes the sprites) */
	hitbox_record();
	widgets_frame();
	widgets_take_defeats();
	return true;
}

static void menu_quit(void)
{
	running = 0;
}

/* ---- the update (updater.h) ---- */

/* the releases' repository on GitHub, and the end of the package's name for this system (tools/make_release.ps1) */
#ifndef UPDATE_REPOSITORY
#define UPDATE_REPOSITORY "CapsLock4284/DonPachi-Recomp"
#endif
#ifdef _WIN32
#define UPDATE_PACKAGE "-win64.zip"
#else
#define UPDATE_PACKAGE "-linux-x64.tar.gz"
#endif

static bool update_restart;             /* installed: the new program started as this one closes */

/* the update downloaded: its files put in place and the program closed to start again (or the menu says why not) */
/* SOUND > EXTRACT MUSIC: a disc dropped on the window, its music copied into the music folder as FLAC files (the
   folder hq_music_path names, or music beside the program); when done, HQ MUSIC reads them (music_watch) */
static char extract_problem[256];

static bool menu_extract_music(const char *disc)
{
	char folder[1024], why[256];

	if (options.hq_music_path[0])
		snprintf(folder, sizeof(folder), "%s", options.hq_music_path);
	else
		snprintf(folder, sizeof(folder), "%smusic", paths_folder());
	extract_problem[0] = '\0';
	if (!music_extract_start(disc, folder, why, sizeof(why)))
	{
		snprintf(extract_problem, sizeof(extract_problem), "%s", why);
		fprintf(stderr, "extract music: %s\n", why);
		return false;
	}
	fprintf(stderr, "extract music: %s into %s\n", disc, folder);
	return true;
}

static int menu_extract_music_state(int *track, int *tracks, int *percent)
{
	music_extract_progress(track, tracks, percent);
	return music_extract_state();
}

static const char *menu_extract_music_result(void)
{
	return music_extract_state() == MUSIC_EXTRACT_IDLE ? extract_problem : music_extract_result();
}

static void menu_extract_music_reset(void)
{
	extract_problem[0] = '\0';
	music_extract_reset();
}

/* once a frame: a copy just ended, told; done, HQ MUSIC reads the new files */
static void music_watch(void)
{
	static int was = MUSIC_EXTRACT_IDLE;
	const int now = music_extract_state();

	if (now != was && now == MUSIC_EXTRACT_DONE)
	{
		fprintf(stderr, "extract music: done, %s\n", music_extract_result());
		if (!menu_is_open())
			menu_notice("MUSIC EXTRACTED");
		if (options.hq_music)
			hq_songs_open(options.hq_music_path);
	}
	else if (now != was && now == MUSIC_EXTRACT_FAILED)
	{
		fprintf(stderr, "extract music: %s\n", music_extract_result());
		if (!menu_is_open())
			menu_notice("MUSIC NOT EXTRACTED");
	}
	was = now;
}

/* SOUND > HQ MUSIC: the player's disc looked for (on), or let go (off) */
static void menu_apply_hq_music(void)
{
	if (options.hq_music)
		hq_songs_open(options.hq_music_path);
	else
		hq_songs_close();
}

static void menu_install_update(void)
{
	if (updater_install())
	{
		update_restart = true;
		running = 0;    /* (the files saved as the program closes, then the new one started) */
	}
}

#define CHEATS_MAX 16

/* --playtest: the game played through by itself (playtest.h), shown in the window now and then, as fast as it goes:
   no sound, nothing saved. Its exit code: 0 every run passed */
static int run_playtest(void)
{
	char path[1100], message[1600];
	const Uint64 began = SDL_GetPerformanceCounter(), tick = SDL_GetPerformanceFrequency();
	Uint64 shown = 0;
	bool stopped = false;
	int result = PLAYTEST_GOING;

	snprintf(path, sizeof(path), "%sdonpachi_playtest.txt", paths_folder());
	playtest_begin(path, (int)rom_set.version);
	program_set_slowdown(true);    /* (the arcade's: whatever the settings say) */
	SDL_RenderSetVSync(renderer, 0);
	crash_log_reset(true, (int)rom_set.version);
	crash_log_not_replayable("a playtest (player 1 kept from harm)");
	while (result == PLAYTEST_GOING && !stopped)
	{
		SDL_Event event;

		while (SDL_PollEvent(&event))
			if (event.type == SDL_QUIT || (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE))
				stopped = true;
		for (int count = 0; count < 64 && result == PLAYTEST_GOING; count++)
		{
			cave_board.in0 = (uint16_t)~playtest_inputs();
			cave_board.in1 = 0xFFFFu;
			crash_log_frame(0);
			program_run_frame();
			cave_sound_drop();
			video_latch_sprites();
			result = playtest_frame();
		}
		if (SDL_GetPerformanceCounter() - shown >= tick / 30u)
		{
			char title[192];

			shown = SDL_GetPerformanceCounter();
			draw_picture();
			show_picture(picture);
			present();
			snprintf(title, sizeof(title), "DonPachi PLAYTEST  %s  (Esc: stop)", playtest_status());
			SDL_SetWindowTitle(window, title);
		}
	}
	crash_log_finish();    /* (no crash: the run's inputs not written) */
	fputs(playtest_finish((double)(SDL_GetPerformanceCounter() - began) / (double)tick, stopped), stderr);
	snprintf(message, sizeof(message), "%s\n\nThe report, area by area: %s", playtest_summary(), path);
	SDL_ShowSimpleMessageBox(result == PLAYTEST_PASSED ? SDL_MESSAGEBOX_INFORMATION : SDL_MESSAGEBOX_WARNING,
		"DonPachi playtest", message, window);
	return result == PLAYTEST_PASSED ? 0 : 1;
}

int main(int argc, char **argv)
{
	const char *cheat_names[CHEATS_MAX];
	bool rom_given = false, playtest = false;
	int cheat_count = 0, list_cheats = 0;
	bool settings_written;
	const char *problem;
	Uint64 next, period;

	{
		/* donpachi.log beside the program (Windows: stderr; a crash written there, with the run's inputs) */
		char log_path[1100];

		snprintf(log_path, sizeof(log_path), "%sdonpachi.log", paths_folder());
		crash_log_start(log_path, paths_folder());
	}
	/* the settings file, then the command line over it */
	settings_defaults(&options);
	settings_path[0] = '\0';
	for (int index = 1; index + 1 < argc; index++)
		if (!strcmp(argv[index], "--settings"))
			snprintf(settings_path, sizeof(settings_path), "%s", argv[index + 1]);
	if (!settings_path[0])
		snprintf(settings_path, sizeof(settings_path), "%sdonpachi.ini", paths_folder());
	problem = settings_load(&options, settings_path, &settings_written);
	file_options = options;    /* (before the command line's options) */
	if (problem)
	{
		char message[1400];

		snprintf(message, sizeof(message), "%s: %s.\nThose settings keep their defaults.", settings_path, problem);
		fprintf(stderr, "%s\n", message);
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING, "DonPachi settings", message, NULL);
	}
	for (int index = 1; index < argc; index++)
	{
		const char *const value = index + 1 < argc ? argv[index + 1] : NULL;

		if (!strcmp(argv[index], "--settings") && value)
			index++;
		else if (!strcmp(argv[index], "--rom") && value)
		{
			snprintf(options.rom, sizeof(options.rom), "%s", argv[++index]);
			rom_given = true;    /* (the set read again, and extracted again) */
		}
		else if (!strcmp(argv[index], "--cheat") && value && cheat_count < CHEATS_MAX)
			cheat_names[cheat_count++] = argv[++index];
		else if (!strcmp(argv[index], "--cheats") && value)
			snprintf(options.cheats, sizeof(options.cheats), "%s", argv[++index]);
		else if (!strcmp(argv[index], "--list-cheats"))
			list_cheats = 1;
		else if (!strcmp(argv[index], "--playtest"))
		{
			const char *const which = value && value[0] != '-' ? argv[++index] : "all";

			playtest = true;
			if (!playtest_choose(which))
			{
				fprintf(stderr, "--playtest %s: all, or a ship (A, B or C)\n", which);
				return 1;
			}
		}
		else if (!strcmp(argv[index], "--japan"))
			options.version = DONPACHI_JAPAN;    /* (for this run: the settings' version as it was) */
		else if (!strcmp(argv[index], "--usa"))
			options.version = DONPACHI_US;
		else if (!strcmp(argv[index], "--no-sound"))
			options.sound = false;
		else if (!strcmp(argv[index], "--no-free-play"))
			options.free_play = false;
		else if (!strcmp(argv[index], "--arcade-timing"))
			options.arcade_timing = true;
		else if (!strcmp(argv[index], "--eeprom") && value)
			snprintf(options.eeprom, sizeof(options.eeprom), "%s", argv[++index]);
		else if (!strcmp(argv[index], "--scale") && value)
			options.scale = atoi(argv[++index]);
		else if (!strcmp(argv[index], "--monitor") && value)
			options.monitor = SDL_clamp(atoi(argv[++index]), 0, SETTINGS_MONITORS);
	}
	settings_monitor_use(options.monitor);
	if (options.scale < 1)
		options.scale = 1;
	{
		/* (the ROM set and the cheat file as the settings name them: from the working folder, else beside the
		   program, as a game started from a desktop's file manager or a launcher may not be started in its folder) */
		char found[sizeof(options.rom)];

		paths_find(options.rom, found, sizeof(found));
		snprintf(options.rom, sizeof(options.rom), "%s", found);
		paths_find(options.cheats, found, sizeof(found));
		snprintf(options.cheats, sizeof(options.cheats), "%s", found);
	}
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER) != 0)
	{
		fprintf(stderr, "SDL: %s\n", SDL_GetError());
		return 1;
	}
	pads_load_mappings(paths_folder());    /* (before the devices' events are read: pads.h) */
	{
		/* the renderer asked for (SDL falls back to another if it can't make it; the ROM drop screen's too). auto:
		   on Windows Direct3D 12, which PresentMon showed reaching the screen on its own ("independent flip", 1.4 ms
		   after the present on the owner's PC, in DoDonPachi's port); SDL's own choice there, Direct3D 9, goes
		   through the compositor in a borderless window (27 ms) */
		const char *driver = options.renderer > 0 ? settings_renderer_names[options.renderer] : NULL;
#ifdef _WIN32
		if (!driver)
			driver = "direct3d12";
#endif
		if (driver)
			SDL_SetHint(SDL_HINT_RENDER_DRIVER, driver);
	}
	if (options.version != DONPACHI_US && !program_has_version(options.version))
	{
		fprintf(stderr, "no Japanese program in this build: the US version\n");
		options.version = DONPACHI_US;
	}
	if (options.version != DONPACHI_US && (problem = game_data_open(options.version, rom_given)) != NULL)
	{
		/* (no Japanese set, or its window closed: the US version, told in the menu) */
		fprintf(stderr, "the Japanese version: %s: the US version\n", problem[0] ? problem : "no ROM set");
		options.version = DONPACHI_US;
		version_fell_back = true;
	}
	if ((options.version == DONPACHI_US && (problem = game_data_open(DONPACHI_US, rom_given)) != NULL)
			|| (problem = program_start()) != NULL)
	{
		if (problem[0])
			show_problem(problem);
		SDL_Quit();
		return 1;
	}
	if (list_cheats)
	{
		printf("the cheats of %s:\n", options.cheats);
		cheats_list(options.cheats);
		SDL_Quit();
		return 0;
	}
	if (!playtest)
	{
		/* (a playtest: the ROM set's own EEPROM, the game's own high scores, nothing kept) */
		eeprom_open(options.eeprom[0] ? options.eeprom : NULL);
		hiscores_open();
	}
	{
		/* the files an update left (.old) deleted; the newest release looked up (on its thread: the game goes on) */
		char *const base = playtest ? NULL : SDL_GetBasePath();

		if (base)
		{
			updater_cleanup(base);
#if defined(DONPACHI_VERSION) && !defined(__APPLE__)
			if (options.check_updates)
				updater_check(base, UPDATE_REPOSITORY, UPDATE_PACKAGE, DONPACHI_VERSION);
#endif
			SDL_free(base);
		}
	}
	{
		char path[1024];

		if (!playtest)
		{
			snprintf(path, sizeof(path), "%sdonpachi.achievements", paths_folder());
			achievements_load(path);
			snprintf(path, sizeof(path), "%sdonpachi.stats", paths_folder());
			stats_load(path);
			{
				/* (the areas' best scores: widgets.h) */
				const char *const stages_problem = widgets_open(NULL);

				if (stages_problem)
					fprintf(stderr, "donpachi.stages: %s\n", stages_problem);
			}
		}
		snprintf(path, sizeof(path), "%sreplays/", paths_folder());
		replay_folder(path);
	}
	own_cheats_add();               /* (the port's own: there without the cheat file) */
	cheats_load(options.cheats);    /* (for the menu's cheats page: the own ones, then the file's if it is there) */
	for (int cheat = 0; cheat < (playtest ? 0 : cheat_count); cheat++)
		if ((problem = cheats_enable(options.cheats, cheat_names[cheat])) != NULL)
		{
			show_problem(problem);
			SDL_Quit();
			return 1;
		}
	renderer_guard_start();    /* (before the window: a crash from here on is guarded) */
	window = SDL_CreateWindow("DonPachi", SDL_WINDOWPOS_CENTERED_DISPLAY(settings_monitor_display()),
		SDL_WINDOWPOS_CENTERED_DISPLAY(settings_monitor_display()),
		shown_width_with(WIDGET_W) * options.scale, shown_height() * options.scale,
		SDL_WINDOW_RESIZABLE | (options.fullscreen && !options.exclusive ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0));
	if (window)
	{
		const int display = SDL_GetWindowDisplayIndex(window);
		SDL_Rect bounds = { 0, 0, 0, 0 };
		const char *const name = SDL_GetDisplayName(display);

		window_icon_set(window);
		window_title();
		monitor_shown = options.monitor;
		SDL_GetDisplayBounds(display, &bounds);
		fprintf(stderr, "monitor %d of %d (setting %d): %s, %dx%d\n", display + 1, SDL_GetNumVideoDisplays(),
			options.monitor, name ? name : "?", bounds.w, bounds.h);
	}
	if (window && options.fullscreen && options.exclusive)
	{
		fputs("window: exclusive full screen\n", stderr);    /* (a crash's log then shows how far the start came) */
		fflush(stderr);
		set_fullscreen();    /* (exclusive: at the desktop's mode, not the window's size) */
	}
	if (window)
	{
		const char *const hint = SDL_GetHint(SDL_HINT_RENDER_DRIVER);

		/* (before it is made: a start that crashes making it, on an old card's driver, shows which in the log) */
		fprintf(stderr, "renderer: making %s (setting %s)\n", options.renderer == RENDERERS - 1 ? "software"
			: hint ? hint : "SDL's choice", settings_renderer_names[options.renderer]);
		fflush(stderr);
	}
	renderer = window ? SDL_CreateRenderer(window, -1,
		options.renderer == RENDERERS - 1 ? SDL_RENDERER_SOFTWARE : SDL_RENDERER_ACCELERATED) : NULL;
	if (!renderer)
		renderer = window ? SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE) : NULL;
	{
		SDL_RendererInfo info;

		if (renderer && SDL_GetRendererInfo(renderer, &info) == 0)
			fprintf(stderr, "renderer %s (setting %s)\n", info.name, settings_renderer_names[options.renderer]);
	}
	texture = renderer ? SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
		VIDEO_HEIGHT, VIDEO_WIDTH) : NULL;
	for (int side = 0; side < 2 && texture; side++)
		if (!(panel_textures[side] = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
				WIDGET_MAX_W, WIDGET_H)))
			texture = NULL;
	if (!texture)
	{
		show_problem(SDL_GetError());
		SDL_Quit();
		return 1;
	}
	menu_apply_video();
	if (playtest)
	{
		const int code = run_playtest();

		SDL_Quit();
		return code;
	}
	program_after_vblank = after_vblank;
	{
		menu_host menu = { 0 };

		menu.options = &options;
		menu.file = &file_options;
		menu.path = settings_path;
		menu.pads = pads;
		menu.reset = menu_reset;
		menu.apply_window = menu_apply_window;
		menu.apply_video = menu_apply_video;
		menu.apply_timing = menu_apply_timing;
		menu.set_c_auto = menu_set_c_auto;
		menu.quit = menu_quit;
		menu.state = state_action;
		menu.state_slot = state_slot_step;
		menu.state_used = state_slot_used;
		menu.state_name = state_slot_name;
		menu.state_detail = state_slot_detail;
		menu.state_rename = state_slot_rename;
		menu.state_delete = state_slot_delete;
		menu.main_menu = menu_main_menu;
		menu.training = menu_training;
		menu.in_training = in_training;
		menu.retry_training = menu_retry_training;
		menu.play_replay = menu_play_replay;
		menu.in_replay = in_replay;
		menu.keep_replay = menu_keep_replay;
		menu.replay_in_game = replay_in_game;
		menu.hold_replay = replay_hold_unfinished;
		menu.save_training_replay = menu_save_training_replay;
		menu.version = menu_version;
		menu.set_version = switch_version;
		menu.install_update = menu_install_update;
		menu.apply_hq_music = menu_apply_hq_music;
		menu.hq_music_status = hq_songs_status;
		menu.extract_music = menu_extract_music;
		menu.extract_music_state = menu_extract_music_state;
		menu.extract_music_result = menu_extract_music_result;
		menu.extract_music_reset = menu_extract_music_reset;
		menu_init(&menu);
		if (options.main_menu)
			menu_open_front();
		if (renderer_fell_back)
			menu_notice_for("RENDERER: SOFTWARE", 360);    /* (6 seconds; the others' notices go over it) */
		if (data_extracted)
			menu_notice("ROM DATA EXTRACTED");
		else if (version_fell_back)
			menu_notice("NO JAPANESE ROM SET: THE US VERSION");    /* (the .zip not needed from now on) */
	}
	if (options.sound)
		audio_open();
	if (audio)
		audio_restart();
	if (options.hq_music)
		hq_songs_open(options.hq_music_path);    /* (the player's disc: its tracks read as their songs come) */
	SDL_SetHint(SDL_HINT_TIMER_RESOLUTION, "1");
	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");

	program_set_slowdown(options.slowdown);    /* (the arcade's slowdown, as the settings have it) */
	replay_reset();    /* (the board as it starts: recorded from here) */
	crash_log_reset(program_slowdown(), (int)rom_set.version);    /* (the run's inputs kept from its first frame) */
	period = SDL_GetPerformanceFrequency() * CAVE_FRAME_USEC / 1000000u;
	next = SDL_GetPerformanceCounter() + period;
	pads_scan(pads);    /* (the gamepads plugged in already: the ROM drop window may have taken their events) */
	while (running)
	{
		music_watch();    /* (a copy of the disc's music ended: HQ MUSIC reads it) */
		SDL_Event event;
		const Uint64 frame_began = SDL_GetPerformanceCounter();    /* (the FPS meter: this frame's work from here) */

		if (program_frames() % EEPROM_CHECK_FRAMES == 0 && !replay_playing())
			eeprom_keep(false);    /* (a replay's EEPROM is its own: not saved) */

		while (SDL_PollEvent(&event))
		{
			if (event.type == SDL_RENDER_TARGETS_RESET || event.type == SDL_RENDER_DEVICE_RESET)
			{
				crt_reset();    /* (its textures lost: made again) */
				gadgets_invalidate();    /* (the gadget panels' pictures lost: given whole again) */
			}
			if (event.type == SDL_QUIT)
				running = 0;
			else if (event.type == SDL_JOYDEVICEADDED)
				pads_added(pads, event.jdevice.which);    /* (every device: a game controller's comes too) */
			else if (event.type == SDL_JOYDEVICEREMOVED)
				pads_removed(pads, event.jdevice.which);
			else if (event.type == SDL_KEYDOWN && !event.key.repeat
					&& event.key.keysym.sym == SDLK_F9)
				options.show_fps = !options.show_fps;    /* (the FPS meter: for this run; the menu's is kept) */
			else if (event.type == SDL_KEYDOWN && !event.key.repeat
					&& (event.key.keysym.sym == SDLK_F11
						|| (event.key.keysym.sym == SDLK_RETURN && (event.key.keysym.mod & KMOD_ALT))))
			{
				options.fullscreen = !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN_DESKTOP);
				if (options.fullscreen)
					set_fullscreen();
				else
					SDL_SetWindowFullscreen(window, 0);
			}
			else if (menu_is_open())
				menu_event(&event);
			else if (replay_playing() && ((event.type == SDL_KEYDOWN && !event.key.repeat
					&& event.key.keysym.sym == SDLK_SPACE)
					|| (event.type == SDL_CONTROLLERBUTTONDOWN && event.cbutton.button == SDL_CONTROLLER_BUTTON_A)))
			{
				replay_paused = !replay_paused;    /* (a replay: pause, or on again) */
				menu_notice(replay_paused ? "PAUSED  (RIGHT: A FRAME)" : "PLAYING");
				if (!replay_paused && audio)
					audio_restart();
			}
			else if (replay_playing() && ((event.type == SDL_KEYDOWN && (event.key.keysym.sym == SDLK_RIGHT
					|| event.key.keysym.sym == SDLK_PERIOD))
					|| (event.type == SDL_CONTROLLERBUTTONDOWN
						&& event.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_RIGHT)))
			{
				if (!replay_paused)
					menu_notice("PAUSED  (RIGHT: A FRAME)");
				replay_paused = true;    /* (a frame on, paused: key repeat steps on while it is held) */
				replay_step = true;
			}
			else if (event.type == SDL_CONTROLLERBUTTONDOWN && event.cbutton.button == SDL_CONTROLLER_BUTTON_BACK)
				menu_open();
			else if (event.type == SDL_KEYDOWN && !event.key.repeat)
			{
				const SDL_Keycode key = event.key.keysym.sym;

				if (key == SDLK_ESCAPE)
					menu_open();
			}
		}
		if (menu_just_closed())
		{
			ignore_held_inputs();
			if (audio)
				audio_restart();
		}
		if (!running)
			break;
		if (menu_is_open())
		{
			/* (the game paused: the menu over its last picture, at the board's pace) */
			static uint32_t menu_picture[VIDEO_WIDTH * VIDEO_HEIGHT];

			menu_tick();
			audio_menu_frame();
			menu_draw(picture, menu_picture);
			show_picture(menu_picture);
			goto pace;
		}
		if (!replay_playing())
			hotkeys();    /* (a replay: no reset or save states) */
		if (!replay_playing() && program_slowdown() != options.slowdown)
		{
			/* the slowdown changed in the menu: the frames fall another way from here, so no replay of this run */
			program_set_slowdown(options.slowdown);
			replay_taint();
			crash_log_slowdown(options.slowdown);
		}
		{
			/* fast forward, while its key or button is held: fast_forward_speed of the game's frames in this one,
			   the last one shown, no sound */
			const bool fast = hotkey_down(HOTKEY_FAST_FORWARD), boot = booting();
			const int frames = boot ? BOOT_FRAMES_MOST : fast ? options.fast_forward_speed : 1;

			if (fast != fast_forwarding)
			{
				fast_forwarding = fast;
				window_title();
				if (!fast && audio)
					audio_restart();
			}
			{
				const widgets_status status = { options.arcade_timing, options.free_play, cheats_any_on(),
					fast ? options.fast_forward_speed : 0, program_slowdown(), options.autobomb };

				widgets_set_status(&status);
			}
			for (int frame = 0; frame < frames; frame++)
			{
				if (boot && !booting())
					break;    /* (the self-test over: the game's first picture from the next frame on) */
				if (replay_playing())
				{
					if (replay_paused && !replay_step)
					{
						audio_menu_frame();    /* (silence meanwhile) */
						break;
					}
					replay_step = false;
					{
						const Uint64 run_began = SDL_GetPerformanceCounter();

						if (!replay_frame(fast || replay_paused))
							break;    /* (its end: the replays page is up) */
						meter_board_frame();
						spend(SPENT_RUN, run_began);
					}
					if (replay_paused)
						break;    /* (one frame: stepped) */
					continue;
				}
				read_keys();
				if (quick_start_wanted >= 0)
				{
					/* (a Start outside a game: the new game from a reset of its own, at its ship select) */
					quick_start(quick_start_wanted);
					quick_start_wanted = -1;
					break;
				}
				if (own_cheats_ai_on())
					cave_board.in1 = (uint16_t)~ai_player_inputs();    /* (player 2: the computer) */
				if (options.free_play)
					free_play_inputs();
				if (options.autobomb)
				{
					const Uint64 look_began = SDL_GetPerformanceCounter();

					autobomb_frame(!own_cheats_ai_on());    /* (the AI player bombs for itself) */
					spend(SPENT_LOOK_AHEAD, look_began);
				}
				const Uint64 run_began = SDL_GetPerformanceCounter();

				replay_input(cave_board.in0, cave_board.in1, options.big_hit ? REPLAY_BIG_HIT : 0u);
				crash_log_frame(options.big_hit ? CRASH_LOG_BIG_HIT : 0u);
				program_run_frame();
				meter_board_frame();
				big_hit_frame();
				cheats_apply();
				if (cheats_any_on())
				{
					replay_taint();
					crash_log_not_replayable("a cheat was on");
				}
				if (fast || boot)
					audio_unheard();
				else
					audio_queue();
				video_latch_sprites();    /* (VBLANK: the 013 takes the sprites) */
				hitbox_record();
				/* (the areas' best scores: from clean games only) */
				widgets_set_clean(!state_loaded && !training_active && !cheats_any_on() && !options.autobomb
					&& program_slowdown() && !replay_playing());
				widgets_frame();
				if (cheats_any_on() || options.autobomb)
					state_loaded = true;    /* (an assist: the game doesn't count) */
				hiscore_frame(options.save_high_scores, !state_loaded && !training_active);
				if (hiscore_take_put_back())
				{
					replay_patch(0x101846u, 0x5Au);    /* (the table) */
					replay_patch(0x101782u, 4u);       /* (the HUD's HIGH) */
					crash_log_table(hiscore_put_back_table());
				}
				if (training_frame())
					break;    /* (the training page is up: the game paused) */
				/* (a new game: its scores are kept again) */
				if (state_loaded && !cheats_any_on() && !options.autobomb
						&& *(const uint16_t *)cave_work_ram_at(0x1018ECu, 2) == 0xBu)
				{
					state_loaded = false;
					hiscore_state_loaded();    /* (the table as the file has it: none of that game's scores) */
				}
				/* achievements: the arcade game only (not training, cheats or save states) */
				achievements_frame(!state_loaded && !training_active && !cheats_any_on());
				stats_frame(!state_loaded && !training_active && !cheats_any_on(), widgets_take_defeats());
				spend(SPENT_RUN, run_began);
				/* (shown on the side panel, never over the game: without the panels, only on the achievements page) */
				if (!widgets_toast_busy())
				{
					const char *const earned = achievements_next_shown();

					if (earned && options.panels != PANELS_OFF)
					{
						widgets_toast(earned, achievements_waiting());
						ui_sound_play(UI_SOUND_ACHIEVEMENT);
					}
				}
				/* a game over: its replay kept or not, as the player says (the game paused meanwhile) */
				if (replay_after_frame())
				{
					menu_ask_save_replay(MENU_AFTER_RESUME);
					break;
				}
			}
		}
		if (!options.arcade_timing)
		{
			/* (--arcade-timing drew it as the vblank interrupt returned: program_after_vblank. Here the scroll and
			   the palette as the coming interrupt sets them: fast_timing.h) */
			fast_timing_begin();
			draw_picture();
			fast_timing_end();
		}
		{
			const Uint64 show_began = SDL_GetPerformanceCounter();

			show_picture(with_meter(menu_with_notice(with_hitboxes(picture))));
			spend(SPENT_SHOW, show_began);
		}

	pace:
		meter_frame_end(frame_began, next);
		/* (the board's 57.55 frames a second: SDL_Delay may sleep a whole tick of the system's timer longer than
		   asked, up to 15 ms on Windows, so it sleeps only to 2 ms before the frame's time, and the rest is waited
		   out on the counter) */
		{
			const Uint64 frequency = SDL_GetPerformanceFrequency(), margin = frequency * 2u / 1000u;
			Uint64 now = SDL_GetPerformanceCounter();

			if (now + margin < next)
				SDL_Delay((Uint32)((next - now - margin) * 1000u / frequency));
			while ((now = SDL_GetPerformanceCounter()) < next)
				;
			next = pace_next(now, next, period);
		}
	}
	if (replay_playing())
		replay_stop();
	eeprom_keep(true);
	stats_save();
	hq_songs_close();
	file_save_flush();    /* (the files still waiting for file_save's helper written before the program ends) */
	crash_log_finish();
	if (audio)
		SDL_CloseAudioDevice(audio);
	scaler_quit();
	layer_filter_quit();
	SDL_Quit();
	if (update_restart && !updater_restart(argv))
		fprintf(stderr, "updated: the new program could not be started, start it again\n");
	return 0;
}
