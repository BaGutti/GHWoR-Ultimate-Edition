// ghwor - a song's converted pak looked at before the game reads it (docs/technical/broken-songs.md).

#pragma once

#include <cstdint>
#include <span>
#include <string>

namespace ghwor {

// What is wrong in `pak`, a song's whole _song.pak as the game sees it, or an empty text. Only what would stop the game
// while it loads the song: in the structs of its scripts' data, a component that is not where the text before it ends.
// The game adds each part's size as it goes, gives back the component it finds in another place, and stops on memory it
// never gave.
std::string ChartFault(std::span<const uint8_t> pak);

}  // namespace ghwor
