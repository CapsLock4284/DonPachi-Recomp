/**
 *    Name:        hq_songs.h
 *    Description: DonPachi's songs and the home versions' tracks they are (the Saturn's and the PlayStation's), for
 *                 SOUND > HQ MUSIC (Cave68kSDK's hq_music.h; DonPachi Recomp issue #8)
 *    Version:     0.1.0
 *    Created:     02-12-2026
 *
 *    license:BSD-3-Clause
 *    The arcade plays a song as pieces of music on the music chip (the M6295 #0, its voice 0), one after another, each
 *    a sample in the chip's 256 KB through the NMK112's banks: a song is known by its pieces (logged through both
 *    loops, the ending, the continue and the name entry: tests/harness/music_log). The tracks were matched to the
 *    songs by their notes, and their loops found the same way (the CD plays a loop twice and fades: its passes are
 *    played again, not copied, so hq_music crossfades them). The ship select's 4.7 s piece is the home versions'
 *    track 02 (Sortie Instruction, looped while the select is up, as they play it); track 15 is theirs alone.
 */
#ifndef DONPACHI_HQ_SONGS_H
#define DONPACHI_HQ_SONGS_H

#include <stdbool.h>

/* The player's disc at 'path' (empty: the music folder beside the program) looked for and opened (NULL: none):
   false if there is none, its reason kept for hq_songs_status */
bool hq_songs_open(const char *path);
void hq_songs_close(void);

/* Once a board frame, the game's music chip watched: its song's track played, or stopped (on, the option) */
void hq_songs_frame(bool on);

/* Whether the music chip is kept quiet for the board's next sound: with HQ MUSIC on ('on') and a disc, always (a
   piece the song table doesn't know is heard as quiet, not as the arcade's song), unless the song playing is one whose
   track couldn't be read */
bool hq_songs_mute_arcade(bool on);

/* The disc found, for the menu: "SATURN", "PLAYSTATION", "NO DISC FOUND" */
const char *hq_songs_status(void);

#endif
