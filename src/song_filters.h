// The imported songs' screen filters: the whole picture in black and white, sepia or a tint for a part of the song, as
// GH Metallica, Smash Hits, GH Van Halen and World Tour: Definitive Edition have them (docs/technical/song-filters.md).
#pragma once

#include <cstdint>

namespace guest_qb {
class Arena;
}

namespace ghwor::song_filters {

// The guest memory SetGlobals needs.
uint32_t GlobalsBytes();

// What our imported_screen_filter and imported_screen_color (src/imported_scripts.cpp) read: imported_screen_filters
// {<game> = {<filter> = {color bloom vignette grain}}}, imported_screen_filter_none (the game's own bloom and grain,
// the vignette off), the filter on now (_look, _now) and the switch, ghwor_song_filters. After
// imported_venues::Register, whose globals the color's script also reads: made empty here when nothing is imported.
void SetGlobals(uint8_t* base, guest_qb::Arena& arena);

// While a filter is on, NativeXRenderer's bounced light stays at 1 at most (the setting is not changed), from the same
// frame as the filter: the main thread's frame handed over, and the render thread taking it (src/camera_cuts.cpp's
// hooks).
void OnFrameHandedOver();
void OnFrameTaken();

// The switch changed in the game's settings: at once in a paused song.
void ApplySwitch();

}  // namespace ghwor::song_filters
