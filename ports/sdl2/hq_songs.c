/**
 *    Name:        hq_songs.c
 *    Description: DonPachi's songs and the home versions' tracks they are (hq_songs.h)
 *    Version:     0.1.2
 *    Created:     02-12-2026
 *    Modified:    10-12-2026
 *
 *    license:BSD-3-Clause
 *    The song likely to come next is read before it is wanted (hq_music_prefetch: the ship select's stage 1, a
 *    stage's boss, the boss's next stage), so a song starts at once rather than after its track is read (issue #8:
 *    several seconds from a .zip on a slow computer). Four songs begin with a short piece music_log left out (it logged
 *    those over 2 seconds; tests/harness/music_all logs them all): the ship select's 2F1B2 (1.2 s), the bosses' 3E82E
 *    (1.4 s, after each stage's song), stage 2's 20000 bank 06 (its first half minute) and stage 4's 3DFC4 (1.4 s).
 *    Unknown, the arcade's song was heard until its next piece (issue #8, still in v0.19.1: the ship select's half
 *    second first, and the bosses', stage 2's and 4's). They are their songs' too now, each song started where its
 *    track has that first piece (found by matching the onsets of the arcade's output with the Saturn's tracks: the
 *    bosses' 0.46 s, stage 2's 0.49, stage 4's 0.55; the PlayStation's the same, as much earlier as its tracks are).
 *    And with HQ MUSIC on and a disc, the music chip is never heard (hq_songs_mute_arcade): a piece still unknown is
 *    quiet rather than the arcade's song, unless its song's track couldn't be read
 */
#include "hq_songs.h"

#include "hq_music.h"
#include "paths.h"

#include "cave/machine.h"

#include <stdint.h>
#include <stdio.h>

#define SILENT_FRAMES 20        /* the music chip's voice 0 quiet this long: the song has ended (between two of its
                                   pieces it is quiet one frame) */
#define GAME_MODE     0x1018ECu /* the game's mode: 0xB the ship select */

enum
{
	SONG_STAGE_1, SONG_STAGE_2, SONG_STAGE_3, SONG_STAGE_4, SONG_STAGE_5, SONG_BOSS, SONG_STAGE_CLEAR,
	SONG_BETWEEN_LOOPS, SONG_LAST_BOSS_LEAD, SONG_LAST_BOSS, SONG_ENDING, SONG_NAME_ENTRY, SONG_SHIP_SELECT, SONGS
};

/* the pieces: their sample's start in the chip's 256 KB, the NMK112's bank it was in, and their song */
static const struct
{
	uint32_t base;
	uint8_t bank;
	uint8_t song;
} pieces[] = {
	{ 0x2F1B2, 0x12, SONG_SHIP_SELECT }, { 0x3E82E, 0x05, SONG_BOSS }, { 0x20000, 0x06, SONG_STAGE_2 },
	{ 0x3DFC4, 0x09, SONG_STAGE_4 },    /* (the songs' short first pieces) */
	{ 0x00400, 0x00, SONG_STAGE_1 }, { 0x20000, 0x02, SONG_STAGE_1 }, { 0x20000, 0x04, SONG_STAGE_1 },
	{ 0x2F6B2, 0x04, SONG_STAGE_1 }, { 0x2ED2D, 0x02, SONG_STAGE_1 }, { 0x36F70, 0x05, SONG_STAGE_1 },
	{ 0x215B6, 0x06, SONG_STAGE_2 }, { 0x20000, 0x08, SONG_STAGE_2 },
	{ 0x25944, 0x0C, SONG_STAGE_3 }, { 0x293F8, 0x0C, SONG_STAGE_3 }, { 0x20000, 0x10, SONG_STAGE_3 },
	{ 0x2B22F, 0x0A, SONG_STAGE_3 },
	{ 0x2EA87, 0x16, SONG_STAGE_4 }, { 0x20000, 0x0E, SONG_STAGE_4 }, { 0x34421, 0x17, SONG_STAGE_4 },
	{ 0x2B26D, 0x0E, SONG_STAGE_4 },
	{ 0x20000, 0x16, SONG_STAGE_5 }, { 0x20000, 0x18, SONG_STAGE_5 }, { 0x2BB50, 0x18, SONG_STAGE_5 },
	{ 0x31913, 0x19, SONG_STAGE_5 },
	{ 0x20000, 0x0A, SONG_BOSS }, { 0x20000, 0x0C, SONG_BOSS }, { 0x07C9B, 0x00, SONG_BOSS }, { 0x38E6E, 0x03, SONG_BOSS },
	{ 0x20000, 0x1A, SONG_STAGE_CLEAR },
	{ 0x20000, 0x1C, SONG_BETWEEN_LOOPS },
	{ 0x34E4E, 0x1D, SONG_LAST_BOSS_LEAD }, { 0x3C9B4, 0x07, SONG_LAST_BOSS_LEAD },
	{ 0x12F48, 0x01, SONG_LAST_BOSS }, { 0x1CB74, 0x01, SONG_LAST_BOSS },
	{ 0x20000, 0x1E, SONG_ENDING }, { 0x279DD, 0x1A, SONG_ENDING },
	{ 0x20000, 0x14, SONG_NAME_ENTRY }, { 0x22184, 0x14, SONG_NAME_ENTRY }, { 0x264C9, 0x14, SONG_NAME_ENTRY },
	{ 0x2EAAA, 0x14, SONG_NAME_ENTRY },
	{ 0x30481, 0x13, SONG_SHIP_SELECT },
};

