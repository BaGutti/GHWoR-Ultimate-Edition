# The imported songs' screen filters

**What it does.** GH Metallica, Smash Hits, GH Van Halen and World Tour: Definitive Edition turn the whole 3D picture black
and white, sepia or tinted for parts of some songs (Enter Sandman, King Nothing). The songs imported from them do the same
here. **Song filters** (launcher: Settings > Effects; the game's own menu: Graphics; `ghwor_fx_song_filters`) is on by
default. It needs the color correction.

**Status.** Seen in the game with one song or two of each game: the black and white, the sepia, the tints, and the return to
color at the cut. Seen too: the filter off when a song is left, failed or restarted, none in the practice, and the switch off
at the start. Not tried: the switch changed in a paused song.

**What has to be imported again.** The songs of GH Metallica, Smash Hits and GH Van Halen, from their discs, and World Tour:
Definitive Edition's. A song converted before has no filter events and plays as it did. An older game drops the events of a
song converted now.

## Where the filters come from

- Each song's camera track (`<song>_cameras_notes`) has notes that name a filter through the game's own
  `CameraCuts_NoteMapping`: 81 to 88 and 110 to 127 (147 for 127 in World Tour: Definitive Edition). The same note can be
  another filter in GH Van Halen.
- The next camera cut puts the filter on. It stays until another one or `default`.
- The launcher writes them as events of the song: `imported_screen_filter`, with the game (`look`) and the filter's name
  there (`filter`), at the time of that cut. One already on is left out.

## In the game

- `src/song_filters.cpp` holds the values of the filters, 60 in the three games. World Tour: Definitive Edition's are GH
  Metallica's without the grain.
- `imported_screen_filter` (`kSongFilterScripts` in `src/imported_scripts.cpp`) sets the color, the bloom, the grain and the
  vignette. At `default` they go back to the game's own values.
- The filter's bloom is used only in venues of games without a tone map (World Tour, GH Metallica, Smash Hits, GH Van Halen:
  `imported_venue_no_tone_map`), which the filters were made for. Over this game's brighter venues it burned the picture
  white, so there, and in GH5's and Band Hero's, the venue keeps its own.
- This game's color effect has two sets of values, for the dark and the light of the picture, where those games have one.
  A filter gives both the same.
- `imported_screen_color` is the only script that writes `Brightness___Saturation`. It joins the venue's values
  (`imported_venue_colors`) and the filter's: the filter replaces the saturation, and its brightness is multiplied by the
  venue's, so Mods > Stage's brightness still counts.
- The filter goes off when a song is won, failed, restarted or left, and before a new one starts.
- There are none in the tutorials and the practice, as in those games.
- The switch applies at once in a paused song.

While a filter is on, NativeXRenderer's bounced light stays at 1 at most: the filters raise the dark of the picture,
where that light is added, and with the setting at 3 a black and white stretch was a white haze. The setting is not
changed, and the limit starts and ends in the filter's own frame (`OnFrameHandedOver`, `OnFrameTaken`). Bloom needs no
limit: 1 and 1.5 look alike under a filter.

## Not brought

- GH Metallica's film scratches (`Streaks`) and Smash Hits' old `noise`: this game has no such effects.
- The flashes and fades of the notes 101 to 108.
- Note 119: its games' own script does not know the name it gives, so it is `default` there and here.

**Turning it off.** `ghwor_fx_song_filters = false`.
