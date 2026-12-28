# The song's time over its progress bar

**What it does.** With **Song time** on (launcher: Customize > Gameplay; the game's own menu, START + BACK, Gameplay > HUD;
`ghwor_song_time = true`, off by default), a small panel over the song's progress bar shows the minutes and seconds
played so far (`1:07`). It counts from the start of the song's audio, 0:00 until then, and stops with the pause.

**How.** Everything is the game's: no picture of ours.
- `HUD_update_progress_meter`, the game's script that moves the progress bar twelve times a second, also calls
  `ghwor_song_time_update` with the song's time (`src/imported_scripts.cpp`). The texts are written only when the second
  changes.
- `ghwor_song_time_create` makes the panel inside the bar's own container (`progress_container`), so it moves, scales and
  goes away with it: the two pictures of the note streak's panel under the score (`streak`, `streak_front`) and its
  numbers (`fontgrid_numeral_A1`), in the same places. That font has no colon: it is two of its points.
- Its place depends on the meter: Quickplay's (`uidesc_star_meter`), or the Quest's and the power challenges'
  (`uidesc_career_star_meter`, whose root is `HUD_career_meter` and whose panels are smaller). Its right end is the bar's,
  under the career's sun. In the Quest's last battle (`is_ampzilla_battle`) the meter is a guitar whose horn covers that
  end, so the panel ends where the horn begins.

**When a change applies.** At once, in a song too: the script reads the global `ghwor_song_time` at each pass, which the
game's menu sets.

**Not shown** where the game has no progress bar: Party Play and the competitive modes.
