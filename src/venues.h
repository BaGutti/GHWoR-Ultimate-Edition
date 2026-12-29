// ghwor - the game's own venues switched off in the launcher (Customize > Stage, GH WoR; local_docs/179 step 2,
// docs/technical/venues-off.md).
#pragma once

#include <cstdint>

namespace guest_qb {
class Arena;
}

namespace wor_venues {

// The guest memory SetGlobals needs.
uint32_t GlobalsBytes();

// ghwor_venues_off: a struct of the switched-off venues' LevelZones keys (= 1), read by our is_venue_unlocked. Empty
// when nothing is off, or when every venue of the game is off and no imported venue is on (the lobby would have no
// venue: all of them stay, with a warning). After imported_venues::Register.
bool SetGlobals(uint8_t* base, guest_qb::Arena& arena);

// The venue on screen, written to the log as a song's music starts (its zone's name, of the game's own venues and the
// imported ones alike), so that the frame rates logged after it can be told apart by venue.
void LogCurrent(const uint8_t* base);

// Each frame: what the random venue's script did ($ghwor_venue_random_event), to the log ([random venue]).
void OnMainFrame();

}  // namespace wor_venues
