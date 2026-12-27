// ghwor - how the lyrics look, a singer's and those on screen (src/lyrics.cpp): their font (ghwor_lyrics_font), the
// color they fill in with (ghwor_lyrics_color) and a border or a background (ghwor_lyrics_outline); a change is seen at
// once, the lines on screen made again in place. docs/technical/lyrics.md, local_docs/237.
//
// The font: the game makes each word's text with the global vocal_lyric_font and places the next one after the width it
// measured, so another of its fonts fits as it is. The four have the same letters, accents included. What changes is
// their size and where in the line the letters stand, both read from the fonts' files (hooks/lyrics.toml).
//
// The color: a line is made twice, one over the other, and the upper one is uncovered as it is sung. Its color is a
// script global, the same blue in the three kinds of phrase; in a singer's scrolling view a word sung takes another
// global's yellow. The globals' values are changed.
//
// The border and the background: the game's texts have a shadow, a second copy of the text behind the first, and no
// more. With one of the two the shadow gets a color no text of the game has (kBorderMark, kBoxMark), and where the game
// writes its letters' quads (sub_8265B870) ours go in the same batch: the shadow eight times around its place, or a
// box with round corners as wide as the line. Nothing more is made or drawn apart.

#include "lyrics.h"

#include "guest_call.h"
#include "guest_qb.h"
#include "settings.h"

#include <rex/logging/log_category.h>
#include <rex/ppc/context.h>
#include <rex/ppc/hook.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <string>
#include <vector>

REX_IMPORT(__imp__sub_823CC0B0, FindElement, uint32_t(uint32_t, uint32_t));  // the manager, an id: the element
REX_IMPORT(__imp__sub_823D3CC0, SetElementPos, uint32_t(uint32_t, float, float, uint32_t));
REX_IMPORT(__imp__sub_823D3E48, SetElementSize, uint32_t(uint32_t, float, float, uint32_t));
REX_IMPORT(__imp__sub_823D41C8, SetElementScale, uint32_t(uint32_t, float, float, uint32_t, uint32_t));
REX_IMPORT(__imp__sub_823D4430, SetElementColor, uint32_t(uint32_t, uint64_t, uint32_t));
REX_IMPORT(__imp__sub_823D65B0, UpdateElement, uint32_t(uint32_t));
REX_IMPORT(__imp__sub_824DD3B8, SetTextFont, uint32_t(uint32_t, uint32_t));
REX_IMPORT(__imp__sub_824DE9A8, SetText, uint32_t(uint32_t, uint32_t));
REX_IMPORT(__imp__sub_824DDEE0, SetTextShadow, uint32_t(uint32_t, uint32_t));
REX_IMPORT(__imp__sub_824DD648, SetTextShadowPlace, uint32_t(uint32_t, float, float));
REX_IMPORT(__imp__sub_824DD660, SetTextShadowColor, uint32_t(uint32_t, uint64_t));
REX_IMPORT(__imp__sub_8265B870, WriteTextQuads, uint32_t(uint32_t));  // a text ready to draw: its letters into the batch
REX_IMPORT(__imp__sub_8265B540, DrawTextBatch, uint32_t(uint32_t));
REX_IMPORT(__imp__sub_824D7EC0, WideTextVertices, uint32_t(uint32_t, uint32_t));

