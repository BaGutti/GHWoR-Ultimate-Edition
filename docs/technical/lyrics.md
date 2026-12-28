# Lyrics on screen while playing

**What it does.** With **Lyrics on screen (karaoke)** on (launcher: Customize > Gameplay; `ghwor_show_lyrics = true`,
off by default), the song's lyrics are shown while you play guitar, bass or drums: the current line and the next, with
no microphone, no pitch lanes and no score.

**How.** The game has this display and never switches it on: at a song's start, with the global
`g_backup_vocals_enabled` (0 on the disc) and at most three players, it makes a lyrics-only vocals highway that belongs
to no player and reads the song's Easy vocals chart. The option makes that global 1 (`src/lyrics.cpp`).

They sit at the top of the screen: the game's own place for them is a third down, over the band, and the option moves
it (`g_backup_vocals_highway_offset`, 140 on the disc, -40 here).

**When they appear.** The game makes the display before the band's intro, and it shows the first line at once: it sat
on screen over the intro. It is now made hidden and fades in over a second when the music starts (lines added to the
game's `start_gem_scroller`, `backup_vocals_create_highway` and `begin_song_after_intro`; `ghwor_music_started`).

**On and off in a song.** The switch is also in the pause's panel and in START + BACK. In a pause it hides or shows the
display at once; a song that began without it has it made there, by the lines `start_gem_scroller` has for it
(`ghwor_lyrics_make`). Outside a pause it counts from the next song.

**Size.** **Lyrics size** under the switch (`ghwor_lyrics_size`): very small 50 %, small 75 %, normal 100 % (default) or
large 125 %. The display is scaled and moved so that the lines stay centered and the first one the same distance from
the top (lines added to the game's `backup_vocals_create_highway`, with our globals `ghwor_menu_lyrics_*`). The game works
out how far the fill goes with the word's size on the screen, in a line that has its own units: at another size it
stopped short of a word's end or went past it, so it takes the word's own scale there (`GHWoRLyricsFillHook`).

## How they look (`src/lyrics_look.cpp`, `hooks/lyrics.toml`)

For the lyrics on screen and for a singer's. In the launcher (Customize > Gameplay), START + BACK and the pause's panel.
A change is seen at once, in a pause too: the lines on screen are made again in place, each word measured and put after
the last one, the line centered and the fill left at the same word.

**Font** (`ghwor_lyrics_font`). One of the four the game has loaded: `original` (default, `fontgrid_lyric_a1`), `clean`
(`fontgrid_text_a1`), `slanted` (`fontgrid_text_a3`) or `titles` (`fontgrid_title_a1`, all capitals). The game places
each word after the width it measured, so the words keep their spacing. Each font is brought to the height of the
original's capitals and to the same line. A word with the one character a font lacks keeps the original: `Ó` in
`slanted`, `$` in `titles`, `¦` in `clean`.

**Fill color** (`ghwor_lyrics_color`). `original` (default), `light_blue`, `green`, `yellow`, `orange`, `red`, `pink` or
`purple`. The game makes a line twice, one over the other, and uncovers the upper one as it is sung: its color is a
script global, blue for every kind of phrase. In a singer's moving highway a word sung takes another global's yellow. The
option writes those four. The words not sung yet keep theirs (Star Power's phrases among them).

**Outline** (`ghwor_lyrics_outline`). `original` (default, the game's thin shadow), `border` (a black border around every
letter) or `background` (a dark box behind each line, with round corners; not in a singer's moving highway). The game's
texts have a shadow and no border. With one of the two the shadow gets a color that marks it, and where the game writes
its letters' quads (`sub_8265B870`) ours go in the same batch instead: the shadow eight times around its place, or the
box, painted with a point inside the font's "I". No element more is made. The border takes some 0.04 ms of the CPU a frame, the
background next to nothing.

**Not shown**

- with a singer in the band (the vocals highway has the lyrics already);
- with four players (the game's own condition), and so in Party Play, which keeps four players' places (seen
  2026-12-21: the display is never asked for there);
- on the calibration screen (it plays its highway as a song does; they ran there, 2026-12-20);
- for your own songs (Clone Hero, Rock Band) without lyrics (those with lyrics have them: see
  [singing your own songs](custom-song-vocals.md)).

**The chart.** The display asks for a backup singer's chart (`backup_vocal`), which no song has: the game misses it
and crashes at the song's start. The option gives it the lead vocals' chart instead (`vocal`, a hook at the chart's
loading).

**Guards.** The same file leaves the highway unmade when nobody is in the game (the game would leak it), and keeps two
of the vocals highway's messages from the one with no player, whose handler writes through a player's data
(`hooks/lyrics.toml`).

**Checked** (2026-12-13, 3440x1440 at 160 FPS, the debug menu's bot): a whole Quickplay+ song and its retry, the
lyrics in time and filling in as they are sung; your own songs, a restart from the pause and a song of yours without
lyrics. The switch in the middle of a song, the fonts, colors and outlines changed in the pause, at three sizes, and a
singer's moving highway (2026-12-27, NativeXRenderer). **Not checked:** bass and drums, Practice after a section loops, a
player changing instrument mid-song, a singer's static lyrics and the Xenos renderer with the new looks.

The log says at each song's start whether it has them (`[lyrics]`).
