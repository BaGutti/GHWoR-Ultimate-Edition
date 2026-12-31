# Song titles with their own game's look (prototype)

**Status:** prototype. All seven looks seen in the game, no crash, the loose paks' textures load.

A song imported from another Guitar Hero shows "title / by artist, year" at its start with that game's fonts and
colors. WoR's own element (`song_intro`, made by the script `intro_song_info`) is restyled; no layout is copied. Guitar
Hero III's title is the exception: three lines of our own (see its section).

| Part | Where |
|---|---|
| Each game's numbers, read from its disc's `uidesc_song_intro` | `src/song_title_look.h` (`kLooks`) |
| Paks found, and the log | `src/song_title_look.cpp` |
| The patch of `intro_song_info` and our `ghwor_title_*` scripts | `src/imported_scripts.cpp` |
| Setting | `song_title_looks`, on by default |

- **A song's game:** the song list's props global it is in (`gh4_songlist_props` to `gh4_3_songlist_props`,
  `gh5_0_songlist_props`, `gh5_1_songlist_props`). A song of the player's library: `game=` in its `library.txt` block (the
  `GameCategory` a World Tour: Definitive Edition song names, in lower case), through `kLibraryGames`. No `game=`, or one
  with no look, keeps WoR's title, and a game without this reads the file as before.
- **Layout:** WoR's `intro_info_stacker` and its `text` line place their children, so `spacing_between` (not the
  children's `Pos`) sets the second line's height. The dark band (`gradient_256`) and World Tour's picture behind the
  title (a sprite of our own) are those games' too.
- **Fonts:** the player's own, renamed `ghwor_<id>_title`, `_small`, `_artist` (WoR uses the originals' names), in
  `data\pak\ghwor_title_<id>.pak.xen`, not compressed. For now a script outside the repository makes it; the importer
  will once the test succeeds.
- **Memory:** one look's pak at a time, in the bottom-up heap: kept from song to song, unloaded when another look's
  song starts.
- **The element's parts:** `#43823ACA` holds the descriptor's root (`song_intro_master_container`) as its only child,
  so the walk goes root first, then part by part: by `local_id` (`ResolveScreenElementID iD = [ { iD } { local_id } ]`),
  then by each child's `GetScreenElementProps` `local_id` (both as the game's scripts do), by index last. The
  descriptor exposes only texts and alphas as the root's own params, so fonts need the parts themselves.
- **Log:** `[title looks]` lines: pak found, song of which game, pak loaded, each font registered, texts restyled,
  the title's fade in and removal. When some part was not reached by `local_id`, the element's tree and each part.

## Not yet proven

1. The missing-glyph fall-back: the texts handed to the host through `FormatText` and two string globals.
2. The picture drawn with `flip_v`.

## Missing glyphs

A font's table maps a character it lacks to glyph 0, which is also one real character: `(` (GH5), `f` (World Tour),
`!` (Metallica). The host reads each pak's title and artist tables; before restyling, the script hands it the two texts
(`FormatText` leaves them as UTF-8) and waits for its answer. A title with a character its font lacks keeps WoR's look
whole; when only the artist's font lacks one, only the artist's line does. A text that cannot be checked takes the
look. The titles and artists of the six discs' songs lack nothing: their `ö`, `ü`, `Ö` and `ï` are in the fonts.

## The dark band and the picture

Both as each disc's descriptor has them. World Tour's, Metallica's and Van Halen's band is twice WoR's thickness and,
on 1280 x 720, its lower edge runs from (0, 466) to (1280, 179); Smash Hits' from (0, 244) up. Its texture is WoR's
own, densest at the top row, and their rotation puts that row at the lower edge: a hard edge there is what the data
says. `flip_h` changes nothing (the texture is uniform across). No script of those discs changes the band.

World Tour, Metallica and Van Halen ship the same picture (same pixels), drawn with `flip_v`, but the last two
descriptors have it `hiddenLocal = true`, so only World Tour's look draws it. Smash Hits' descriptor has none.

## The importer's part

In the launcher (`modules/guitar_hero/title_looks.cpp`), with the songs' import of each of the six games:

- **What:** the three fonts and World Tour's picture read from the player's own disc, renamed `ghwor_<id>_*`, into one
  pak with `ghqb::WritePak`, the same bytes as the prototype's. Never in a repository or a download.
- **Where:** `data\pak\ghwor_title_<id>.pak.xen` in a mod pack of its own, `imported-<id>-titles`, switched on when it
  first appears and removed with the game's imports.
- **Versions:** the game's `songs` version went up (`import_versions.cpp`), so its songs are offered again.
- **A font not found** is a note in the log: the songs are imported and show Warriors of Rock's title.
- **Size:** 0.9 to 2.5 MB a game, 9.2 MB for the six. One loaded at a time, in the bottom-up heap.

## Guitar Hero III

Its title is made by its scripts, not a `uidesc` element: three texts in one font (`text_a10`), in upper case, with no year,
band or picture. WoR's block has two lines, so it is hidden and three texts are made under the same root, which fades and
removes them (`Look::lines`, `LineLooks` in `src/imported_scripts.cpp`).

| Line | Place on 1280 x 720 | Scale | Color |
|---|---|---|---|
| Title | 255, 75 | 1.23 | 210 210 210 250 |
| The song's `artist_text` | 255, 135 | 1.0 x 0.5 | 230 205 160 255 |
| Artist | 255, 150 | 1.0 | 255 190 70 255 |

- **The middle line:** WoR's own text in the player's language ("by", "de"), the same words as on GH III's disc. Library
  songs are all marked as by the original artist, so "as made famous by" is not shown.
- **Upper case:** made by the host, for Latin letters. The font has the Spanish and German capitals, but not `Â Ê Î Ô Û Ë Ï`:
  such a title keeps WoR's look, as does one with `"`, `;`, `[` or `]`.
- **Long lines:** drawn smaller past 985 of the 1280, which GH III does not do.
- **Font:** the launcher's import of GH III's characters writes it. The disc's fonts have a head 4 bytes shorter than WoR's.

## Aerosmith

No disc here to look at: its songs keep WoR's title.
