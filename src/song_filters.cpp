// ghwor - the imported songs' screen filters (docs/technical/song-filters.md): their values, as script globals.
//
// Notes 81 to 88 and 110 to 127 of those games' camera tracks name a filter, which the next camera cut puts on until
// another or `default`. The launcher writes them as script events of the song (imported_screen_filter, with the game,
// `look`, and the filter's key, `filter`); our scripts (src/imported_scripts.cpp, kSongFilterScripts) put them on.
//
// A filter there is a whole set of screen effects (a tod_manager). Taken from it: the color (bright_sat), the bloom, the
// vignette and the grain, which this game's effects have with the same parameters. Not taken: Streaks (GH Metallica's
// film scratches) and Smash Hits' old `noise`, effects this game does not have, and the depth of field and the godray,
// which the cameras and the venue set here. World Tour: Definitive Edition's are GH Metallica's without the grain.

#include "song_filters.h"

#include <algorithm>
#include <atomic>
#include <bit>
#include <iterator>
#include <string_view>
#include <vector>

#include <native_x_renderer/native_x_renderer.h>
#include <rex/logging/log_category.h>

#include "guest_qb.h"
#include "ingame_menu.h"
#include "settings.h"

namespace ghwor::song_filters {
namespace {

using namespace guest_qb;

struct Color {
  float brightness, contrast, hue, saturation;
  float mix[9];  // red_mix_r, _g, _b, green_mix_r, ..., blue_mix_b: each channel out of the three
};
struct Bloom {
  bool on = false, fullscreen = false, material_filter = false;
  float subtract = 0, subtract_a = 0, modulate = 0, modulate_a = 0, saturation = 1;
};
struct Vignette {
  float alpha = 0, inner = 0, outer = 0;  // alpha 0: none
  float color[3] = {};
};
struct Grain {
  float intensity = 0;  // 0: none
  float color[4] = {}, uv[4] = {};
};
struct Filter {
  std::string_view game;
  uint32_t key;  // the filter's name as the games' scripts have it
  Color color;
  Bloom bloom;
  Vignette vignette;
  Grain grain;
};

// The most of NativeXRenderer's bounced light while a filter is on. The filters raise the dark of the picture, black and
// white most of all, and the light that bounces is added there: with the setting at 3 it came out as a white haze.
constexpr double kBouncedLight = 1.0, kNoLimit = 4.0;

std::atomic<bool> g_handed{false};  // a filter is on in the frame handed to the render thread

uint32_t constexpr K(std::string_view name) {
  uint32_t crc = 0xFFFFFFFF;
  for (const char c : name) {
    crc ^= uint8_t(c);
    for (int i = 0; i < 8; ++i) crc = (crc >> 1) ^ (crc & 1 ? 0xEDB88320 : 0);
  }
  return crc;
}

constexpr Filter kFilters[] = {
    {"ghm", 0xE3D194CD,  // black and white, hard
     {1.209f, 1.1208f, 1.0f, 0.0146f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.1f}},
     {true, true, true, 0.2f, 1.0f, 0.7412f, 1.0f, 0.0732f},
     {},
     {0.1319f, {0.3961f, 0.3961f, 0.3961f, 1.0f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", 0x98B32091,  // black and white
     {1.3735f, 0.9452f, 1.0f, 0.0f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0804f, 0.0f, 0.0f, 1.0476f}},
     {true, true, true, 0.2f, 0.0f, 0.6549f, 1.0f, 1.0f},
     {},
     {0.2015f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", K("vignette"),  // vignette
     {1.0f, 0.8716f, 1.0f, 0.5f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.282f}},
     {true, true, true, 0.3176f, 1.0f, 0.9137f, 1.0f, 1.5824f},
     {0.55f, 0.7546f, 1.1428f, {0.0f, 0.0f, 0.0f}},
     {0.1355f, {0.4745f, 0.4745f, 0.4745f, 1.0f}, {7.0f, 5.0f, 0.0f, 1.0f}}},
    {"ghm", 0xA35589A9,  // grey
     {0.9705f, 1.1064f, 1.0f, 0.3f, {0.9304f, 0.0f, 0.0512f, 0.0f, 1.0f, 0.0368f, 0.0f, 0.0f, 1.502f}},
     {true, false, true, 0.2f, 0.0f, 0.3294f, 1.0f, 1.0f},
     {},
     {0.1099f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", 0x9048CC2B,  // cold
     {1.154f, 1.0184f, 1.0f, 0.5f, {0.6372f, 0.0f, 0.0f, -0.2712f, 1.0916f, 0.0f, 0.0f, 0.0f, 1.6044f}},
     {true, true, true, 0.2f, 0.0f, 0.5765f, 1.0f, 1.0f},
     {},
     {0.1355f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", 0x512C7CBC,  // sepia
     {1.1355f, 0.9452f, 1.0f, 0.25f, {1.0036f, 0.0072f, 0.0f, 0.0f, 0.784f, 0.0f, 0.0f, 0.0f, 0.696f}},
     {true, true, true, 0.3294f, 0.0f, 0.4392f, 3.0f, 0.1538f},
     {0.5276f, 0.5f, 1.1868f, {0.0f, 0.0f, 0.0f}},
     {0.1575f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", K("yellow"),  // yellow
     {1.209f, 1.1208f, 1.0f, 0.3f, {1.0f, -0.066f, -0.0804f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.74f}},
     {true, true, true, 0.2824f, 0.0f, 0.7255f, 1.0f, 0.5494f},
     {},
     {0.1612f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", K("green"),  // green
     {1.0f, 1.0328f, 1.0f, 0.5f, {0.9f, 0.0512f, -0.0512f, -0.15f, 0.8864f, 0.0512f, -0.15f, 0.564f, 0.9892f}},
     {true, false, true, 0.2f, 0.0f, 1.0f, 3.0f, 1.0f},
     {},
     {0.1722f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", 0xDF6B7D51,  // washed red
     {1.3555f, 1.0036f, 1.0f, 0.37f, {1.0184f, -0.1832f, -0.1832f, -0.0952f, 0.9012f, -0.1244f, 0.0368f, -0.0804f, 0.9012f}},
     {true, true, true, 0.2667f, 0.0f, 0.4588f, 3.0f, 0.4102f},
     {},
     {0.1575f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", 0x04BEFF62,  // warm
     {0.9525f, 1.1064f, 1.0f, 0.5348f, {1.238f, 0.0952f, 0.022f, 0.066f, 0.9596f, 0.0f, 0.0952f, 0.0f, 0.9744f}},
     {true, true, true, 0.2235f, 1.0f, 0.7333f, 1.0f, 1.3772f},
     {},
     {0.1905f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", 0x2BF027B8,  // red
     {0.8975f, 1.1356f, 1.0f, 0.3296f, {1.5896f, 0.2416f, 0.1244f, 0.0072f, 1.2088f, 0.3588f, -0.2272f, 0.1832f, 1.6632f}},
     {true, true, true, 0.2314f, 1.0f, 0.3529f, 1.0f, 0.8864f},
     {},
     {0.1722f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", 0x12B0EAC6,  // strong glow
     {1.0f, 1.0f, 1.0f, 0.7838f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
     {true, true, true, 0.0f, 1.0f, 1.0f, 1.0f, 2.0f},
     {},
     {0.0696f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", 0x9BE5DE04,
     {1.15f, 1.0768f, 1.0f, 0.3f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
     {true, true, true, 0.3804f, 0.0f, 0.3608f, 3.0f, 1.4798f},
     {0.2636f, 0.5494f, 1.1576f, {0.0f, 0.0f, 0.0f}},
     {0.1978f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", 0x16573599,
     {1.0f, 1.0f, 1.0f, 0.4836f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
     {true, true, true, 0.2745f, 1.0f, 0.7176f, 1.0f, 1.3846f},
     {0.2f, 0.5f, 1.0f, {0.0f, 0.0f, 0.0f}},
     {0.14f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", 0xECE2EE92,  // almost grey
     {1.172f, 1.0768f, 1.0f, 0.15f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
     {true, true, true, 0.3255f, 0.0f, 0.4039f, 3.0f, 0.3296f},
     {0.2636f, 0.5494f, 1.1576f, {0.0f, 0.0f, 0.0f}},
     {0.1978f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", 0x2C363A16,
     {0.9525f, 1.1064f, 1.0f, 0.5348f, {1.238f, 0.0952f, 0.022f, 0.066f, 0.9596f, 0.0f, 0.0952f, 0.0f, 0.9744f}},
     {true, true, true, 0.2235f, 1.0f, 0.7333f, 1.0f, 1.3772f},
     {},
     {0.1941f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", 0xBDF51854,
     {0.8975f, 1.1356f, 1.0f, 0.3296f, {1.5896f, 0.2416f, 0.1244f, 0.0072f, 1.2088f, 0.3588f, -0.2272f, 0.1832f, 1.6632f}},
     {true, true, true, 0.2314f, 1.0f, 0.3529f, 1.0f, 0.8864f},
     {},
     {0.1722f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", 0xDC2B84D6,
     {1.0f, 1.0768f, 1.0f, 0.044f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
     {true, true, true, 0.2431f, 0.0f, 0.4471f, 3.0f, 1.099f},
     {},
     {0.1758f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", 0x156A0EB0,
     {1.0f, 1.0768f, 1.0f, 0.044f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
     {true, true, true, 0.2431f, 0.0f, 0.4471f, 3.0f, 1.099f},
     {},
     {0.1758f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", 0xD9AF33FE,
     {1.15f, 1.1064f, 1.0f, 0.3f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
     {true, true, true, 0.3804f, 0.0f, 0.3608f, 3.0f, 0.3296f},
     {0.2636f, 0.5494f, 1.1576f, {0.0f, 0.0f, 0.0f}},
     {0.1978f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", 0x3E1E8DFC,
     {1.15f, 1.15f, 1.0f, 0.27f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.282f}},
     {true, true, true, 0.3176f, 1.0f, 0.9137f, 1.0f, 1.5824f},
     {0.55f, 0.7546f, 1.1428f, {0.0f, 0.0f, 0.0f}},
     {0.1465f, {0.4745f, 0.4745f, 0.4745f, 1.0f}, {7.0f, 5.0f, 0.0f, 1.0f}}},
    {"ghm", 0x93454D95,
     {1.33f, 1.25f, 1.0f, 0.03f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0916f}},
     {true, true, true, 0.2941f, 0.0f, 0.2392f, 3.0f, 0.586f},
     {},
     {0.2234f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghm", 0x4F474172,
     {0.9f, 0.9452f, 1.0f, 0.0f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0804f, 0.0f, 0.0f, 1.0476f}},
     {true, true, true, 0.2f, 0.0f, 0.6549f, 1.0f, 1.0f},
     {},
     {0.2015f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghsh", 0xE3D194CD,  // black and white, hard
     {1.3735f, 0.9012f, 1.0f, 0.0f, {1.0f, 0.0f, 0.0512f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.1f}},
     {true, false, true, 0.2f, 1.0f, 0.6549f, 1.0f, 0.0f},
     {},
     {0.1319f, {0.3961f, 0.3961f, 0.3961f, 1.0f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghsh", 0x98B32091,  // black and white
     {1.4f, 0.8132f, 1.0f, 0.0f, {1.0f, 0.0f, -0.2856f, 0.0952f, 1.0f, 0.0804f, 0.0f, 0.0f, 1.0476f}},
     {true, true, true, 0.1176f, 1.0f, 0.2863f, 1.0f, 0.0732f},
     {0.2492f, 0.5f, 1.0f, {0.0f, 0.0f, 0.0f}},
     {0.2f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghsh", K("vignette"),  // vignette
     {0.824f, 0.8716f, 1.0f, 0.359f, {1.0f, 0.0f, -0.2856f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.282f}},
     {true, true, true, 0.3176f, 1.0f, 0.9137f, 1.0f, 1.5824f},
     {0.5276f, 0.8498f, 1.172f, {0.0f, 0.0f, 0.0f}},
     {0.1f, {0.4745f, 0.4745f, 0.4745f, 1.0f}, {7.0f, 5.0f, 0.0f, 1.0f}}},
    {"ghsh", 0xA35589A9,  // grey
     {0.9705f, 0.9596f, 1.0f, 0.1318f, {0.9304f, 0.0f, 0.2416f, 0.0f, 1.0f, 0.0368f, 0.0f, 0.0f, 1.502f}},
     {true, false, true, 0.2f, 0.0f, 0.3294f, 1.0f, 1.0f},
     {},
     {0.1099f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghsh", 0x9048CC2B,  // cold
     {0.806f, 1.0768f, 1.0f, 0.5274f, {1.0328f, 0.0952f, 0.0512f, -0.1684f, 1.194f, 0.0f, -0.022f, 0.0368f, 1.0036f}},
     {true, true, true, 0.2f, 0.0f, 0.2863f, 1.0f, 1.2674f},
     {0.5f, 0.5f, 1.0f, {0.0f, 0.1804f, 0.1373f}},
     {0.1f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghsh", 0x512C7CBC,  // sepia
     {1.3735f, 0.9452f, 1.0f, 0.2858f, {1.0624f, 0.0072f, 0.0f, 0.0f, 0.784f, 0.0f, 0.0f, 0.0f, 0.696f}},
     {true, false, true, 0.3294f, 0.0f, 0.4392f, 3.0f, 0.1538f},
     {0.176f, 0.5f, 1.1868f, {0.4f, 0.1608f, 0.0f}},
     {0.1319f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghsh", K("yellow"),  // yellow
     {0.6225f, 1.0328f, 0.9158f, 0.2784f, {1.5752f, 0.7108f, -0.4176f, 0.7108f, 1.0f, 0.0f, 0.0f, 0.0f, 0.74f}},
     {true, true, true, 0.2824f, 0.0f, 0.7255f, 1.0f, 0.2784f},
     {},
     {0.1612f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghsh", K("green"),  // green
     {1.0f, 1.0328f, 1.0f, 0.5f, {0.9f, 0.0512f, -0.0512f, -0.15f, 0.8864f, 0.0512f, -0.15f, 0.564f, 0.9892f}},
     {true, false, true, 0.2f, 0.0f, 1.0f, 3.0f, 1.0f},
     {},
     {0.1722f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghsh", 0xDF6B7D51,  // washed red
     {0.7875f, 1.0328f, 0.9158f, 0.2784f, {1.5752f, 0.0804f, -0.3296f, 0.3444f, 0.9012f, -0.1244f, 0.0368f, -0.0804f, 0.9012f}},
     {true, true, true, 0.2824f, 0.0f, 0.7255f, 1.0f, 0.2784f},
     {},
     {0.1612f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghsh", 0x04BEFF62,  // warm
     {0.9525f, 1.1064f, 1.0f, 0.5348f, {1.2672f, 0.0952f, 0.066f, 0.1832f, 0.9596f, 0.0f, 0.0952f, 0.0f, 0.9744f}},
     {true, false, true, 0.2235f, 1.0f, 0.7333f, 1.0f, 1.6044f},
     {},
     {0.1905f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghsh", 0x2BF027B8,  // red
     {0.8975f, 0.9892f, 1.0f, 0.359f, {2.0f, 0.2124f, 0.6668f, 0.1244f, 1.2088f, 0.3588f, -0.2272f, 0.1832f, 1.6632f}},
     {},
     {},
     {0.1722f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghsh", 0x12B0EAC6,  // strong glow
     {0.8f, 0.9452f, 1.0f, 0.7106f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
     {true, true, false, 0.0f, 1.0f, 1.0f, 1.0f, 1.5f},
     {},
     {0.0696f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghsh", 0x9BE5DE04,
     {1.15f, 1.0768f, 1.0f, 0.3f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
     {true, true, true, 0.3804f, 0.0f, 0.3608f, 3.0f, 1.4798f},
     {0.2636f, 0.5494f, 1.1576f, {0.0f, 0.0f, 0.0f}},
     {0.1978f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghsh", 0x16573599,
     {1.0f, 1.0f, 1.0f, 0.4836f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
     {true, true, true, 0.2745f, 1.0f, 0.7176f, 1.0f, 1.3846f},
     {0.2f, 0.5f, 1.0f, {0.0f, 0.0f, 0.0f}},
     {0.14f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghsh", 0xECE2EE92,  // almost grey
     {0.916f, 1.0768f, 1.0f, 0.0f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
     {},
     {},
     {}},
    {"ghsh", 0x2C363A16,
     {0.9525f, 1.1064f, 1.0f, 0.5348f, {1.238f, 0.0952f, 0.022f, 0.066f, 0.9596f, 0.0f, 0.0952f, 0.0f, 0.9744f}},
     {true, true, true, 0.2235f, 1.0f, 0.7333f, 1.0f, 1.3772f},
     {},
     {0.1941f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghsh", 0xBDF51854,
     {0.8975f, 1.1356f, 1.0f, 0.3296f, {1.5896f, 0.2416f, 0.1244f, 0.0072f, 1.2088f, 0.3588f, -0.2272f, 0.1832f, 1.6632f}},
     {true, true, true, 0.2314f, 1.0f, 0.3529f, 1.0f, 0.8864f},
     {},
     {0.1722f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghsh", 0xDC2B84D6,
     {1.0f, 1.0768f, 1.0f, 0.044f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
     {true, true, true, 0.2431f, 0.0f, 0.4471f, 3.0f, 1.099f},
     {},
     {0.1758f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghsh", 0x156A0EB0,
     {0.916f, 1.0768f, 1.0f, 0.337f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
     {},
     {},
     {}},
    {"ghsh", 0xD9AF33FE,
     {1.15f, 1.1064f, 1.0f, 0.3f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
     {true, true, true, 0.3804f, 0.0f, 0.3608f, 3.0f, 0.3296f},
     {0.2636f, 0.5494f, 1.1576f, {0.0f, 0.0f, 0.0f}},
     {0.1978f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghsh", 0x3E1E8DFC,
     {1.15f, 1.15f, 1.0f, 0.27f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.282f}},
     {true, true, true, 0.3176f, 1.0f, 0.9137f, 1.0f, 1.5824f},
     {0.55f, 0.7546f, 1.1428f, {0.0f, 0.0f, 0.0f}},
     {0.1465f, {0.4745f, 0.4745f, 0.4745f, 1.0f}, {7.0f, 5.0f, 0.0f, 1.0f}}},
    {"ghsh", 0x93454D95,
     {1.0075f, -0.7984f, 1.0f, 0.0f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
     {},
     {0.9232f, 0.0f, 0.0732f, {0.0f, 0.0f, 0.0f}},
     {}},
    {"ghsh", 0x4F474172,
     {0.916f, 1.0768f, 1.0f, 0.1172f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
     {},
     {},
     {}},
    {"ghvh", 0xE3D194CD,  // black and white, hard
     {1.4105f, 1.1208f, 1.0f, 0.0146f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.01f}},
     {true, true, true, 0.2f, 1.0f, 0.7412f, 1.0f, 0.0732f},
     {},
     {0.1f, {0.3961f, 0.3961f, 0.3961f, 1.0f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghvh", 0x98B32091,  // black and white
     {1.3735f, 0.9452f, 1.0f, 0.0f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0804f, 0.0f, 0.0f, 1.0476f}},
     {true, true, true, 0.2f, 0.0f, 0.6549f, 1.0f, 1.0f},
     {},
     {0.2015f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghvh", K("vignette"),  // vignette
     {1.0f, 0.8716f, 1.0f, 0.3076f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.282f}},
     {true, true, true, 0.3176f, 1.0f, 0.9137f, 1.0f, 1.5824f},
     {0.718f, 0.5714f, 1.0548f, {0.0f, 0.0f, 0.0f}},
     {0.1355f, {0.4745f, 0.4745f, 0.4745f, 1.0f}, {7.0f, 5.0f, 0.0f, 1.0f}}},
    {"ghvh", 0xA35589A9,  // grey
     {1.0f, 1.0624f, 1.0f, 0.3664f, {0.9304f, 0.0f, 0.0512f, 0.0f, 1.0f, 0.0368f, 0.0f, 0.0f, 1.502f}},
     {true, false, true, 0.2f, 0.0f, 0.3294f, 1.0f, 1.0f},
     {},
     {0.1099f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghvh", 0x9048CC2B,  // cold
     {1.154f, 1.0184f, 1.0f, 0.2784f, {0.6372f, 0.0f, 0.0f, -0.2712f, 1.0916f, 0.0f, 0.0f, 0.0f, 1.6044f}},
     {true, true, true, 0.2f, 0.0f, 0.5765f, 1.0f, 1.0f},
     {},
     {0.1355f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghvh", 0x512C7CBC,  // sepia
     {1.3735f, 0.9452f, 1.0f, 0.088f, {1.0036f, 0.0072f, 0.0f, 0.0f, 0.784f, 0.0f, 0.0f, 0.0f, 0.696f}},
     {true, true, true, 0.2f, 0.0f, 0.5961f, 3.0f, 0.2418f},
     {0.5276f, 0.5f, 1.1868f, {0.0f, 0.0f, 0.0f}},
     {0.1575f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghvh", K("yellow"),  // yellow
     {1.227f, 1.0328f, 1.0f, 0.2124f, {1.0f, -0.066f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.4616f}},
     {true, true, true, 0.2f, 0.0f, 0.6118f, 1.0f, 1.2234f},
     {},
     {0.1355f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghvh", K("green"),  // green
     {1.4f, 1.0f, 1.0f, 0.6154f, {0.9f, 0.0512f, -0.0512f, -0.15f, 0.8864f, 0.0512f, -0.15f, 0.5788f, 0.9892f}},
     {true, false, true, 0.2f, 0.0f, 1.0f, 3.0f, 1.0f},
     {},
     {0.1795f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghvh", 0xDF6B7D51,  // washed red
     {1.3555f, 1.0036f, 1.0f, 0.0366f, {1.0184f, -0.1832f, -0.1832f, -0.0952f, 0.9012f, -0.1244f, 0.0368f, -0.0804f, 0.9012f}},
     {true, true, true, 0.2f, 0.0f, 0.5686f, 3.0f, 0.0f},
     {},
     {0.1575f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghvh", 0x04BEFF62,  // warm
     {1.0f, 1.0768f, 1.0f, 0.5348f, {1.3552f, 0.0952f, 0.0512f, 0.066f, 0.9596f, 0.0f, 0.0952f, 0.0f, 0.9744f}},
     {true, true, true, 0.1529f, 1.0f, 0.8196f, 1.0f, 1.7142f},
     {},
     {0.2198f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghvh", 0x2BF027B8,  // red
     {0.8975f, 1.1356f, 1.0f, 0.3296f, {1.5896f, 0.2416f, 0.1244f, 0.0072f, 1.2088f, 0.3588f, -0.2272f, 0.1832f, 1.6632f}},
     {true, true, true, 0.2314f, 1.0f, 0.3529f, 1.0f, 0.8864f},
     {},
     {0.1722f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghvh", 0x12B0EAC6,  // strong glow
     {1.0f, 1.0f, 1.0f, 0.7472f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
     {true, true, true, 0.0f, 1.0f, 1.0f, 1.0f, 2.0f},
     {},
     {0.0696f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghvh", 0x9BE5DE04,
     {1.154f, 1.0476f, 1.0f, 0.0952f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
     {true, true, true, 0.2f, 0.0f, 0.4667f, 3.0f, 1.4946f},
     {0.2636f, 0.5494f, 1.1576f, {0.0f, 0.0f, 0.0f}},
     {0.1978f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},
    {"ghvh", 0x16573599,
     {1.0f, 1.0f, 1.0f, 0.4836f, {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}},
     {true, true, true, 0.2745f, 1.0f, 0.7176f, 1.0f, 1.3846f},
     {0.3808f, 0.5f, 1.0f, {0.0f, 0.0f, 0.0f}},
     {0.25f, {0.5f, 0.5f, 0.5f, 0.5f}, {8.0f, 6.0f, 0.0f, 0.0f}}},};

constexpr std::string_view kMix[9] = {"red_mix_r",   "red_mix_g",  "red_mix_b",  "green_mix_r", "green_mix_g",
                                      "green_mix_b", "blue_mix_r", "blue_mix_g", "blue_mix_b"};

void AddFloat(StructBuilder& s, std::string_view name, float value) {
  s.Add(QbKey(name), kTypeFloat, std::bit_cast<uint32_t>(value));
}

void AddFloats(uint8_t* base, Arena& arena, StructBuilder& s, std::string_view name, const float (&v)[4]) {
  std::vector<uint32_t> words;
  for (const float f : v) words.push_back(std::bit_cast<uint32_t>(f));
  s.Add(QbKey(name), kTypeArray, MakeArray(base, arena, kTypeFloat, words, 0x00010000));
}

uint32_t ColorStruct(uint8_t* base, Arena& arena, const Color& c) {
  StructBuilder s(base, arena);
  AddFloat(s, "brightness", c.brightness);
  AddFloat(s, "contrast", c.contrast);
  AddFloat(s, "hue", c.hue);
  AddFloat(s, "saturation", c.saturation);
  for (int i = 0; i < 9; ++i) AddFloat(s, kMix[i], c.mix[i]);
  return s.address();
}

uint32_t BloomStruct(uint8_t* base, Arena& arena, const Bloom& b) {
  StructBuilder s(base, arena);
  s.Add(QbKey("on"), kTypeInteger, b.on ? 1 : 0);
  if (!b.on) return s.address();
  s.Add(QbKey("fullscreen"), kTypeInteger, b.fullscreen ? 1 : 0);
  s.Add(QbKey("materialfilter"), kTypeInteger, b.material_filter ? 1 : 0);
  AddFloats(base, arena, s, "subtract", {b.subtract, b.subtract, b.subtract, b.subtract_a});
  AddFloats(base, arena, s, "colormodulate", {b.modulate, b.modulate, b.modulate, b.modulate_a});
  AddFloat(s, "saturation", b.saturation);
  return s.address();
}

uint32_t VignetteStruct(uint8_t* base, Arena& arena, const Vignette& v) {
  StructBuilder s(base, arena);
  s.Add(QbKey("on"), kTypeInteger, v.alpha > 0 ? 1 : 0);
  if (v.alpha <= 0) return s.address();
  AddFloat(s, "inner_radius", v.inner);
  AddFloat(s, "outer_radius", v.outer);
  AddFloats(base, arena, s, "color", {v.color[0], v.color[1], v.color[2], 0});
  AddFloat(s, "alpha", v.alpha);
  return s.address();
}

uint32_t GrainStruct(uint8_t* base, Arena& arena, const Grain& g) {
  StructBuilder s(base, arena);
  s.Add(QbKey("on"), kTypeInteger, g.intensity > 0 ? 1 : 0);
  if (g.intensity <= 0) return s.address();
  AddFloat(s, "intensity", g.intensity);
  AddFloats(base, arena, s, "color", g.color);
  AddFloats(base, arena, s, "uv", g.uv);
  return s.address();
}

// An effect of the game's own set (Default_TOD_Manager's screen_FX) by its name, whole; 0 without it.
uint32_t GameEffect(const uint8_t* base, std::string_view name) {
  const uint32_t set = GlobalStruct(base, "Default_TOD_Manager");
  const uint32_t list = set ? Component(base, set, QbKey("screen_FX")) : 0;
  if (!list) return 0;
  for (const uint32_t effect : ArrayStructs(base, L32(base, list + 8))) {
    const uint32_t c = Component(base, effect, QbKey("name"));
    if (c && L32(base, c + 8) == QbKey(name)) return effect;
  }
  return 0;
}

constexpr uint32_t kGlobal = 20, kStruct = 8, kField = 16, kFloats = 12 + 4 * 4;
// A filter: its four parts, and its entry in its game's struct (GH Metallica's also in World Tour's, with its own
// struct of the four parts).
constexpr uint32_t kFilterBytes = 2 * (kStruct + 5 * kField) + (kStruct + 13 * kField) +
                                  (kStruct + 6 * kField + 2 * kFloats) + (kStruct + 5 * kField + kFloats) +
                                  (kStruct + 4 * kField + 2 * kFloats);

}  // namespace

uint32_t GlobalsBytes() {
  return uint32_t(std::size(kFilters)) * kFilterBytes + 8 * kGlobal + 5 * (kStruct + 4 * kField) +
         (kStruct + 13 * kField) + 3 * (kStruct + kField) + 2 * kStruct;
}

void SetGlobals(uint8_t* base, Arena& arena) {
  StructBuilder ghm(base, arena), ghsh(base, arena), ghvh(base, arena), wtde(base, arena);
  StructBuilder off(base, arena);
  off.Add(QbKey("on"), kTypeInteger, 0);
  for (const Filter& f : kFilters) {
    const uint32_t color = ColorStruct(base, arena, f.color), bloom = BloomStruct(base, arena, f.bloom),
                   vignette = VignetteStruct(base, arena, f.vignette), grain = GrainStruct(base, arena, f.grain);
    const auto add = [&](StructBuilder& game, uint32_t its_grain) {
      StructBuilder s(base, arena);
      s.Add(QbKey("color"), kTypeStruct, color);
      s.Add(QbKey("bloom"), kTypeStruct, bloom);
      s.Add(QbKey("vignette"), kTypeStruct, vignette);
      s.Add(QbKey("grain"), kTypeStruct, its_grain);
      game.Add(f.key, kTypeStruct, s.address());
    };
    add(f.game == "ghm" ? ghm : f.game == "ghsh" ? ghsh : ghvh, grain);
    if (f.game == "ghm") add(wtde, off.address());
  }
  StructBuilder games(base, arena);
  games.Add(QbKey("ghm"), kTypeStruct, ghm.address());
  games.Add(QbKey("ghsh"), kTypeStruct, ghsh.address());
  games.Add(QbKey("ghvh"), kTypeStruct, ghvh.address());
  games.Add(QbKey("wtde"), kTypeStruct, wtde.address());
  // The game's own, back at a filter's end.
  const uint32_t bloom = GameEffect(base, "Bloom__simplified_"), grain = GameEffect(base, "Noise_Lite");
  StructBuilder none(base, arena);
  none.Add(QbKey("color"), kTypeStruct, ColorStruct(base, arena, {1, 1, 1, 1, {1, 0, 0, 0, 1, 0, 0, 0, 1}}));
  none.Add(QbKey("bloom"), kTypeStruct, bloom);
  none.Add(QbKey("vignette"), kTypeStruct, off.address());
  none.Add(QbKey("grain"), kTypeStruct, grain);
  const bool ready = bloom && grain && !arena.failed();
  bool ok = SetGlobal(base, arena, QbKey("imported_screen_filters"), kTypeStruct, games.address());
  ok = SetGlobal(base, arena, QbKey("imported_screen_filter_none"), kTypeStruct, none.address()) && ok;
  ok = SetGlobal(base, arena, QbKey("imported_screen_filter_look"), kTypeName, QbKey("none")) && ok;
  ok = SetGlobal(base, arena, QbKey("imported_screen_filter_now"), kTypeName, QbKey("none")) && ok;
  ok = SetGlobal(base, arena, QbKey("ghwor_song_filters"), kTypeInteger,
                 ready && GetSettings().fx_song_filters.Get() ? 1 : 0) && ok;
  if (!GlobalNode(base, QbKey("imported_venue_colors"))) {
    ok = SetGlobal(base, arena, QbKey("imported_venue_colors"), kTypeStruct, StructBuilder(base, arena).address()) && ok;
    ok = SetGlobal(base, arena, QbKey("imported_color_applied"), kTypeInteger, 0) && ok;
  }
  if (!GlobalNode(base, QbKey("imported_venue_no_tone_map"))) {
    ok = SetGlobal(base, arena, QbKey("imported_venue_no_tone_map"), kTypeStruct, StructBuilder(base, arena).address()) &&
         ok;
  }
  if (!ok || !ready) REXLOG_WARN("[song filters] their globals not made: the songs' screen filters not shown");
}

void OnFrameHandedOver() {
  uint8_t* base = GuestBase();
  if (!base) return;
  // Looked for each time: a global's node is not kept from the start to a song.
  const uint32_t look_node = GlobalNode(base, QbKey("imported_screen_filter_look")),
                 now_node = GlobalNode(base, QbKey("imported_screen_filter_now")),
                 switch_node = GlobalNode(base, QbKey("ghwor_song_filters"));
  if (!look_node || !now_node || !switch_node) return;
  const uint32_t now = L32(base, now_node + 12), look = L32(base, look_node + 12);
  const auto its = [&](const Filter& f) {
    return f.key == now && (QbKey(f.game) == look || (f.game == "ghm" && look == QbKey("wtde")));
  };
  g_handed.store(now != QbKey("none") && L32(base, switch_node + 12) != 0 && std::ranges::any_of(kFilters, its),
                 std::memory_order_relaxed);
}

void OnFrameTaken() {
  static bool limited = false;  // only the render thread
  const bool on = g_handed.load(std::memory_order_relaxed);
  if (on == limited) return;
  limited = on;
  native_x_renderer::SetBouncedLightLimit(on ? kBouncedLight : kNoLimit);
}

void ApplySwitch() {
  uint8_t* base = GuestBase();
  const uint32_t node = base ? GlobalNode(base, QbKey("ghwor_song_filters")) : 0;
  if (!node) return;
  S32(base, node + 12, GetSettings().fx_song_filters.Get() ? 1 : 0);
  if (ingame_menu::SongPaused()) ingame_menu::RequestAction(4);
}

}  // namespace ghwor::song_filters
