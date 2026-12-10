/* hq_music_check VBLANKS [OUT.wav]: the home versions' music (hq_songs.h, Cave68kSDK's hq_music.h) played as the
   window port plays it, through a game (music_log's player, kept from harm): the player's disc from DONPACHI_MUSIC
   (or the music folder), the port's output made as main.c makes it (the board's sound, the music not heard while a
   track plays for it, the track added in stereo) and written to OUT.wav (hq_music_check.wav), 48 kHz stereo; each
   song's change printed. FROM=SECONDS: the file begins there. Not in build.sh's list (it needs libchdr): built with
   the objects build.sh makes, runtime/port's cd_audio.c and hq_music.c, ports/sdl2/hq_songs.c and libchdr's
   library (CMake: runtime/port/third_party/libchdr, its chdr-static target; tests/harness/soak.sh builds it from
   libchdr's sources). OUT.wav "-": none written (a long run: a gigabyte for both loops). MORTAL=1: not kept from
   harm, the game played until it is lost (its continue's song), no coin after it */
#include "common.h"
#include "hq_music.h"
#include "hq_songs.h"

#include <SDL.h>
#include <inttypes.h>

static unsigned player_inputs(uint64_t frame)
{
	static uint64_t select_frames;
	static bool played;
	const unsigned mode = ram_word(0x1018ECu);
	unsigned held = 0;

	if (getenv("MORTAL") && played && mode != 7u)
		return 0;    /* (lost: the continue left to run out, no coin again) */
	if (mode == 0xBu)
	{
		if (++select_frames > 60 && (select_frames / 8) % 2)
			held = CAVE_BUTTON1;
	}
	else if (mode == 7u)
	{
		const int x = (int16_t)ram_word(0x102158u + 6u) >> 6;
		int target = 40 + (int)(frame / 3 % 160);

		if ((frame / 480) & 1)
			target = 200 - (int)(frame / 3 % 160);
		if (getenv("MORTAL"))
			played = true;
		else
			*cave_work_ram_byte(0x102196u) = 2;    /* (kept from harm) */
		if (x < target - 4)
			held |= CAVE_RIGHT;
		else if (x > target + 4)
			held |= CAVE_LEFT;
		held |= (frame / 2) % 2 ? CAVE_BUTTON1 : 0u;
		if ((frame / 300) % 4 == 3)
			held |= CAVE_BUTTON1;
	}
	else if (frame % 120 < 4)
		held = CAVE_COIN;
	else if (frame % 120 > 60 && frame % 120 < 64)
		held = CAVE_START;
	return held;
}

static void put32(FILE *f, uint32_t v)
{
	fputc(v & 255, f); fputc(v >> 8 & 255, f); fputc(v >> 16 & 255, f); fputc(v >> 24 & 255, f);
}

int main(int argc, char **argv)
{
	const uint64_t vblanks = argc > 1 ? strtoull(argv[1], NULL, 10) : 20000;
	const char *const name = argc > 2 ? argv[2] : "hq_music_check.wav";
	FILE *const out = strcmp(name, "-") ? fopen(name, "wb") : NULL;
	const double from = getenv("FROM") ? atof(getenv("FROM")) : 0.0;
	uint64_t written = 0, made = 0;
	bool covered = false;

	SDL_Init(0);
	if (!hq_songs_open(getenv("DONPACHI_MUSIC") ? getenv("DONPACHI_MUSIC") : "music"))
		return 1;
	printf("disc: %s\n", hq_songs_status());
	if (out)
	{
		fwrite("RIFF\0\0\0\0WAVEfmt ", 1, 16, out);
		put32(out, 16); put32(out, 1u | 2u << 16); put32(out, 48000); put32(out, 48000 * 4); put32(out, 4u | 16u << 16);
		fwrite("data\0\0\0\0", 1, 8, out);
	}
	start_game();
	cave_board.in0 = cave_board.in1 = 0xFFFFu;
	while (cave_board.frame < vblanks)
	{
		int16_t mono[2048], stereo[4096];
		unsigned count;

		program_run_frame();
		hq_songs_frame(true);
		if (hq_music_covers() != covered)
		{
			covered = !covered;
			printf("%7" PRIu64 " (%.1f s) %s\n", cave_board.frame, made / 48000.0,
				covered ? "a track plays: the arcade's music not heard" : "the arcade's music heard");
		}
		/* (a track being read: waited for, as the port's 57.5 frames a second would mostly not notice; NOWAIT=1: the
		   game runs on meanwhile, as fast as it goes) */
		for (int waits = 0; !getenv("NOWAIT") && waits < 500 && hq_music_reading(); waits++)
			SDL_Delay(10);
		if (hq_music_covers() != covered)
		{
			covered = !covered;
			printf("%7" PRIu64 " (%.1f s) %s (read)\n", cave_board.frame, made / 48000.0,
				covered ? "a track plays: the arcade's music not heard" : "the arcade's music heard");
		}
		cave_sound_set_level(CAVE_SOUND_MUSIC, hq_songs_mute_arcade(true) ? 0.0f : 1.0f);    /* (as main.c) */
		while ((count = cave_sound_take(mono, 2048u)) > 0)
		{
			for (unsigned i = 0; i < count; i++)
				stereo[i * 2u] = stereo[i * 2u + 1u] = mono[i];
			hq_music_mix(stereo, count, 0.75f);
			if (out && made / 48000.0 >= from)
			{
				fwrite(stereo, 4, count, out);
				written += count;
			}
			made += count;
		}
		cave_board.in0 = (uint16_t)~player_inputs(cave_board.frame);
	}
	if (out)
	{
		fseek(out, 4, SEEK_SET);
		put32(out, (uint32_t)(36u + written * 4u));
		fseek(out, 40, SEEK_SET);
		put32(out, (uint32_t)(written * 4u));
		fclose(out);
	}
	hq_songs_close();
	return 0;
}