namespace {

using guest_qb::L32;
using guest_qb::S32;

float LoadF(const uint8_t* base, uint32_t a) { return std::bit_cast<float>(L32(base, a)); }
void StoreF(uint8_t* base, uint32_t a, float f) { S32(base, a, std::bit_cast<uint32_t>(f)); }

// --- What is chosen.

// The game's text fonts (ui_shared.pak, loaded all the time). `scale` brings a font's capitals to the height of the
// lyrics' own (45 in its units; 41, 44 and 60 in the others) and `drop` its letters to the same line, in the lyrics'
// font's units: the line's height less the space under the letters (`letter_line`), 60 there and 56, 71 and 79.
struct Font {
  const char* name;
  const char* asset;
  char16_t lacks;  // the one letter of the lyrics' font it does not have: a word with it keeps that font
  float letter_line;
  float scale;
  float drop;
};
constexpr float kCapitals = 45, kLetterLine = 60;
constexpr Font FontOf(const char* name, const char* asset, char16_t lacks, float capitals, float letter_line) {
  const float scale = kCapitals / capitals;
  return {name, asset, lacks, letter_line, scale, kLetterLine - letter_line * scale};
}
constexpr std::array<Font, 4> kFonts = {
    FontOf("original", "fontgrid_lyric_a1", 0, kCapitals, kLetterLine),
    FontOf("clean", "fontgrid_text_a1", u'\u00A6', 41, 56),
    FontOf("slanted", "fontgrid_text_a3", u'\u00D3', 44, 71),
    FontOf("titles", "fontgrid_title_a1", u'$', 60, 79),
};

struct Color {
  const char* name;
  uint32_t rgb;  // the first is the game's own, whatever is here
};
constexpr std::array<Color, 8> kColors = {{{"original", 0},
                                           {"light_blue", 0x28C8FF},
                                           {"green", 0x32DC3C},
                                           {"yellow", 0xFFD600},
                                           {"orange", 0xFF8C00},
                                           {"red", 0xFF3232},
                                           {"pink", 0xFF5AC8},
                                           {"purple", 0xA050FF}}};

enum Outline { kShadow, kBorder, kBackground };
constexpr std::array<const char*, 3> kOutlines = {"original", "border", "background"};

std::atomic<const Font*> g_font{&kFonts[0]};
std::atomic<const Color*> g_color{&kColors[0]};
std::atomic<Outline> g_outline{kShadow};
std::atomic<bool> g_color_due{false};  // the globals' colors to write
std::atomic<bool> g_words_due{false};  // the lines on screen to make again

// --- The shadow's marks (its color, RGBA) and the boxes.

constexpr uint32_t kGameShadow = 0x000000FF;
constexpr uint32_t kBorderMark = 0x010001FF;
constexpr uint32_t kBoxMark = 0x010002C0, kBoxMarkMask = 0xFF00FF00;  // its second byte: the box; its last: how dark

// The boxes' widths, in the units of the lyrics' own font: a number a line, used again long after its line has gone.
std::array<std::atomic<float>, 256> g_boxes;
uint32_t g_last_box = 0;  // the main thread's

uint32_t NewBox() {
  g_last_box = g_last_box % 255 + 1;
  g_boxes[g_last_box].store(0, std::memory_order_relaxed);
  return g_last_box;
}
uint32_t BoxColor(uint32_t box) { return kBoxMark | box << 16; }

// --- The words as they are made (the main thread).

const Font* g_word_font = &kFonts[0];  // the word's, from its font's hook to its place's
uint32_t g_line_box = 0;               // the line's box, from its first word to its end

const Font* FontFor(const uint8_t* base, uint32_t text, const Font* font) {
  if (!font->lacks || !text) return font;
  for (uint32_t at = text, left = 128; left; at += 2, --left) {
    const char16_t c = char16_t(base[at] << 8 | base[at + 1]);
    if (c == font->lacks) return &kFonts[0];
    if (!c) break;
  }
  return font;
}

uint32_t KeyOf(const Font& font) {
  static const std::array<uint32_t, kFonts.size()> keys = [] {
    std::array<uint32_t, kFonts.size()> k{};
    for (size_t i = 0; i < kFonts.size(); ++i) k[i] = guest_qb::QbKey(kFonts[i].asset);
    return k;
  }();
  return keys[size_t(&font - kFonts.data())];
}

// --- The fill's color.

// The script globals of vocals_highway.qb by their keys (their names are not known), an array of four integers each:
// the fill of a phrase, of Star Power's and of the third kind, with the lyrics' object's copy; and the word sung in the
// scrolling view.
struct FillGlobal {
  uint32_t key;
  uint32_t field;  // in the lyrics' object, read from the global when a song starts
  std::array<uint32_t, 4> own{};
  bool read = false;
};
std::array<FillGlobal, 4> g_fills = {{{0xF244E8B2, 228}, {0xE890EDC7, 236}, {0xEBCE9D19, 244}, {0xD657D1CF, 0}}};

uint32_t FillRgba(const FillGlobal& fill) {
  const Color* color = g_color.load(std::memory_order_relaxed);
  if (color != &kColors[0]) return color->rgb << 8 | 0xFF;
  return fill.own[0] << 24 | (fill.own[1] & 0xFF) << 16 | (fill.own[2] & 0xFF) << 8 | (fill.own[3] & 0xFF);
}

// False while the game's scripts are not loaded.
bool WriteFillGlobals(uint8_t* base) {
  for (FillGlobal& fill : g_fills) {
    const uint32_t node = guest_qb::GlobalNode(base, fill.key);
    if (!node) return false;
    if (base[node + 2] != guest_qb::kTypeArray) continue;
    const uint32_t array = L32(base, node + 12);
    if (!array || L32(base, array + 4) != 4) continue;
    const uint32_t values = L32(base, array + 8);
    if (!fill.read) {
      for (uint32_t i = 0; i < 4; ++i) fill.own[i] = L32(base, values + 4 * i);
      fill.read = true;
    }
    const uint32_t rgba = FillRgba(fill);
    for (uint32_t i = 0; i < 4; ++i) S32(base, values + 4 * i, rgba >> (24 - 8 * i) & 0xFF);
  }
  return true;
}

// --- The lines on screen, made again in place.

// The lyrics' objects of the song (sub_821C5170 makes one, sub_821C5028 takes it down), and their tables: the static
// view, also the one of the lyrics on screen, and the scrolling one.
std::vector<uint32_t> g_objects;
constexpr uint32_t kStaticView = 0x82004CD0, kScrollingView = 0x82004C30;

constexpr uint32_t kElementManager = 0x829A8854;  // a pointer
constexpr uint32_t kLyricsContainer = 0x2ED62F02;
// An element's fields: its flags, parent, first child, next one, its place now and where it goes, its scale, its size,
// its name; a text's font and letters.
constexpr uint32_t kParent = 92, kChild = 104, kNext = 116, kX = 172, kY = 176, kScaleX = 196, kScaleY = 200, kToX = 252,
                   kToY = 256, kWidth = 488, kLocalName = 524, kTextFont = 576, kLetters = 588;

void StyleWord(ghwor::GuestCall& call, uint32_t word, bool shown, uint32_t color) {
  const float place = color == kGameShadow ? 1.0f : 0.0f;
  call(SetTextShadow, word, uint32_t(shown));
  call(SetTextShadowPlace, word, place, place);
  call(SetTextShadowColor, word, uint64_t(color));
}

// A word with the font chosen now. The height its letters move by, its scale counted, is given back.
float Refont(ghwor::GuestCall& call, const uint8_t* base, uint32_t word) {
  const uint32_t key = L32(base, word + kTextFont);
  const Font* was = &kFonts[0];
  for (const Font& f : kFonts) {
    if (KeyOf(f) == key) was = &f;
  }
  const uint32_t letters = L32(base, word + kLetters);
  const Font* font = FontFor(base, letters, g_font.load(std::memory_order_relaxed));
  if (font == was || !letters) return 0;
  const float x = LoadF(base, word + kScaleX) / was->scale, y = LoadF(base, word + kScaleY) / was->scale;
  call(SetTextFont, word, KeyOf(*font));
  call(SetElementScale, word, x * font->scale, y * font->scale, 0u, 1u);
  call(SetElementSize, word, 0.0f, 0.0f, 0u);  // a text's size only grows with its letters
  call(SetText, word, letters);
  return (font->drop - was->drop) * y;
}

// A line's words' edges, before and after.
struct Edges {
  std::vector<float> was{0}, now{0};
  float Moved(float x) const {
    for (size_t i = 1; i < was.size(); ++i) {
      if (x > was[i] && i + 1 < was.size()) continue;
      const float w = was[i] - was[i - 1];
      return w > 0 ? now[i - 1] + (x - was[i - 1]) * (now[i] - now[i - 1]) / w : now[i - 1];
    }
    return x;
  }
};

Edges RestyleLine(ghwor::GuestCall& call, const uint8_t* base, uint32_t line, bool under, uint32_t fill) {
  Edges edges;
  const Outline outline = g_outline.load(std::memory_order_relaxed);
  uint32_t box = 0;
  float unit = 0;
  for (uint32_t word = L32(base, line + kChild); word; word = L32(base, word + kNext)) {
    const bool first = edges.was.size() == 1;
    edges.was.push_back(edges.was.back() + LoadF(base, word + kWidth) * LoadF(base, word + kScaleX));
    const float down = Refont(call, base, word);
    if (first && under && outline == kBackground) box = NewBox();
    if (outline == kShadow) StyleWord(call, word, true, kGameShadow);
    if (outline == kBorder) StyleWord(call, word, under, kBorderMark);
    if (outline == kBackground) StyleWord(call, word, under && first, BoxColor(box));
    if (!under) call(SetElementColor, word, uint64_t(fill), 1u);
    call(SetElementPos, word, edges.now.back(), LoadF(base, word + kY) + down, 1u);
    call(UpdateElement, word);
    const float scale = LoadF(base, word + kScaleX);
    edges.now.push_back(edges.now.back() + LoadF(base, word + kWidth) * scale);
    if (first) {
      for (const Font& f : kFonts) {
        if (KeyOf(f) == L32(base, word + kTextFont)) unit = scale / f.scale;
      }
    }
  }
  if (box && unit > 0) g_boxes[box].store(edges.now.back() / unit, std::memory_order_relaxed);
  return edges;
}

// An element moved along x, where it is and where it goes.
template <typename Map>
void MoveX(ghwor::GuestCall& call, const uint8_t* base, uint32_t element, Map map) {
  const float x = LoadF(base, element + kX), y = LoadF(base, element + kY);
  const float to_x = LoadF(base, element + kToX), to_y = LoadF(base, element + kToY);
  call(SetElementPos, element, map(x), y, 1u);
  if (to_x != x || to_y != y) call(SetElementPos, element, map(to_x), to_y, 0u);
}

// The static view's two lines, the one sung (+2276, the window that uncovers its fill +2280) and the next one (+2284,
// +2288): each centered, its words one after another, the fill's right edge the window's place.
void RestyleStatic(ghwor::GuestCall& call, uint8_t* base, uint32_t lyrics) {
  const uint32_t manager = L32(base, kElementManager);
  if (!manager) return;
  for (const auto& [line_id, window_id] : {std::pair{2276u, 2280u}, std::pair{2284u, 2288u}}) {
    const uint32_t line = call(FindElement, manager, L32(base, lyrics + line_id));
    if (!line) continue;
    const Edges under = RestyleLine(call, base, line, true, 0);
    const uint32_t window = call(FindElement, manager, L32(base, lyrics + window_id));
    uint32_t over = window ? L32(base, window + kChild) : 0;
    while (over && L32(base, over + kLocalName) != kLyricsContainer) over = L32(base, over + kNext);
    if (over) {
      const Edges edges = RestyleLine(call, base, over, false, L32(base, lyrics + 228));
      MoveX(call, base, window, [&](float x) { return edges.Moved(x); });
      MoveX(call, base, over, [&](float x) { return -edges.Moved(-x); });
    }
    const float half = (under.was.back() - under.now.back()) / 2;
    if (const uint32_t whole = L32(base, line + kParent); whole && half != 0) {
      MoveX(call, base, whole, [&](float x) { return x + half; });
    }
  }
}

// The scrolling view's words (the object's list: +8 the width, +12 the height, +20 the text, +48 = 3 a word, +56 in
// use), each at its time's place. The game gives them their color every frame.
void RestyleScrolling(ghwor::GuestCall& call, uint8_t* base, uint32_t lyrics) {
  const Outline outline = g_outline.load(std::memory_order_relaxed);
  for (uint32_t at = L32(base, lyrics + 16), end = L32(base, lyrics + 20); at && at < end; at += 4) {
    const uint32_t entry = L32(base, at);
    const uint32_t word = entry && base[entry + 56] && L32(base, entry + 48) == 3 ? L32(base, entry + 20) : 0;
    if (!word) continue;
    const float down = Refont(call, base, word);
    StyleWord(call, word, outline == kBorder, outline == kBorder ? kBorderMark : kGameShadow);
    call(SetElementPos, word, LoadF(base, word + kX), LoadF(base, word + kY) + down, 1u);
    call(UpdateElement, word);
    StoreF(base, entry + 8, LoadF(base, word + kWidth) * LoadF(base, word + kScaleX));
    StoreF(base, entry + 12, LoadF(base, entry + 12) + down);
  }
}

// --- The drawing.

// The texts' batch: how many vertices, where they go, four a quad (x, y, z, 1, a color, u, v: 28 bytes, or 36 with two
// more). The place on the 1280x720 screen goes through the camera's place and scale, as sub_8265B870 does it.
constexpr uint32_t kBatchCount = 0x82B545C4, kBatchAt = 0x82B545C8, kBatchStart = 0x82B4B5C0, kBatchMax = 1024;
constexpr uint32_t kCameraX = 0x82A71BAC, kCameraY = 0x82A71BB0, kCameraScaleX = 0x82861624, kCameraScaleY = 0x82861628,
                   kCameraScale = 0x82864ED8;
// A text ready to draw: its z, font, scale, place, the point it turns about, color (RGBA) and "a shadow".
constexpr uint32_t kDrawZ = 40, kDrawFont = 76, kDrawScaleX = 96, kDrawScaleY = 100, kDrawX = 88, kDrawY = 92,
                   kDrawCenterX = 104, kDrawCenterY = 108, kDrawColor = 116, kDrawShadow = 122;

thread_local bool g_drawing = false;

// The border's width and the box about its letters, in the lyrics' font's units: its capitals are 45 high, 15 to 60.
constexpr float kBorderWidth = 3.6f;
constexpr float kBoxAbove = 56, kBoxBelow = 14, kBoxSide = 16, kBoxRound = 14;

// A drawn text's size in the units of the lyrics' font; its font known by its metrics (+4 the space under the letters,
// +16 the line's height).
struct Drawn {
  float x, y;         // a unit's, on the screen
  float letter_line;  // the letters' line under the text's top, on the screen
};
Drawn DrawnSize(const uint8_t* base, uint32_t text) {
  const uint32_t font = L32(base, text + kDrawFont);
  const float line = LoadF(base, font + 16) - LoadF(base, font + 4);
  const Font* best = &kFonts[0];
  for (const Font& f : kFonts) {
    if (std::abs(f.letter_line - line) < std::abs(best->letter_line - line)) best = &f;
  }
  const float scale_y = LoadF(base, text + kDrawScaleY);
  return {LoadF(base, text + kDrawScaleX) / best->scale, scale_y / best->scale, line * scale_y};
}

void DrawBorder(ghwor::GuestCall& call, uint8_t* base, uint32_t text) {
  const float x = LoadF(base, text + kDrawX), y = LoadF(base, text + kDrawY);
  const Drawn drawn = DrawnSize(base, text);
  constexpr float kDiagonal = 0.7071f;
  constexpr float kAround[8][2] = {{1, 0}, {kDiagonal, kDiagonal}, {0, 1}, {-kDiagonal, kDiagonal},
                                   {-1, 0}, {-kDiagonal, -kDiagonal}, {0, -1}, {kDiagonal, -kDiagonal}};
  for (const auto& [dx, dy] : kAround) {
    StoreF(base, text + kDrawX, x + dx * kBorderWidth * drawn.x);
    StoreF(base, text + kDrawY, y + dy * kBorderWidth * drawn.y);
    call(WriteTextQuads, text);
  }
  StoreF(base, text + kDrawX, x);
  StoreF(base, text + kDrawY, y);
}

void DrawBox(ghwor::GuestCall& call, uint8_t* base, uint32_t text, float units) {
  if (units <= 0) return;
  const uint32_t font = L32(base, text + kDrawFont);
  // A point inside a letter, solid in the four fonts: the middle of the "I" (its number in the font's table of
  // characters, 36 bytes a letter, its corners first).
  const uint32_t at = font + ('I' + 12) * 2;
  const uint32_t letter = L32(base, font + 20) + (uint32_t(base[at]) << 8 | base[at + 1]) * 36;
  const float u = (LoadF(base, letter) + LoadF(base, letter + 8)) / 2;
  const float v = (LoadF(base, letter + 4) + LoadF(base, letter + 12)) / 2;

  const Drawn drawn = DrawnSize(base, text);
  const float left = -kBoxSide * drawn.x, right = (units + kBoxSide) * drawn.x;
  const float top = drawn.letter_line - kBoxAbove * drawn.y, bottom = drawn.letter_line + kBoxBelow * drawn.y;
  const float place_x = LoadF(base, text + kDrawX) - LoadF(base, text + kDrawCenterX) - LoadF(base, kCameraX);
  const float place_y = LoadF(base, text + kDrawY) - LoadF(base, text + kDrawCenterY) - LoadF(base, kCameraY);
  const float scale = LoadF(base, kCameraScale);
  const float scale_x = LoadF(base, kCameraScaleX) * scale, scale_y = LoadF(base, kCameraScaleY) * scale;
  const float z = LoadF(base, text + kDrawZ);
  const uint32_t color = (L32(base, text + kDrawColor) & 0xFF) << 24;
  const bool wide = (call(WideTextVertices, text, 0u) & 0xFF) != 0;
  const uint32_t stride = wide ? 36 : 28;

  // From the top down, the box's side goes out along a corner's quarter of a circle and back in along the other's.
  constexpr int kSteps = 6;
  std::array<std::array<float, 2>, 2 * (kSteps + 1)> rows;  // how far in, the height
  for (int i = 0; i <= kSteps; ++i) {
    const float turn = float(i) / kSteps * 1.5707963f;
    const float in = kBoxRound * (1 - std::sin(turn)), down = kBoxRound * (1 - std::cos(turn));
    rows[size_t(i)] = {in * drawn.x, top + down * drawn.y};
    rows[rows.size() - 1 - size_t(i)] = {in * drawn.x, bottom - down * drawn.y};
  }
  for (size_t i = 0; i + 1 < rows.size(); ++i) {
    const auto& [in0, y0] = rows[i];
    const auto& [in1, y1] = rows[i + 1];
    const float corners[4][2] = {{left + in0, y0}, {left + in1, y1}, {right - in1, y1}, {right - in0, y0}};
    uint32_t count = L32(base, kBatchCount);
    uint32_t vertex = L32(base, kBatchAt) + count * stride;
    for (const auto& [x, y] : corners) {
      StoreF(base, vertex, (x + place_x) * scale_x);
      StoreF(base, vertex + 4, (y + place_y) * scale_y);
      StoreF(base, vertex + 8, z);
      StoreF(base, vertex + 12, 1);
      S32(base, vertex + 16, color);
      StoreF(base, vertex + 20, u);
      StoreF(base, vertex + 24, v);
      if (wide) S32(base, vertex + 28, 0), S32(base, vertex + 32, 0);
      vertex += stride;
    }
    count += 4;
    S32(base, kBatchCount, count);
    if (count >= kBatchMax) {
      call(DrawTextBatch, text);
      S32(base, kBatchAt, kBatchStart);
    }
  }
}

template <typename T, size_t N>
const T* Named(const std::array<T, N>& all, const std::string& name) {
  for (const T& one : all) {
    if (name == one.name) return &one;
  }
  return &all[0];
}

}  // namespace

