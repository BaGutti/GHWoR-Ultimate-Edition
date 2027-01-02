// ghwor - the player's own songs (src/clonehero_songs.cpp) in online play: those everyone has, matched by their notes
// (docs/technical/own-songs-online.md).
#pragma once

#include <cstdint>

namespace guest_qb {
class Arena;
}

namespace clonehero_online {

// With online play on: the library's charts read in the background and their list given to the other players' games.
// Once the songs are in the game's song list.
void Start();
// The background reading stopped (the game closes).
void Stop();

// The song list's line about the songs that are not offered (our ghwor_own_songs_notice, src/imported_scripts.cpp): its
// script globals, and their size.
uint32_t GlobalsBytes();
void SetGlobals(uint8_t* base, guest_qb::Arena& arena);

}  // namespace clonehero_online