enum { DISC_SATURN, DISC_PLAYSTATION, DISCS };

/* each song on each disc: its track, where it begins, where it loops (seconds from the track's INDEX 01; found by
   the songs' notes against the tracks', and the loops by their onsets: the Final Burn pack is the Saturn's) */
static const hq_song songs[DISCS][SONGS] = {
	{   /* the Saturn's (and the Final Burn pack's WAVs, which are its tracks) */
		{ 3, 0.48f, 8.20f, 83.001f },      /* Silent Outpost Base: stages 1 and 6 */
		{ 4, 0.49f, 32.60f, 91.195f },     /* Gale Force: 2 and 7 (its first half minute the arcade's 20000 bank 06,
		                                      then the loop) */
		{ 5, 0.44f, 0.50f, 56.719f },      /* God of Destruction: 3 and 8 */
		{ 6, 0.55f, 1.90f, 44.738f },      /* Advance Through the Sky: 4 and 9 (from 3DFC4) */
		{ 7, 0.46f, 0.50f, 57.448f },      /* The Battle Intensifies: 5 and 10 */
		{ 8, 0.46f, 1.90f, 66.157f },      /* An Equal Match: the bosses (from 3E82E) */
		{ 9, 0.43f, 0.0f, 0.0f },          /* It's All Up To Me!!: a stage cleared */
		{ 10, 0.46f, 0.0f, 0.0f },         /* Chief's Congratulations: between the loops */
		{ 11, 1.30f, 1.30f, 17.087f },     /* Breakthrough: before 2-5's last boss */
		{ 12, 3.80f, 3.80f, 27.127f },     /* Pressure: the last boss */
		{ 13, 0.45f, 0.0f, 0.0f },         /* My Duty is Done: the ending */
		{ 14, 0.47f, 2.70f, 54.121f },     /* Eternal Soldier: the continue and the name entry */
		{ 2, 0.45f, 2.00f, 25.680f },      /* Sortie Instruction: the ship select, as the home versions have it
		                                      (the arcade's own 4.7 s piece isn't it: held for the whole select) */
	},
	{   /* the PlayStation's: the same songs, another mix, each about 0.4 s earlier in its track */
		{ 3, 0.11f, 7.83f, 82.631f },
		{ 4, 0.11f, 32.22f, 90.815f },
		{ 5, 0.02f, 0.08f, 56.299f },
		{ 6, 0.11f, 1.46f, 44.298f },
		{ 7, 0.0f, 0.04f, 56.988f },
		{ 8, 0.05f, 1.49f, 65.747f },
		{ 9, 0.02f, 0.0f, 0.0f },
		{ 10, 0.01f, 0.0f, 0.0f },
		{ 11, 0.30f, 0.30f, 16.087f },
		{ 12, 3.39f, 3.39f, 26.717f },
		{ 13, 0.10f, 0.0f, 0.0f },
		{ 14, 0.01f, 2.24f, 53.661f },
		{ 2, 0.10f, 2.00f, 25.681f },
	},
};

static int disc = -1;           /* the disc found, or -1 */
static char status[64] = "NO DISC FOUND";
static int song_now = -1;       /* the game's song as last seen (-1: none, or one the discs haven't) */
static uint32_t last_base;
static uint8_t last_bank;
static bool was_playing;
static int quiet;
static int last_stage = -1;     /* the last stage's song heard (SONG_STAGE_1-5): the next stage's read ahead */

