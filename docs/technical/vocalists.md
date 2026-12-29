# A vocalist for each voice

Tested in the game on Linux (2026-12-28): with a man as the band's vocalist, Again (Flyleaf) had the woman chosen and
Aqualung (Jethro Tull) the other singer chosen; Automatic, going back without a choice, and the ordinary rocker choice
work as before. Not tested: Windows, online play, several players on one PC.

## What it does

A song's own data can say whether a man or a woman sings it (`singer = male` or `female`). When the game plays the
vocals and the band's vocalist is of the other sex, the game takes any character of the right one: its Guitar Heroes,
the disc's ready-made rockers and the player's own. With imported characters that is often one that has nothing to do
with the band.

The band lobby's menu of a vocalist the game plays (Band lineup, then the vocalist) now has two more rows:

- **Male Vocals**: who sings the songs a man sings.
- **Female Vocals**: who sings the songs a woman sings.

Each opens the same list as Choose Rocker, with **Automatic** first: the game's own rule. A choice does not have to be of
that sex. The choices are kept in the options file (`ghwor_vocalist_male`, `ghwor_vocalist_female`: the character's key
in hexadecimal, empty for Automatic).

## What stays as it was

- A singer someone plays keeps their character.
- A song without `singer` keeps the band's vocalist.
- A song's own band or guests (GH Van Halen's, GH Metallica's) keep their singer.
- A character whose import was taken out counts as Automatic.
- `ghwor_demo_mode` in Party Play still replaces nobody, except by a choice made here.

## How

`persistent_band_get_correct_vocals_character` reads the song's `singer` and, when the vocalist's sex differs, asks for a
random profile of the right one. `PatchVocals` (src/imported_scripts.cpp) puts the player's choice before that. The rows
are added to `band_lobby_submenu_states`' `manage_member` when the lobby opens (`ghwor_vocalist_add_rows`), and
`band_lobby_select_rocker` gives a character to `ghwor_vocalist_choose` while a voice is being chosen, without the
game's "Accept?" step.
