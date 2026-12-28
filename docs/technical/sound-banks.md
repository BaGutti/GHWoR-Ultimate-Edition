# A crash choosing a song in Party Play

**Status: fixed; the crash reproduced and gone in a test copy, Party Play itself still to be tried.**

**Symptom.** With venues imported from several games, the game ended when choosing a song in Party Play while another one
played. The log's crash report says `unhandled title read of 0x000001FC`. Versions with the encores of imported venues, up
to 2.4.0.

**Cause.** The game has ten places for sound banks (FSB files) and takes the next free one without looking whether there is
one (`sub_823A8DD8`). It keeps two for itself, a song takes up to three and the song list's preview one. An imported
venue's encore has its sound in a bank of its game, and the first encore played loaded the banks of **every** imported game
and never let them go: five more with five games. Two, five and three are ten, and the preview, which Party Play asks for
with a song playing, had none left.

**Fix.**

- **Only the bank the encore needs** (`kPreloadEncore`, `src/imported_scripts.cpp`): it is loaded in place of the last
  encore's. The most in use is seven.
- **No place left is no crash** (`GHWoRNoBankPlaceHook`, `src/imported_venues.cpp`): the bank is not loaded, which the game
  takes as one that did not open. A preview stays silent and is asked for again until there is a place. The log says
  `[sound banks] no place left for another sound bank`.

**Checked** in a test copy. With the places emptied by hand, entering the song list ended the game with the same report;
with the fix the list goes on, silent, and its previews come back with the places. An encore of World Tour and then one of
Band Hero: one bank at a time, the first one's gone.

**Turn it off.** No switch.
