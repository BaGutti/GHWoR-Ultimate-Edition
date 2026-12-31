# A song's own venue

**Status: built and played headless (branch `feat/song-venue`), once each.** Seen: the three songs in Tool's venue, a
restart, quitting and playing another song, sets with a Tool song in the middle (also with Random on), a venue chosen by
hand kept for the next song and through a set, and Tool's venue switched off (a normal venue, one shot). Not played:
online, competitive modes, several players.

## What it does

Guitar Hero World Tour's three Tool songs (`dlc302` Parabola, `dlc313` Schism, `dlc331` Vicarious) play in Tool's venue,
`load_z_tool`. The disc has no camera cuts for them: its career plays them only in that venue, which has one camera and
a show of its own. In any other venue they stay on a single shot.

In Quickplay+ and the competitive modes:
- a venue chosen by hand in the lobby comes first, for what is started next: a song, or a whole set. After that, back in
  the song list, the songs have their own venue again;
- "Random" is not a choice of a place: the song's own venue wins over it;
- the next song, and the lobby, have the venue there was before.

Nothing changes when Tool's venue is not imported or is switched off in the launcher, online with someone else, and in
the Quest, the tutorials, practice and Party Play.

## How

- `start_gem_scroller` runs our scripts before it compares the loaded zone with `$current_level`, around
  [Random's](random-venue.md): `ghwor_song_venue_restore`, `ghwor_venue_random_start`, `ghwor_song_venue_start`. The game
  loads the venue itself.
- The song's intro is chosen before `start_gem_scroller`, so it is chosen again when the venue is another one by the end
  of the three (`ghwor_song_venue_seen`).
- A set's next song is prepared behind the results by `#8206F794`: cameras, transition and band, all before
  `start_gem_scroller`. A venue loaded that late took them away: the song after Tool's played on one still shot of the
  venue, without its band. `ghwor_song_venue_next` chooses and loads the venue at the start of that script instead. When
  the venue stays, it does nothing.
- `band_lobby_pick_default_venue` copies `$current_level` into the lobby's venue. It restores the venue from before
  first; otherwise one Tool song would leave its venue to everything after it.
- `ghwor_song_venue_by_hand`: 1 when a venue is chosen in the lobby (`band_lobby_change_global`), 2 once something is
  started with it, 3 when the song list is made again (`songlist_create`). `src/venues.cpp` makes it 0 when the game's
  list of songs still to play (`$#B50594F8`) is empty, as for a random set.
- Scripts: `kSongVenueScripts` (`src/imported_scripts.cpp`); globals and log: `src/venues.cpp`.
- The log: `[song venue] <zone> (<key>): the song's own | the one before the song's own again | chosen by hand, kept for
  a song with its own`.