namespace ghwor::lyrics {

void LookChanged() {
  const Settings& s = GetSettings();
  const Font* font = Named(kFonts, s.lyrics_font.Get());
  const Color* color = Named(kColors, s.lyrics_color.Get());
  const auto named = std::find(kOutlines.begin(), kOutlines.end(), s.lyrics_outline.Get());
  const Outline outline = named == kOutlines.end() ? kShadow : Outline(named - kOutlines.begin());
  const bool recolored = g_color.exchange(color) != color;
  const bool restyled = (g_font.exchange(font) != font) | (g_outline.exchange(outline) != outline);
  if (!recolored && !restyled) return;
  REXLOG_INFO("[lyrics] font: {}, fill: {}, outline: {}", font->name, color->name, kOutlines[outline]);
  if (recolored) g_color_due.store(true, std::memory_order_release);
  g_words_due.store(true, std::memory_order_release);
}

void OnMainFrame(PPCRegister& r1) {
  if (!g_words_due.load(std::memory_order_acquire) && !g_color_due.load(std::memory_order_acquire)) return;
  uint8_t* base = guest_qb::GuestBase();
  if (!base) return;
  if (g_color_due.exchange(false) && !WriteFillGlobals(base)) {
    g_color_due.store(true);
    return;  // before the game's scripts are loaded: the next frame
  }
  if (!g_words_due.exchange(false) || g_objects.empty()) return;
  GuestCall call(r1);
  if (!call) return;
  for (const uint32_t lyrics : g_objects) {
    for (const FillGlobal& fill : g_fills) {
      if (fill.field && fill.read) S32(base, lyrics + fill.field, FillRgba(fill));
    }
    const uint32_t view = L32(base, lyrics);
    if (view == kStaticView) RestyleStatic(call, base, lyrics);
    if (view == kScrollingView) RestyleScrolling(call, base, lyrics);
  }
}

}  // namespace ghwor::lyrics

