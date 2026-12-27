# Very long custom songs

**Symptom.** The game crashed while loading some of the player's own songs: solo medleys of 15-30 minutes and whole
albums (a read of an unmapped guest address in `sub_8239EF28`, called from `sub_8218BF88`). Party Play hit them at
random.

**Cause.** The game keeps the notes of the part a player plays in arrays of 8,192 entries inside its note track object
(at +0x80C4 and +0x100C4; its own fields and an array pointer at +0x180FC come right after). A chart with more notes in
a part writes past them and overwrites that pointer. WoR's disc songs have at most 3,560 (Fury of the Storm's drums);
a library of Clone Hero songs had 16 over 8,192 (up to 19,630).

**Fix.** The game plays every note of such a part.

- The three arrays (the notes' lengths at +0xC4, their times at +0x80C4, the lengths summed at +0x100C4) are filled in
  one place, `sub_82189F08`, and only the lengths are read back, at `0x82189B30`. `hooks/long_charts.toml` and
  `src/long_charts.cpp` keep the entries from 8,192 on outside the game's memory, by note track; the entries below stay
  where they were. Nothing changes for a part of 8,192 notes or fewer.
- The launcher's converter (`recomp_launcher/modules/guitar_hero/clonehero_import.cpp`) writes two paks for such a song: one that
  ends at 8,191 notes a part (`CapNotes`, which leaves out the star power phrases and tap spans after the last note
  too), as before this, and one with every note (`charts\<id>_full_song.pak.z`). `library.txt` says so: `notes_past`, the
  notes past the limit (0 for almost every song), and `file_full`, the second pak.
- The game plays `file_full` when it is there (`TakeWholeCharts` in `src/clonehero_songs.cpp`) and `file` when it is not.
  A game of before this reads `file`, so going back to one does not crash.
- A song converted before has no `notes_past` line. The scan reads its pak once and, when a part ends at exactly 8,191
  notes, offers it as "Long songs that were cut short". Until then it plays as before, without its last notes.

The beat lines have no such limit (an 80-minute album's 11,460 load). A long album has a second limit, its sound:
[files of more than 2 GB](files-over-2-gb.md).

**Left as they were.** GHWT: Definitive Edition's songs end at 8,191 notes a part. Online, a song is told by the notes it
plays, so one of these albums is not offered with someone whose version still cuts it.

**How to turn it off.** Not a setting.

The room for every note, and the second chart, are shreddingvegeta's work.
