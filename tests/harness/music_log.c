/* music_log [VBLANKS]: the samples the sound chips start that are music: all of the music chip's (#0; it used to be
   those over 2 seconds only, which left out four songs' short first pieces: hq_songs.c) and the other's long ones
   (over 2 seconds), as they
   start and stop, through a game played by slowdown_check's simple player kept from harm (INVINCIBLE: $102196),
   both loops, the ending and the name entry: the frame, the game's mode, loop and stage, the chip, the voice, the
   sample's start in the chip's 256 KB and its 64 KB bank (the NMK112's), its length. For the home versions' music
   (the HQ soundtrack, DonPachi Recomp issue #8): which song the game starts where */
#include "common.h"

#include <inttypes.h>

static bool played;

static unsigned player_inputs(uint64_t frame)
{
	static uint64_t select_frames;
	const unsigned mode = ram_word(0x1018ECu);
	unsigned held = 0;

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
		if (!getenv("MORTAL"))
			*cave_work_ram_byte(0x102196u) = 2;    /* (kept from harm) */
		else
		{
			/* (MORTAL: lives lost, then the continue left to count down, the game over and the name entry: the
			   score set high enough for the table) */
			*cave_work_ram_byte(0x10177Au) = 0x05;
			played = true;
		}
		if (x < target - 4)
			held |= CAVE_RIGHT;
		else if (x > target + 4)
			held |= CAVE_LEFT;
		held |= (frame / 2) % 2 ? CAVE_BUTTON1 : 0u;
		if ((frame / 300) % 4 == 3)
			held |= CAVE_BUTTON1;
	}
	else if ((getenv("MORTAL") && (played || frame < 6000)))
		held = 0;    /* (the attract mode first; after the game, no continue) */
	else if (frame % 120 < 4)
		held = CAVE_COIN;
	else if (frame % 120 > 60 && frame % 120 < 64)
		held = CAVE_START;
	return held;
}

int main(int argc, char **argv)
{
	const uint64_t vblanks = argc > 1 ? strtoull(argv[1], NULL, 10) : 200000;
	/* PCM=FILE: the port's sound output too, the music alone (48,000 a second, 16-bit mono), for matching the home
	   versions' tracks to the songs. MORTAL=1: the attract mode first, then a game lost (its score set high), the
	   continue left to run out, the game over and the name entry */
	FILE *const pcm = getenv("PCM") ? fopen(getenv("PCM"), "wb") : NULL;
	uint64_t pcm_samples = 0;

	if (pcm)
	{
		cave_sound_set_level(CAVE_SOUND_EFFECTS, 0.0f);
		cave_sound_set_level(CAVE_SOUND_VOICES, 0.0f);
	}
	uint32_t was_base[2][4] = { { 0 } };
	bool was_playing[2][4] = { { false } };

	start_game();
	cave_board.in0 = cave_board.in1 = 0xFFFFu;
	while (cave_board.frame < vblanks)
	{
		program_run_frame();
		if (pcm)
		{
			/* (the port's own output, the music alone: 48,000 a second) */
			int16_t out[4096];
			unsigned got;

			while ((got = cave_sound_take(out, 4096)) > 0)
			{
				fwrite(out, 2, got, pcm);
				pcm_samples += got;
			}
		}
		cave_sound_drop();
		for (int chip = 0; chip < 2; chip++)
			for (int v = 0; v < 4; v++)
			{
				const cave_oki_voice *const voice = &cave_board.sound.oki[chip].voice[v];
				const bool started = voice->playing && (!was_playing[chip][v] || voice->base != was_base[chip][v]);
				const double rate = chip == 0 ? 8000.0 : 16000.0;    /* (MAME's: 1.056 MHz and 2.112 MHz / 132) */
				/* (the music chip's all: a song's short first piece too, the ship select's 2F1B2 of 1.2 s; the other's
				   long ones) */
				const bool long_one = chip == 0 || voice->count > 2.0 * rate;

				if (started && long_one)
					printf("%7" PRIu64 " %10" PRIu64 " START mode %X loop %u stage %u  chip %d voice %d  base %05X bank %02X  %5.1fs\n",
						cave_board.frame, pcm_samples, ram_word(0x1018ECu), ram_word(0x101A42u), ram_word(0x101A40u), chip, v,
						(unsigned)voice->base, cave_board.sound.bank[chip * 4 + (int)(voice->base >> 16)],
						voice->count / rate);
				if (was_playing[chip][v] && !voice->playing && long_one)
					printf("%7" PRIu64 " stop  chip %d voice %d (at %.1fs of it)\n", cave_board.frame, chip, v,
						voice->sample / rate);
				was_playing[chip][v] = voice->playing;
				was_base[chip][v] = voice->base;
			}
		cave_board.in0 = (uint16_t)~player_inputs(cave_board.frame);
	}
	if (pcm)
		fclose(pcm);
	return 0;
}
