/* menu_check [ROM]: the options menu's entries, each pressed left and right as a player would (from the settings'
   defaults each time), the settings in use and the file's compared before and after: two entries that change the
   same setting fail (as MUSIC and EFFECTS did, changing HQ MUSIC: 02-12-2026), as does an entry that changes the
   setting in use and not the file's (not saved) or the other way. Every page drawn after each key (tests/soak.sh
   builds it with AddressSanitizer: a bad read or write in the menu stops it there). The pages: the options in a game
   and its SOUND, GAME OPTIONS, GRAPHICS and CONTROLS (its STICK DEADZONE and OPPOSITE DIRS; left and right choose
   the player there), the main menu's SETTINGS and TRAINING. New entries are checked by themselves: nothing here
   names them. Its exit code: 0 passed. The ROM set as the other tools (common.h): run from the project's folder */
#include "common.h"

#include "menu.h"
#include "settings.h"

#include <SDL.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ENTRIES_MOST 400
#define SIZE sizeof(settings)

static settings options, file, options_base, file_base;
static uint32_t game[240 * 320], out[240 * 320];

typedef struct
{
	char title[48];
	unsigned char used[SIZE];   /* the bytes of the settings in use it changed */
	unsigned char saved[SIZE];  /* the file's */
	bool changed;
} entry;

static entry entries[ENTRIES_MOST];
static int entry_count, failures;

/* ---- the host: nothing done, the settings only ---- */

static void nothing(void) {}
static void nothing_bool(bool flag) { (void)flag; }
static bool no(void) { return false; }
static int no_version(void) { return 0; }
static bool no_set_version(int version) { (void)version; return false; }
static int slot_step(int step) { (void)step; return 0; }
static bool slot_used(int slot) { (void)slot; return false; }
static const char *slot_name(int slot) { (void)slot; return ""; }
static const char *slot_detail(int slot, int line) { (void)slot; (void)line; return NULL; }
static void slot_rename(int slot, const char *name) { (void)slot; (void)name; }
static void slot_delete(int slot) { (void)slot; }
static const char *hq_status(void) { return "NO DISC FOUND"; }
static bool extract(const char *disc) { (void)disc; return false; }
static int extract_state(int *track, int *tracks, int *percent) { *track = *tracks = *percent = 0; return 0; }
static const char *extract_result(void) { return ""; }
static bool play_replay(const char *path) { (void)path; return false; }

/* ---- the keys ---- */

static void key(SDL_Scancode code)
{
	SDL_Event event;

	memset(&event, 0, sizeof(event));
	event.type = SDL_KEYDOWN;
	event.key.keysym.scancode = code;
	menu_event(&event);
	menu_tick();
	menu_draw(game, out);    /* (each picture drawn: the sanitizers watch it) */
}

static const char *title_now(void)
{
	const char *title, *text;

	return menu_help(&title, &text) ? title : "?";
}

/* the page's entries' titles, in order (down from the one chosen, round to it again): how many */
static int page_titles(char titles[][48], int most)
{
	char seen[160][48];
	int count = 0, length = 0;

	for (int step = 0; step < 160; step++)
	{
		snprintf(seen[step], sizeof(seen[step]), "%.47s", title_now());
		key(SDL_SCANCODE_DOWN);
	}
	/* (its length: the shortest that repeats all through what was seen) */
	for (length = 1; length < 80; length++)
	{
		bool repeats = true;

		for (int at = 0; at + length < 160 && repeats; at++)
			repeats = !strcmp(seen[at], seen[at + length]);
		if (repeats)
			break;
	}
	for (int at = 0; at < length && count < most; at++)
		snprintf(titles[count++], sizeof(titles[0]), "%.47s", seen[at]);
	for (int step = 160 % length; step % length != 0; step++)
		key(SDL_SCANCODE_DOWN);    /* (on the first again) */
	return count;
}

static entry *entry_named(const char *title)
{
	for (int index = 0; index < entry_count; index++)
		if (!strcmp(entries[index].title, title))
			return &entries[index];
	if (entry_count == ENTRIES_MOST)
		return NULL;
	snprintf(entries[entry_count].title, sizeof(entries[0].title), "%.47s", title);
	return &entries[entry_count++];
}

/* the settings back as they began, and what a key changed recorded for the entry */
static void press(entry *e, SDL_Scancode code)
{
	memcpy(&options, &options_base, SIZE);
	memcpy(&file, &file_base, SIZE);
	key(code);
	for (size_t at = 0; at < SIZE; at++)
	{
		if (((const unsigned char *)&options)[at] != ((const unsigned char *)&options_base)[at])
			e->used[at] = 1, e->changed = true;
		if (((const unsigned char *)&file)[at] != ((const unsigned char *)&file_base)[at])
			e->saved[at] = 1, e->changed = true;
	}
	memcpy(&options, &options_base, SIZE);
	memcpy(&file, &file_base, SIZE);
}