// [[midasm_hook]] 0x821C5170 and 0x821C5028 (a song's lyrics made and taken down; r3 = them).
void GHWoRLyricsMadeHook(PPCRegister& r3) { g_objects.push_back(r3.u32); }
void GHWoRLyricsGoneHook(PPCRegister& r3) { std::erase(g_objects, r3.u32); }

// [[midasm_hook]] 0x821BDB04, 0x821BDEF4, 0x821C2FF8 (a word's text about to take its font: r4 = its name, `text` = the
// word, UTF-16).
void GHWoRLyricsFontHook(PPCRegister& r4, PPCRegister& text) {
  const Font* font = g_font.load(std::memory_order_relaxed);
  const uint8_t* base = guest_qb::GuestBase();
  g_word_font = base ? FontFor(base, text.u32, font) : &kFonts[0];
  if (g_word_font != &kFonts[0]) r4.u64 = KeyOf(*g_word_font);
}

// [[midasm_hook]] 0x821BDB40, 0x821BDF44, 0x821C3054 (its scale: f1, f2).
void GHWoRLyricsFontScaleHook(PPCRegister& f1, PPCRegister& f2) {
  f1.f64 *= g_word_font->scale;
  f2.f64 *= g_word_font->scale;
}

// [[midasm_hook]] 0x821C303C (its place in its line: f2 = its top; r22 = the pair that scales it, y at +8).
void GHWoRLyricsFontPlaceHook(PPCRegister& f2, PPCRegister& r22) {
  const uint8_t* base = guest_qb::GuestBase();
  if (base && r22.u32) f2.f64 += g_word_font->drop * LoadF(base, r22.u32 + 8);
}

