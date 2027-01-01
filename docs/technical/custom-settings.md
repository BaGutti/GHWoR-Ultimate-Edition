# Custom Settings in the song list

**What.** A song chosen in the song list (green) offers **Custom Settings >** second, after Play Song, in place of
"Download Similar Songs" (which opened the store). It opens two pages:
- **Modifiers**: the first row chooses whose: the whole band or one player. Then that player's instrument's own: All
  HOPOs, All Taps, All Strums, Mirror Mode, Note Shuffle, Color Shuffle, Hyperspeed (guitar and bass); Mirror, Note
  Shuffle, Color Shuffle, Hyperspeed, Auto Kick, Freedrum (drums); Hyperspeed (vocals). Then the band's: No Fail,
  Performance Mode, Focus Mode, HUD Free Mode, Air Instruments, Invisible Rockers. "Turn All Off" at the end. All HOPOs,
  All Taps and All Strums exclude each other. The texts are the game's own (All Strums is ours).
- **Song Speed**: 50 % to 200 % by 5, then to 500 % by 25: the game's own song speed (practice's), in Quickplay+ and Party Play with
  nobody else; the music, the scene and the notes at that speed. The hit window: Default's keeps its length in real
time (the game's); every other preset's is in the song's time (`docs/technical/hit-engine.md`). At any speed
  but 100 % the score is not saved. The music keeps its pitch (see below).
- **Special Characters** (with imported songs' bands or guests): who gets a song's band (everyone, bots only, nobody),
  each game's band look (GH Metallica: normal, 80s, zombie, off; GH Van Halen: normal, young, off), each game's guests
  (on, off) and Alex Van Halen's kit (1-5). They play from the next song, and are written into the launcher's options
  file at once.

Online with another player the item is hidden. The game's modifiers are set where the game itself keeps them (as its
lobby's Extras do, which then show the same values), so the song plays them; the game's rule stays (with most of them
the score is not saved). They are not written into the save. All Strums is ours: the player's notes are neither HOPOs
nor taps.

**Watch the Band** (`$ghwor_cs_watch`, the first page's last row, Quickplay+ only, nobody else; off at each start of
the game). At each song's start (`ghwor_cs_watch_apply`) every local player's `bot_play` is 1, so the game's own bot
plays, and Performance Mode and HUD Free Mode are on; what was there is kept and put back when the song is left
(`ghwor_cs_watch_restore`, from `ui_deinit_gameplay`, and at the next song's start). The row's third choice, "On, with
the highway" (`$ghwor_cs_watch = 2`; played with one song on the four difficulties), turns both modifiers off instead, so the highway shows
whatever the player had chosen; all the rest is the same. The game's scripts' names in
`#...` are their keys.

The game draws a panel over a bot's highway (its accuracy and the buttons that change it, `#A9D1604A`): a watched song
has none. With the hit preset `wor` the bot is the game's own, and it drops notes in fast passages, the same ones each
time. In a song watched with the highway the bot plays with Casual's rules whatever the player's preset
(`custom_settings::WatchingWithHighway`, asked by `src/hit_engine.cpp`), as described in [hit-engine.md](hit-engine.md).

The calibration screen plays a song in Quickplay too, and is never watched (`$calibrate_lag_enabled`): the bot would play
it, and Performance Mode would hide its highway. The choice is kept, and the next song is watched again. Practice and
the tutorials have game modes of their own, which the watch leaves alone.

Nothing of a watched song is saved (`$ghwor_cs_watching`):
- `GuitarEvent_SongWon` does not run the game's end of song (`#51E55096`): no play records, statistics,
  "song_complete" event, leaderboards, friends' challenges, autosave, results screen or next song.
- `IsBandCheating` answers yes: no stars, best scores or achievements (`should_update_achievements` asks it).
- `quickplay_song_complete` does nothing and `challenge_qp_evaluate_progress` returns at once (it saves a challenge's
  grade for a bot too).

The watch starts only if those four were changed (`ghwor_cs_watch_guarded`): otherwise the song is played as usual.

With Guitar Hero III's layout on (`gamepad_guitar_layout`, `keyboard_guitar_layout`) the gameplay takes the player for a
controller, and the bot then hits no note and fails the song. In a watched song the layout is left out
(`custom_settings::Watching`, asked by `src/controller_layout.cpp`); the next song has it again.

A watched song cannot be failed: `GuitarEvent_SongFailed` returns at once. The game's No Fail is not touched.

START opens the game's pause menu. The game gives a player with `bot_play = 1` another controller at a song's start,
and then no START is that player's: a watched song passes that over (`guitar_support_init_players`).

Three seconds after the song's end `ghwor_cs_watch_again` runs `restart_song`, as the pause menu's restart: the same
song again (a list's other songs are not played). START does nothing from the song's end until the song has started
again: a song paused and resumed in those seconds did not start again, and the game takes START away at its own end of
a song too. `restart_song` does not give it back (the pause menu does as it closes), so `ghwor_cs_watch_pause` does,
once the song is under way. The log says each step (`[custom settings] watch: ...`).

**How.** The panel is the game's own song-options panel; its pages are types of our own, drawn by our scripts
(`src/imported_scripts.cpp`: `ghwor_cs_*`, and the game's `songlist_options_create_menu_options` and
`ui_create_songlist_options`, whose first four items' flags are read by position). Their data and texts are globals
made at the start (`src/custom_settings.cpp`). All Strums: two hooks (`hooks/custom_settings.toml`): each note's HOPO
flag cleared where the game builds the notes (`sub_82192858`), and the player's tap phrases answered as none
(`sub_82188388`).

**The songs' bands in game.** Every band a song can get is made at the start (each look, the guests'), and our
`imported_band_apply` takes the one the values name at each song; before, only the launcher's choice was made.
Online play on, alone, the songs' bands, Alex's kits and the in-game highway menu now work too (they waited for no
network game, and with online play on every band lobby is one).

**Online play on, alone.** The game plays no cheat in a network game, and with online play on every band lobby is one,
a player alone too: its cheats' own checks read "not a network game" when nobody else is in the game (11 hooks, the
cheats' gates only). A song's end no longer turns off the cheats not unlocked with the game's codes while Custom
Settings is on.

**The music's pitch at another speed.** The game's song player already keeps the pitch in practice: at a slow speed
it makes a pitch shifter, puts the song's streams through it instead of their busses, and sets its pitch to 1 / speed.
It does so only when its mode is practice; three hooks (`GHWoRSongSpeedPitchHook`, `sub_820D7D68` and `sub_820D8548`)
make a speed other than 100 % read as practice at those three checks only, so Custom Settings' speed takes the same
path. While the speed is not 100 % the streams skip their busses, as in practice (the instruments' own volume rows and
the venue's EQ do not apply then). FMOD's pitch shifter takes a pitch from 0.5 to 2.0 by its parameter's description
(enough to 200 %); the hook lowers that minimum to 0.1 once, so above 200 % its 1 / speed is kept (the shifter's own
code takes any factor). `ghwor.speed_keep_pitch = false`: the pitch rises and falls with the speed.

**Mirror and Note Shuffle keep the sustains.** With either cheat the game's note builder (`sub_82192858`) set every
fret's sustain end to 1 for most notes on guitar and bass (any note with a lane of no time), so a sustained note had no
tail. Two hooks keep the ends (`ghwor.cheats_keep_sustains`, on); the mirroring and the shuffle are the game's. While
such a note is held any fret counts, as the game makes its lanes for both cheats (`local_docs/177`).

**Turn it off.** `ghwor.custom_settings = false` in `ghwor.toml`: the game's own song options.