/* the song most likely to follow 'song' (-1: none to guess): its track read now */
static void read_ahead(int song)
{
	int next = -1;

	if (song >= SONG_STAGE_1 && song <= SONG_STAGE_5)
	{
		last_stage = song;
		next = SONG_BOSS;
	}
	else if (song == SONG_SHIP_SELECT)
		next = SONG_STAGE_1;
	else if ((song == SONG_BOSS || song == SONG_STAGE_CLEAR || song == SONG_BETWEEN_LOOPS) && last_stage >= 0)
		next = last_stage == SONG_STAGE_5 ? SONG_STAGE_1 : last_stage + 1;    /* (the next stage; after 5, 1 of the
		                                                                         next loop) */
	else if (song == SONG_LAST_BOSS_LEAD)
		next = SONG_LAST_BOSS;
	if (next >= 0 && disc >= 0)
		hq_music_prefetch(songs[disc][next].track);
}

bool hq_songs_open(const char *path)
{
	char where[1024], why[256];

	hq_songs_close();
	paths_find(path && path[0] ? path : "music", where, sizeof(where));
	if (!hq_music_open(where, why, sizeof(why)))
	{
		fprintf(stderr, "hq music: %s\n", why);
		snprintf(status, sizeof(status), "NO DISC FOUND");
		return false;
	}
	{
		/* the disc told by its track 3's length: the Saturn's 171.1 s, the PlayStation's 162.2 s (from INDEX 01) */
		const double seconds = cd_audio_track_length(hq_music_disc(), 3) / (double)CD_AUDIO_RATE;

		disc = seconds > 166.5 ? DISC_SATURN : seconds > 150.0 ? DISC_PLAYSTATION : -1;
		if (disc < 0)
		{
			fprintf(stderr, "hq music: %s (%s): its track 3 isn't DonPachi's (%.1f s)\n", where,
				cd_audio_kind(hq_music_disc()), seconds);
			snprintf(status, sizeof(status), "WRONG DISC");
			hq_music_close();
			return false;
		}
		snprintf(status, sizeof(status), "%s", disc == DISC_SATURN ? "SATURN" : "PLAYSTATION");
		hq_music_prefetch(songs[disc][SONG_SHIP_SELECT].track);    /* (the first song a game plays) */
		fprintf(stderr, "hq music: %s (%s), the %s disc\n", where, cd_audio_kind(hq_music_disc()),
			disc == DISC_SATURN ? "Saturn" : "PlayStation");
	}
	return true;
}

void hq_songs_close(void)
{
	hq_music_close();
	disc = -1;
	song_now = -1;
	was_playing = false;
	last_stage = -1;
}

static int song_of(uint32_t base, uint8_t bank)
{
	for (size_t index = 0; index < sizeof(pieces) / sizeof(pieces[0]); index++)
		if (pieces[index].base == base && pieces[index].bank == bank)
			return pieces[index].song;
	return -1;
}

void hq_songs_frame(bool on)
{
	const cave_oki_voice *const voice = &cave_board.sound.oki[0].voice[0];

	if (!on || disc < 0)
	{
		if (song_now >= 0)
			hq_music_play(NULL);
		song_now = -1;
		was_playing = false;
		return;
	}
	if (voice->playing)
	{
		const uint8_t bank = cave_board.sound.bank[(voice->base >> 16) & 3u];

		if (!was_playing || voice->base != last_base || bank != last_bank)
		{
			/* a piece begun: its song, if another (one the discs haven't: the arcade's own heard) */
			const int song = song_of(voice->base, bank);

			if (song != song_now || !was_playing)
			{
				if (song != song_now)
				{
					hq_music_play(song >= 0 ? &songs[disc][song] : NULL);
					read_ahead(song);
				}
				song_now = song;
			}
		}
		last_base = voice->base;
		last_bank = bank;
		was_playing = true;
		quiet = 0;
	}
	else if (was_playing && ++quiet >= SILENT_FRAMES
			&& !(song_now == SONG_SHIP_SELECT && cave_work_ram_byte(GAME_MODE + 1u)[0] == 0xBu))
	{
		/* (the ship select's song goes on while the select is up: the arcade's piece is shorter) */
		/* the song over (or stopped: a stage's end, a reset) */
		hq_music_play(NULL);
		song_now = -1;
		was_playing = false;
	}
}

bool hq_songs_mute_arcade(bool on)
{
	if (!on || disc < 0)
		return false;
	/* (a song whose track couldn't be read: the arcade's, as before) */
	return !(song_now >= 0 && !hq_music_covers() && !hq_music_reading());
}

const char *hq_songs_status(void)
{
	return status;
}