// [[midasm_hook]] 0x821BEC44 (the place of the word sub_821BDD48 just made, in the scrolling view: f9 = its top; r31 =
// the lyrics, whose field +160 is the pair that scales them).
void GHWoRLyricsFontScrollHook(PPCRegister& f9, PPCRegister& r31) {
  const uint8_t* base = guest_qb::GuestBase();
  const uint32_t pair = base && r31.u32 ? L32(base, r31.u32 + 160) : 0;
  if (pair) f9.f64 += g_word_font->drop * LoadF(base, pair + 8);
}

// [[midasm_hook]] 0x821C2FB8 (a word of a line: r4 = "has a shadow", r21 = 1 the line under, 0 the fill over it; r27 = the
// word's number). The border goes around the words under and the box behind their first one: the fill covers its own
// letters only.
void GHWoRLyricsShadowHook(PPCRegister& r4, PPCRegister& r21, PPCRegister& r27) {
  const Outline outline = g_outline.load(std::memory_order_relaxed);
  if (outline == kShadow) return;
  const bool under = (r21.u32 & 0xFF) != 0, first = r27.u32 == 0;
  g_line_box = outline == kBackground && under ? (first ? NewBox() : g_line_box) : 0;
  r4.u64 = under && (outline == kBorder || first) ? 1 : 0;
}