/* each entry of the page up: left and right ('choose': A too, for those named in it) */
static void check_page(const char *page, const char *const *only, const char *const *choose)
{
	char titles[80][48];
	const int count = page_titles(titles, 80);
	int at = 0;

	printf("%-14s %d entries\n", page, count);
	for (int index = 0; index < count; index++)
	{
		bool wanted = !only;

		for (int name = 0; only && only[name]; name++)
			wanted |= !strcmp(only[name], titles[index]);
		while (at != index)
		{
			key(SDL_SCANCODE_DOWN);
			at = (at + 1) % count;
		}
		if (!wanted || strcmp(title_now(), titles[index]))
			continue;
		{
			entry *const e = entry_named(titles[index]);

			if (!e)
				continue;
			press(e, SDL_SCANCODE_LEFT);
			press(e, SDL_SCANCODE_RIGHT);
			for (int name = 0; choose && choose[name]; name++)
				if (!strcmp(choose[name], titles[index]))
					press(e, SDL_SCANCODE_RETURN);
		}
	}
	while (at != 0)
	{
		key(SDL_SCANCODE_DOWN);
		at = (at + 1) % count;
	}
}

/* from the page up, the page its entry 'title' opens */
static bool open_entry(const char *title)
{
	for (int step = 0; step < 80; step++)
	{
		if (!strcmp(title_now(), title))
		{
			key(SDL_SCANCODE_RETURN);
			return true;
		}
		key(SDL_SCANCODE_DOWN);
	}
	printf("FAIL: no %s entry to open\n", title);
	failures++;
	return false;
}

int main(void)
{
	static pad_device pads[2];
	static const char *const controls_only[] = { "STICK DEADZONE", "OPPOSITE DIRS", NULL };
	static const char *const controls_choose[] = { "OPPOSITE DIRS", NULL };
	static const char *const sub_pages[] = { "SOUND", "GAME OPTIONS", "GRAPHICS", NULL };
	menu_host host;
	int changing = 0;

	start_game();
	settings_defaults(&options);
	settings_defaults(&file);
	memcpy(&options_base, &options, SIZE);
	memcpy(&file_base, &file, SIZE);
	memset(&host, 0, sizeof(host));
	host.options = &options;
	host.file = &file;
	host.path = getenv("MENU_CHECK_INI") ? getenv("MENU_CHECK_INI") : "menu_check.ini";
	host.pads = pads;
	host.reset = nothing_bool;
	host.apply_window = host.apply_video = host.apply_timing = host.quit = nothing;
	host.set_c_auto = nothing_bool;
	host.state = nothing_bool;
	host.state_slot = slot_step;
	host.state_used = slot_used;
	host.state_name = slot_name;
	host.state_detail = slot_detail;
	host.state_rename = slot_rename;
	host.state_delete = slot_delete;
	host.apply_hq_music = nothing;
	host.hq_music_status = hq_status;
	host.extract_music = extract;
	host.extract_music_state = extract_state;
	host.extract_music_result = extract_result;
	host.extract_music_reset = nothing;
	host.main_menu = nothing;
	host.training = no;
	host.in_training = no;
	host.retry_training = nothing;
	host.keep_replay = nothing_bool;
	host.play_replay = play_replay;
	host.in_replay = no;
	host.replay_in_game = no;
	host.hold_replay = nothing;
	host.save_training_replay = nothing;
	host.install_update = nothing;
	host.version = no_version;
	host.set_version = no_set_version;
	menu_init(&host);

	/* the options in a game, and their pages */
	menu_open();
	check_page("OPTIONS", NULL, NULL);
	for (int page = 0; sub_pages[page]; page++)
		if (open_entry(sub_pages[page]))
		{
			check_page(sub_pages[page], NULL, NULL);
			key(SDL_SCANCODE_BACKSPACE);
		}
	if (open_entry("CONTROLS"))
	{
		check_page("CONTROLS", controls_only, controls_choose);
		key(SDL_SCANCODE_BACKSPACE);
	}
	/* the main menu's SETTINGS (the same settings, before a game) and TRAINING */
	menu_open_front();
	if (open_entry("SETTINGS"))
		check_page("SETTINGS", NULL, NULL);
	menu_open_training();
	check_page("TRAINING", NULL, NULL);

	/* what they changed */
	for (int one = 0; one < entry_count; one++)
	{
		const entry *const a = &entries[one];

		changing += a->changed;
		if (memcmp(a->used, a->saved, SIZE))
		{
			printf("FAIL: %s changes the settings in use and the file's differently (one not saved, or saved "
				"and not used)\n", a->title);
			failures++;
		}
		for (int other = one + 1; other < entry_count; other++)
		{
			const entry *const b = &entries[other];

			for (size_t at = 0; at < SIZE; at++)
				if ((a->used[at] && b->used[at]) || (a->saved[at] && b->saved[at]))
				{
					printf("FAIL: %s and %s change the same setting (byte %zu of the settings)\n", a->title,
						b->title, at);
					failures++;
					break;
				}
		}
	}
	printf("%d entries, %d of them changing a setting: %s\n", entry_count, changing, failures ? "FAILED" : "passed");
	return failures ? 1 : 0;
}
