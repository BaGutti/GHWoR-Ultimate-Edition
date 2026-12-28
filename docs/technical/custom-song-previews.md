# Your own songs' previews in the song list

**Symptom.** In the song list, a song of your own with its instruments in separate files played only one of them: often
the backing track, sometimes silence. The previews started and ended at once, where the game's own fade in and out.

**Causes.**
- A preview was read from `song.*` alone (or `preview.*`, which the launcher does not list). In a song with stems that
  file is only what no other one has: a crowd, a synthesizer, or nothing.
- The game plays a preview as it is. The official ones have their fades in the audio.

**Fix** (`src/clonehero_audio.cpp`):
- The preview adds up every stem the song plays but its crowd, each at the level the game gives its track in the song
  (`launcher::loudness::StemWeightDb`). The files are opened at the same time: in 94 songs with several files the
  first read takes 165 ms (the median, from a cold disk; 336 at most), and 5 ms once Windows has them in memory.
- It fades in over 1.5 s and out over 2.5 s, as the official previews do (262 of four of the games measured). Rock Band
  songs' previews too.

**Found beside it:** three stems that never played in the song itself now do, in the band's track (or the voice's):
`rhythm` when there is a `bass` too, `keys`, and `vocals_2` when there is no `vocals`. The first plays with no new scan;
the other two when the song is scanned again. One of them that cannot be read no longer leaves the song out.

**Turning it off.** There is no switch.

**Checked** (2026-12-27): the previews written to files by the game's own reader, before and after ("Atomic Punk" from
silence to -23 dB, "Tuesday's Gone" from -36 to -24; the official ones are about -24), no clipping, and the fades in place.
**Not checked:** by ear in the game.