// [[midasm_hook]] 0x821C2FC8 (the shadow's place: f1, f2).
void GHWoRLyricsShadowPlaceHook(PPCRegister& f1, PPCRegister& f2) {
  if (g_outline.load(std::memory_order_relaxed) == kShadow) return;
  f1.f64 = 0;
  f2.f64 = 0;
}

// [[midasm_hook]] 0x821C2FD4 (the shadow's color: r4, RGBA in its low half).
void GHWoRLyricsShadowColorHook(PPCRegister& r4) {
  const Outline outline = g_outline.load(std::memory_order_relaxed);
  if (outline == kBorder) r4.u64 = kBorderMark;
  if (outline == kBackground) r4.u64 = BoxColor(g_line_box);
}

// [[midasm_hook]] 0x821C30CC (the line made: f30 = its width; r22 = the pair that scales it, x at +4).
void GHWoRLyricsLineHook(PPCRegister& f30, PPCRegister& r22) {
  if (!g_line_box) return;
  const uint8_t* base = guest_qb::GuestBase();
  const float unit = base && r22.u32 ? LoadF(base, r22.u32 + 4) : 0;
  if (unit > 0) g_boxes[g_line_box].store(float(f30.f64) / unit, std::memory_order_relaxed);
  g_line_box = 0;
}

