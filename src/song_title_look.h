// ghwor - a song's title at its start with its own game's look (docs/technical/song-title-looks.md).
//
// The fonts are the player's own, from that game's disc, renamed, in a pak of their own (data\pak\ghwor_title_<id>.pak
// in the game's files or a pack); the layout's numbers are below, read from each disc's uidesc_song_intro. Our scripts
// (src/imported_scripts.cpp, made from this table) load the pak and restyle WoR's own song_intro element.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace guest_qb {
class Arena;
}

namespace song_title_look {

// A look with texts of its own in place of WoR's element's (GH3's, made by its script, not a descriptor): the title, the
// song's "by" and the artist without the year, in upper case, each on its line. Pos from the centre of 1280 x 720 (there
// 255 across, at 75, 135 and 150); a line too long for its dims is drawn smaller.
struct Lines {
  const char* title = nullptr;  // null: WoR's element restyled
  const char* small = nullptr;
  const char* artist = nullptr;
};

struct Look {
  const char* id;        // the pak's and our files' names: ghwor_title_<id>.pak, ghwor_<id>_title / _small / _artist
  const char* songlist;  // the song list's props global the game's imported songs are in (song_import.cpp)
  // The one character its title and artist fonts draw with glyph 0, which is also what a missing one maps to (0: none
  // that a title would use).
  char16_t glyph0;
  // SE_SetProps of each part, as that disc's descriptor has it: the block, the title, the second line, "by", the
  // artist. The stacker and the line lay their children out, so spacing_between places the second line.
  const char* stacker;
  const char* title;
  const char* row;
  const char* small;
  const char* artist;
  const char* gradient;    // the dark band behind, null where WoR's own is the same
  const char* emblem;      // the picture behind (ghwor_<id>_emblem, 256 x 256, drawn upside down as there): Pos from the centre.
                           // World Tour's only: Metallica's and Van Halen's descriptors keep theirs hidden (hiddenLocal)
  const char* cover_rgba;  // a cover's texts, null where WoR's colour is the same
  Lines lines = {};        // with these, the parts above are not used
};

inline constexpr std::array<Look, 7> kLooks = {{
    {"gh3", "gh3_songlist_props", 0, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
     {"Pos = (-385.0,-285.0) dims = (985.0,64.0) internal_scale = (1.23,1.23) rgba = [ 210 210 210 250 ]",
      "Pos = (-385.0,-225.0) dims = (985.0,26.0) internal_scale = (1.0,0.5) rgba = [ 230 205 160 255 ]",
      "Pos = (-385.0,-210.0) dims = (985.0,52.0) internal_scale = (1.0,1.0) rgba = [ 255 190 70 255 ]"}},
    {"gh5", "gh5_0_songlist_props", u'(',
     "Pos = (129.0,60.0) spacing_between = -11",
     "rgba = [ 150 220 255 255 ] internal_scale = (0.68,0.68) internal_just = [ -1.0 -1.0 ] blend = Add "
     "use_shadow = false Pos = (0.0,42.5) dims = (704.0,85.0)",
     "Pos = (0.0,99.0) internal_just = [ -1.0 0.0 ]",
     "rgba = [ 150 220 255 255 ] internal_scale = (0.4,0.4) Pos = (15.8,25.0)",
     "rgba = [ 150 220 255 255 ] internal_scale = (0.5,0.5) Pos = (241.6,25.0) dims = (400.0,83.0) line_spacing = 0.7",
     nullptr, nullptr, nullptr},
    {"bh", "gh5_1_songlist_props", 0,
     "Pos = (129.0,60.0) spacing_between = -9",
     "rgba = [ 150 220 255 255 ] internal_scale = (0.68,0.68) internal_just = [ -1.0 0.6 ] blend = Add "
     "use_shadow = false Pos = (0.0,42.5) dims = (704.0,85.0)",
     "Pos = (0.0,101.0) internal_just = [ -0.9 0.0 ]",
     "rgba = [ 150 220 255 255 ] internal_scale = (0.4,0.4) Pos = (44.72,25.0)",
     "rgba = [ 150 220 255 255 ] internal_scale = (0.5,0.5) Pos = (270.52,25.0) dims = (400.0,83.0) "
     "line_spacing = 0.7",
     nullptr, nullptr, nullptr},
    {"ghwt", "gh4_songlist_props", u'f',
     "Pos = (130.0,60.0) spacing_between = -11",
     "rgba = [ 255 192 128 255 ] internal_scale = (0.4,0.4) internal_just = [ -1.0 -1.0 ] blend = blend "
     "use_shadow = true shadow_rgba = [ 0 0 0 255 ] shadow_offs = (3.0,2.0) Pos = (0.0,42.5) dims = (600.0,85.0)",
     "Pos = (0.0,99.0) internal_just = [ -1.0 -1.0 ]",
     "rgba = [ 192 64 0 255 ] internal_scale = (0.4,0.4) blend = blend shadow_offs = (3.0,2.0)",
     "rgba = [ 192 64 0 255 ] internal_scale = (0.3,0.3) blend = blend shadow_offs = (3.0,2.0)",
     "Pos = (-325.947,-226.526) scale = (80.0,2.0) alpha = 0.5 rot_angle = 167.341 flip_h = true",
     "(-573.613,-224.573)", "[ 255 192 128 255 ]"},
    {"ghm", "gh4_1_songlist_props", u'!',
     "Pos = (129.0,70.826) spacing_between = -30",
     "rgba = [ 170 170 170 255 ] internal_scale = (0.75,0.75) internal_just = [ -1.0 -1.0 ] blend = blend "
     "use_shadow = true shadow_rgba = [ 0 0 0 255 ] shadow_offs = (3.0,2.0) Pos = (0.0,42.5) dims = (600.0,85.0)",
     "Pos = (0.0,80.0) internal_just = [ -1.0 -1.0 ]",
     "rgba = [ 150 150 150 255 ] internal_scale = (0.4,0.4) blend = blend",
     "rgba = [ 130 130 130 255 ] internal_scale = (0.57,0.57) blend = blend shadow_offs = (3.0,2.0)",
     "Pos = (-325.947,-226.526) scale = (80.0,2.0) alpha = 0.5 rot_angle = 167.341 flip_h = true",
     nullptr, "[ 170 170 170 255 ]"},
    {"ghsh", "gh4_2_songlist_props", 0,
     "Pos = (129.0,70.826) spacing_between = -30",
     "rgba = [ 203 151 51 255 ] internal_scale = (0.75,0.75) internal_just = [ -1.0 -1.0 ] blend = blend "
     "use_shadow = true shadow_rgba = [ 0 0 0 255 ] shadow_offs = (2.0,2.0) Pos = (0.0,42.5) dims = (600.0,85.0)",
     "Pos = (0.0,80.0) internal_just = [ -1.0 -1.0 ]",
     "rgba = [ 230 230 230 255 ] internal_scale = (0.4,0.4) blend = blend",
     "rgba = [ 230 230 230 255 ] internal_scale = (0.57,0.57) blend = blend shadow_offs = (2.0,2.0)",
     "Pos = (-705.016,-366.617) scale = (80.0,2.0) alpha = 0.7 rot_angle = 157.341 flip_h = true",
     nullptr, "[ 203 151 51 255 ]"},
    {"ghvh", "gh4_3_songlist_props", 0,
     "Pos = (149.0,90.826) spacing_between = -30",
     "rgba = [ 255 0 0 255 ] internal_scale = (0.4,0.4) scale = (2.3,2.5) internal_just = [ -1.0 -1.0 ] "
     "blend = blend use_shadow = true shadow_rgba = [ 0 0 0 255 ] shadow_offs = (3.0,2.0) Pos = (0.0,37.5) "
     "dims = (1200.0,30.0)",
     "Pos = (0.0,70.0) internal_just = [ -1.0 -1.0 ]",
     "rgba = [ 255 255 255 255 ] internal_scale = (0.4,0.4) blend = blend",
     "rgba = [ 255 255 255 255 ] internal_scale = (0.57,0.57) blend = blend shadow_offs = (3.0,2.0)",
     "Pos = (-325.947,-226.526) scale = (80.0,2.0) alpha = 0.5 rot_angle = 167.341 flip_h = true",
     nullptr, "[ 255 0 0 255 ]"},
}};

// The look of a library song's game (library.txt's game=: the category its song.ini names, in lower case), null for a
// game with none here.
struct LibraryGame {
  const char* game;
  const char* look;  // its id in kLooks
};
inline constexpr std::array<LibraryGame, 11> kLibraryGames = {{
    {"gh3", "gh3"}, {"gh3dlc", "gh3"},
    {"gh5", "gh5"}, {"gh5dlc", "gh5"}, {"bh", "bh"}, {"ghwt", "ghwt"}, {"ghwtdlc", "ghwt"}, {"ghm", "ghm"},
    {"ghsh", "ghsh"}, {"ghshits", "ghsh"}, {"ghvh", "ghvh"},
}};
constexpr const char* LookOfLibraryGame(std::string_view game) {
  for (const LibraryGame& g : kLibraryGames) {
    if (game == g.game) return g.look;
  }
  return nullptr;
}

// The element's parts our style script reaches, in the descriptor's tree (uidesc_song_intro, the same shape in every
// game): local_id, the parent's step and the place among its children. The script's element (#43823ACA) holds the
// descriptor's root as its only child (seen in game), so the root is a step too (0: the element itself if not there).
// ghwor_title_note_steps holds two bits a step: how it was reached (kStepWays). All by local_id is kAllByLocalId,
// and only otherwise is the tree walked and logged.
struct Step {
  const char* local_id;
  int parent;
  int index;
};

inline constexpr std::array<Step, 15> kSteps = {{
    {"song_intro_master_container", -1, 0},       // 0
    {"intro_info_stacker", 0, 0},                 // 1
    {"intro_title", 1, 0},                        // 2
    {"text", 1, 1},                               // 3
    {"intro_performed", 3, 0},                    // 4
    {"intro_artist", 3, 1},                       // 5
    {"cover_info", 0, 2},                         // 6
    {"intro_cover_info_stacker", 6, 0},           // 7
    {"cover_intro_title", 7, 0},                  // 8
    {"text", 7, 1},                               // 9
    {"intro_performed", 9, 0},                    // 10
    {"intro_artist", 9, 1},                       // 11
    {"cover_intro_performed", 9, 2},              // 12
    {"cover_intro_artist", 9, 3},                 // 13
    {"gradient_256", 0, 1},                       // 14
}};

// The longest upper-case text the host makes for a look with lines of its own, in characters.
inline constexpr int kUpperText = 255;

inline constexpr uint32_t kAllByLocalId = ((1u << (2 * kSteps.size())) - 1) / 3;

inline constexpr std::array<const char*, 4> kStepWays = {"NOT found", "by local_id", "by local_id (walking)",
                                                         "by index"};

// The element's real tree as the script walks it, for the log: nodes noted at most (the descriptor has 16 and the
// element) and the deepest level walked.
inline constexpr int kTreeSlots = 24;
inline constexpr int kTreeDepth = 5;

// The guest memory SetGlobals needs.
uint32_t GlobalsBytes();

// The scripts' globals: ghwor_title_on, ghwor_title_has_<id> (that look's pak is there), ghwor_title_want,
// ghwor_title_loaded, and the notes the host logs.
bool SetGlobals(uint8_t* base, guest_qb::Arena& arena);

// Once a frame on the game's main thread: the scripts' steps logged, and after a load the fonts looked up.
void OnMainFrame();

}  // namespace song_title_look
