/**
 *    Name:        settings.h
 *    Description: the window port's settings: donpachi.ini beside the program (the options, the keys and the gamepad
 *                 buttons of each player), read at the start; the command line's options go over it
 *    Version:     0.1.0 (draft)
 *    Created:     09-11-2026
 *
 *    license:BSD-3-Clause
 *    The file is text, "name = value" lines under [sections], with ; or # comments: settings_save writes it with
 *    every setting and what it does, and a missing file is written so. The keys are SDL's names ("Z", "Left",
 *    "Left Shift", "Keypad 8"), the gamepad's are SDL's game controller names, the Xbox layout's ("a", "b", "x",
 *    "y", "back", "start", "leftshoulder", "rightshoulder", "dpup", "dpdown", "dpleft", "dpright", "leftstick",
 *    "rightstick", "guide") and the triggers ("lefttrigger", "righttrigger"); a device SDL has no layout for, its
 *    own: "joy_button_3", "joy_axis_2+", "joy_hat_1_up" (pads.h); several are put with commas.
 */
#ifndef DONPACHI_SETTINGS_H
#define DONPACHI_SETTINGS_H

#include <SDL.h>

#include <stdbool.h>
#include <stdint.h>

/* What a player's key or button does: the board's inputs (cave/machine.h's CAVE_UP ...) */
enum
{
	ACTION_UP, ACTION_DOWN, ACTION_LEFT, ACTION_RIGHT,
	ACTION_SHOT, ACTION_BOMB, ACTION_BUTTON3, ACTION_START, ACTION_COIN, ACTION_SERVICE,
	ACTIONS
};

/* What the port does itself, from either player's keyboard or gamepad: [hotkeys] */
enum
{
	HOTKEY_RESET,               /* the board's reset */
	HOTKEY_SERVICE_MENU,        /* the reset, with the service switch held for the player: the test mode */
	HOTKEY_FAST_FORWARD,        /* held: the game runs fast_forward_speed frames a frame */
	HOTKEY_SAVE_STATE,          /* the game as it is now, kept in memory in the chosen slot (until the program closes) */
	HOTKEY_LOAD_STATE,          /* back to the chosen slot's */
	HOTKEY_SLOT_PREVIOUS,       /* the save states' slot: the one before (STATE_SLOTS of them) */
	HOTKEY_SLOT_NEXT,           /* the one after */
	HOTKEYS
};

#define BINDINGS_MAX 4          /* keys or buttons an action may have */
#define STATE_SLOTS 100         /* the save states kept at once (in memory) */
#define STATE_NAME_MAX 20       /* a save state's name, at most (as the menu's list shows it) */

enum { PAD_NONE, PAD_BUTTON, PAD_TRIGGER, PAD_JOY_BUTTON, PAD_JOY_AXIS, PAD_JOY_HAT };
enum { VIDEO_FIT, VIDEO_INTEGER, VIDEO_STRETCH, VIDEO_SCALINGS };
enum { ROTATE_NONE, ROTATE_RIGHT, ROTATE_LEFT, ROTATIONS };

/* the names of the [video] values, as the file and the menu have them (lower case in the file) */
extern const char *const settings_scaling_names[VIDEO_SCALINGS];
extern const char *const settings_scanline_names[4];

extern const char *const settings_rotate_names[ROTATIONS];
/* the renderers SDL can be asked for (settings_renderer_names[0], "auto": Direct3D 12 on Windows, main.c) */
#define RENDERERS 6
extern const char *const settings_renderer_names[RENDERERS];
/* the side panels' looks: none, the classic ones (widgets.h), the gadgets (gadgets.h) */
enum { PANELS_OFF, PANELS_CLASSIC, PANELS_GADGETS, PANEL_STYLES };
extern const char *const settings_panel_names[PANEL_STYLES];

typedef struct
{
	int kind;                   /* PAD_BUTTON: an SDL_GameControllerButton; PAD_TRIGGER: an SDL_GameControllerAxis;
	                               PAD_JOY_...: a plain joystick's button, axis or hat by its number (pads.h) */
	int index;
	int dir;                    /* PAD_JOY_AXIS: +1 or -1; PAD_JOY_HAT: SDL_HAT_UP, _DOWN, _LEFT or _RIGHT */
} pad_input;