// [[midasm_hook]] 0x821BDF90 (a word of the scrolling view made: r31 = its text).
void GHWoRLyricsScrollWordHook(PPCRegister& r1, PPCRegister& r31) {
  if (g_outline.load(std::memory_order_relaxed) != kBorder) return;
  ghwor::GuestCall call(r1);
  if (call) StyleWord(call, r31.u32, true, kBorderMark);
}

// [[midasm_hook]] 0x8265B870 (the entry; r3 = a text ready to draw): true = its letters are not written.
bool GHWoRLyricsDrawHook(PPCRegister& r1, PPCRegister& r3) {
  if (g_drawing) return false;
  uint8_t* base = guest_qb::GuestBase();
  const uint32_t text = r3.u32;
  if (!base || !base[text + kDrawShadow]) return false;
  const uint32_t color = L32(base, text + kDrawColor);
  const bool border = (color | 0xFF) == kBorderMark, box = (color & kBoxMarkMask) == (kBoxMark & kBoxMarkMask);
  if (!border && !box) return false;
  if (!(color & 0xFF)) return true;
  ghwor::GuestCall call(r1);
  if (!call) return false;
  if (border) {
    g_drawing = true;
    DrawBorder(call, base, text);
    g_drawing = false;
  } else {
    DrawBox(call, base, text, g_boxes[color >> 16 & 0xFF].load(std::memory_order_relaxed));
  }
  return true;
}
