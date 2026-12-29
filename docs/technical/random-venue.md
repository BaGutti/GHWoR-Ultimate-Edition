# "Random" in the venue list

**Status: built and played headless (branch `feat/random-venue`).** Seen in the log: a new draw for each single song
and each new set, the venue kept for a set's next song (also skipped from the pause or the fail menu) and for a
restart, a new draw after leaving the set.

## What it does

The band lobby's **Venue** list starts with **Random** (German "Zufällig", French "Aléatoire", Spanish "Al azar",
Italian "Casuale"); with imported venues it is on the list of games. The lobby's venue line says the same. In
Quickplay+ and the competitive modes:
- a single song draws a venue each time it is started from the list;
- a set of two or more draws one at its first song and keeps it until the list is empty (played, removed, or left with
  the pause menu's quit), however what is left is started and also with songs added or removed; a new set draws again;
- restarting a song keeps its venue;
- a song the game adds by itself after them keeps the venue too (no venue is loaded between those songs);
- the venue drawn last is not drawn again right after.

Choosing a venue of the list ends it. It lasts until the game closes. It is not offered nor applied online with
someone else, and the Quest, the tutorials, practice and Party Play keep their own venues.

## Which venues

The game's own draw, `quickplay_choose_random_venue`, with our bag
([the random venue](venues-off.md#the-random-venue-imported-venues-too-each-in-its-turn)): unlocked, not switched off
in the launcher, the imported ones too, none twice until each has had its turn. The game's own table of venues left
out of the draw (`$#15143931`) is empty in its data. The bag is shared with Party Play.

## How

- The choice is the script global `ghwor_venue_random`. `g_band_lobby_current_level` keeps the last real venue, so
  nothing the save or the original game does not know is stored.
- `start_gem_scroller` runs `ghwor_venue_random_start` before it compares the loaded zone with `$current_level`: the
  game loads the venue itself, once. A set's later songs get the same `$current_level`, so nothing is loaded.
- The game chooses a song's intro (`Transition_SelectTransition`) before `start_gem_scroller`, for the venue there was,
  so `ghwor_venue_random_start` chooses it again when the venue drawn is another. Without it, an "(Encore)" venue
  followed by a normal one played the game's own encore transition, which ends the song (`EndWithScript =
  end_song_after_transformation`): "You rock!" at the first note, and a set stayed on the results.
- `restart_song` marks a restart; `songlist_create` a new choice. A song whose number in the set is above 1 keeps the
  venue.
- `ghwor_venue_random_set` marks a set of two or more. `src/venues.cpp` clears it when the game's list of songs still
  to play (`$#B50594F8`, each taken out as it ends) is empty.
- Scripts: `ghwor_venue_random_*` (`src/imported_scripts.cpp`); globals, text and log: `src/venues.cpp`.
- The log: `[random venue] drew <zone> (<key>) from <n>: single song | new playlist`, or
  `[random venue] <zone> (<key>) again: kept for the playlist | restart`.

## The list has no pictures

The game's venue list is text only, so the entry is a name.