typedef struct
{
	/* [game] */
	bool free_play;
	int version;                /* the game's version: 0 the US one, 1 the Japanese (cave/rom_set.h's donpachi_version) */
	bool arcade_timing;
	int fast_forward_speed;     /* 2-16 */
	bool hitbox;                /* the ships' hitboxes shown */
	bool bullets;               /* the enemies' bullets' points shown: what the game tests against the ships (hitbox.h) */
	bool save_high_scores;      /* the high score table kept in donpachi.hiscore (hiscore.h) */
	bool big_hit;               /* the GP window's large HIT count always on, the best chain shown between chains */
	bool check_updates;         /* the newest release looked up as the program starts (updater.h); true by default */
	bool slowdown;              /* the arcade's slowdown: a busy frame takes two (cave/program.h) */
	bool autobomb;              /* a bomb set off for a ship about to be shot down (autobomb.h): an assist */
	bool main_menu;             /* the main menu (START GAME, TRAINING, SETTINGS) as the program starts */
	/* [training] (training.h) */
	int training_area;          /* 0-9 */
	int training_point;         /* TRAINING_START, TRAINING_MIDBOSS, TRAINING_BOSS, TRAINING_TRUE_BOSS,
	                               TRAINING_PART_WAY */
	int training_percent;       /* TRAINING_PART_WAY's: 5-95, in steps of 5 */
	int training_ship;          /* 0-2: types A, B, C */
	int training_power;         /* 0-3 (levels 1-4), TRAINING_POWER_ON_PACE, TRAINING_POWER_MAX */
	bool training_max_bombs;
	bool training_retry;        /* a miss goes back to the place at once */
	bool training_hitbox;       /* the hitbox shown in a training game (whatever [game] hitbox is) */
	int training_difficulty;    /* the training game's: 0 normal, 1 easy, 2 hard, 3 very hard (the game options' is
	                               put back after) */
	/* [window] */
	int scale;
	bool fullscreen;
	bool exclusive;             /* full screen as exclusive (the display the game's alone); false: borderless */
	int monitor;                /* the monitor the game opens on: 0 the main one (Windows' primary display), 1 to
	                               SETTINGS_MONITORS the displays in SDL's order (one not connected: the main one) */
	/* [video] */
	int scaling;                /* VIDEO_FIT, VIDEO_INTEGER, VIDEO_STRETCH */
	bool smooth;                /* a soft filter instead of sharp pixels */
	int scanlines;              /* 0 off, 1 light, 2 medium, 3 heavy */
	int crt;                    /* the arcade monitor's look (crt.h), 0-100 (%): 0 off; its own lines when on */
	int background_dim;         /* the background layers dimmed, 0-70 (%): video_set_dim (issue #4) */
	int crt_curve;              /* its tube's curve apart (crt_set_curve): -1 as the look's, 0 flat, 1-100 (%) */
	int filter;                 /* the pixel-art scaler over the picture (scaler.h's SCALER_...): not with the CRT look */
	bool filter_layers;         /* the scaler on each layer and the sprites apart (layer_filter.h; not xBR's) */
	bool show_fps;              /* the FPS meter: on the right side panel, or over the picture's corner (main.c; F9) */
	bool vsync;
	int renderer;               /* settings_renderer_names: 0 auto (Direct3D 12 on Windows), or the one asked for
	                               (main.c; used from the next start) */
	int rotate;                 /* ROTATE_NONE, ROTATE_RIGHT (90 degrees clockwise), ROTATE_LEFT */
	int panels;                 /* the side panels beside the picture: PANELS_OFF, PANELS_CLASSIC (widgets.h) or
	                               PANELS_GADGETS (gadgets.h) */
	/* [sound] */
	bool sound;
	int volume;                 /* 0-100: all of the sound */
	int music_volume;           /* 0-100 each: the music, the sound effects and the voices on their own (the board's */
	int effects_volume;         /* description says which sound is which: cave/board.h), under 'volume' */
	int voices_volume;
	bool hq_music;              /* the home versions' music in place of the arcade's (hq_songs.h; GitHub issue #8) */
	char hq_music_path[512];    /* where the player's disc is (empty: the music folder beside the program) */
	/* [files] */
	char rom[512];
	char eeprom[512];           /* empty: donpachi.eeprom beside the program */
	char cheats[512];
	/* [player1.keyboard] ... [player2.gamepad] */
	SDL_Scancode keys[2][ACTIONS][BINDINGS_MAX];
	pad_input buttons[2][ACTIONS][BINDINGS_MAX];
	/* [hotkeys] */
	SDL_Scancode hot_keys[HOTKEYS][BINDINGS_MAX];
	pad_input hot_buttons[HOTKEYS][BINDINGS_MAX];
	bool left_stick[2];         /* the left stick moves too */
	int stick_dead[2];          /* how far it goes before it counts, in % */
	bool last_direction_wins;   /* left and right (or up and down) held together: the one pressed last counts (the
	                               board's own way, false: both, which the game takes as neither) */
} settings;

extern const uint16_t settings_action_bits[ACTIONS];

/* The defaults: the keys and buttons the port had before the file (the Xbox layout: X shot, A bomb, B button C) */
void settings_defaults(settings *s);

#define SETTINGS_MONITORS 8

/* The monitor the windows open on (settings.monitor), and its display's SDL index: the main one's (0) when the
   setting is 0 or that display isn't connected */
void settings_monitor_use(int monitor);
int settings_monitor_display(void);

/* The file over 's' (which holds the defaults): NULL, or what was wrong with it (the lines it could not take, which
   keep their defaults). A file that is not there is written with the defaults: *written is then true */
const char *settings_load(settings *s, const char *path, bool *written);

/* All the settings into the file, with what each does: NULL, or what went wrong */
const char *settings_save(const settings *s, const char *path);

#endif
