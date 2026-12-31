// ghwor - the song title's look by game (song_title_look.h): which paks are there, and what the scripts did, logged.

#include "song_title_look.h"

#include "guest_call.h"
#include "guest_qb.h"
#include "settings.h"

#include <rex/filesystem/file_system.h>
#include <rex/kernel/thread_state.h>
#include <rex/kernel/title_runtime.h>
#include <rex/logging/log_category.h>
#include <rex/ppc/context.h>
#include <rex/ppc/hook.h>

#include <array>
#include <bitset>
#include <cstdio>
#include <string>

// The game's font by its name's key, 0 when no loaded pak holds one (the text elements' lookup).
REX_IMPORT(__imp__sub_82521360, FindFont, uint32_t(uint32_t));

namespace {

using namespace guest_qb;

// The global at `name` when it is of `type`; null otherwise.
uint32_t Node(const uint8_t* base, const char* name, uint8_t type) {
  const uint32_t node = GlobalNode(base, QbKey(name));
  return node && base[node + 2] == type ? node : 0;
}

const song_title_look::Look* LookOf(uint32_t key) {
  for (const auto& look : song_title_look::kLooks) {
    if (QbKey(look.id) == key) return &look;
  }
  return nullptr;
}

// The characters each look's title and artist fonts have, read from its pak as it is on disk.
struct Glyphs {
  std::bitset<0x10000> title, artist;
  bool read = false;
};
std::array<Glyphs, song_title_look::kLooks.size()> g_glyphs;

// A font's table: 65,536 big-endian u16 at 0x18, the glyph of each character (0: none, or the glyph0 one).
bool ReadCharacters(const std::string& pak, const std::string& font, std::bitset<0x10000>& out) {
  const auto* bytes = reinterpret_cast<const uint8_t*>(pak.data());
  const auto word = [bytes](size_t at) {
    return uint32_t(bytes[at]) << 24 | uint32_t(bytes[at + 1]) << 16 | uint32_t(bytes[at + 2]) << 8 | bytes[at + 3];
  };
  // 32-byte entries: the data's offset from the entry at +4, the name's key at +20.
  for (size_t at = 0; at + 32 <= pak.size() && word(at) != QbKey(".last"); at += 32) {
    if (word(at + 20) != QbKey(font)) continue;
    const size_t table = at + word(at + 4) + 0x18;
    if (table + 2 * out.size() > pak.size()) return false;
    for (size_t c = 0; c < out.size(); ++c) out[c] = bytes[table + 2 * c] || bytes[table + 2 * c + 1];
    return true;
  }
  return false;
}

// UTF-8 bytes, one a unit, into characters; a byte that starts no whole sequence is its own (Latin-1) character, and
// one past U+FFFF becomes U+FFFD, which no look's font has.
std::u16string FromUtf8(const std::u16string& bytes) {
  std::u16string out;
  for (size_t i = 0; i < bytes.size();) {
    const uint32_t lead = bytes[i];
    const size_t more = lead >= 0xC2 && lead <= 0xDF ? 1 : lead >= 0xE0 && lead <= 0xEF ? 2
                        : lead >= 0xF0 && lead <= 0xF4 ? 3 : 0;
    uint32_t c = more ? lead & (0x3F >> more) : lead;
    size_t n = 0;
    for (; n < more && i + 1 + n < bytes.size() && (bytes[i + 1 + n] & 0xFFC0) == 0x80; ++n) {
      c = c << 6 | (bytes[i + 1 + n] & 0x3F);
    }
    if (n < more) c = lead;
    out.push_back(c > 0xFFFF ? char16_t(0xFFFD) : char16_t(c));
    i += n < more ? 1 : 1 + more;
  }
  return out;
}

// The text of a string global (wide or not); false when the global holds something else. The scripts' FormatText
// leaves UTF-8 (seen in game: an "o" with diaeresis as C3 B6), in either kind of string; a wide string with any unit
// past a byte is characters already.
bool TextOf(const uint8_t* base, const char* name, std::u16string& out) {
  const uint32_t wide = Node(base, name, kTypeWideString);
  const uint32_t node = wide ? wide : Node(base, name, kTypeString);
  if (!node) return false;
  uint32_t at = L32(base, node + 12);
  if (!at) return false;
  std::u16string units;
  bool bytes = true;
  for (int i = 0; i < 512; ++i) {
    const char16_t c = wide ? char16_t(base[at] << 8 | base[at + 1]) : char16_t(base[at]);
    if (!c) break;
    units.push_back(c);
    bytes = bytes && c < 0x100;
    at += wide ? 2 : 1;
  }
  out = bytes ? FromUtf8(units) : units;
  return true;
}

// The first character of `text` that the font lacks; 0 when it has them all.
char16_t Lacking(const std::u16string& text, const std::bitset<0x10000>& font, char16_t glyph0) {
  for (const char16_t c : text) {
    if (c > u' ' && !font[c] && c != glyph0) return c;
  }
  return 0;
}

// In upper case, as GH3's GetUpperCaseString gives its title: Latin letters (a sharp s stays). The curved apostrophe
// becomes the straight one, which the fonts have.
std::u16string Upper(std::u16string text) {
  for (char16_t& c : text) {
    if ((c >= u'a' && c <= u'z') || (c >= 0xE0 && c <= 0xFE && c != 0xF7)) {
      c -= 0x20;
    } else if (c == 0xFF) {
      c = 0x178;
    } else if (((c >= 0x100 && c <= 0x137) || (c >= 0x14A && c <= 0x177)) && c != 0x131) {
      c &= ~1;
    } else if (((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E)) && !(c & 1)) {
      --c;
    } else if (c == 0x2019) {
      c = u'\'';
    }
  }
  return text;
}

// A look with lines of its own: its three texts in upper case into the globals the script draws. False keeps WoR's look:
// a character the font lacks, a text that cannot be read, or one too long.
bool MakeUpperTexts(uint8_t* base, const song_title_look::Look& look, const Glyphs& glyphs) {
  for (const char* part : {"title", "by", "artist"}) {
    std::u16string text;
    const uint32_t node = Node(base, (std::string("ghwor_title_upper_") + part).c_str(), kTypeWideString);
    const uint32_t out = node ? L32(base, node + 12) : 0;
    if (!glyphs.read || !out || !TextOf(base, (std::string("ghwor_title_note_") + part).c_str(), text)) {
      REXLOG_WARN("[title looks] {}: the song's {} could not be read", look.id, part);
      return false;
    }
    text = Upper(std::move(text));
    if (text.size() > size_t(song_title_look::kUpperText)) {
      REXLOG_INFO("[title looks] {}: the song's {} is too long, WoR's look kept", look.id, part);
      return false;
    }
    if (const char16_t c = Lacking(text, glyphs.title, look.glyph0)) {
      REXLOG_INFO("[title looks] {}: no glyph for U+{:04X}, the title keeps WoR's look", look.id, unsigned(c));
      return false;
    }
    text.push_back(0);
    for (size_t i = 0; i < text.size(); ++i) {
      base[out + 2 * i] = uint8_t(text[i] >> 8);
      base[out + 2 * i + 1] = uint8_t(text[i]);
    }
  }
  return true;
}

// The style script waits for this: 0 keeps WoR's look for the whole title, when the title has a character its font
// lacks; 2 keeps WoR's for the artist's line alone, when only the artist's does. Anything that cannot be checked takes
// the look.
void AnswerFits(uint8_t* base) {
  const uint32_t fits = Node(base, "ghwor_title_note_fits", kTypeInteger);
  if (!fits || int32_t(L32(base, fits + 12)) != -1) return;
  uint32_t answer = 1;
  const uint32_t want = Node(base, "ghwor_title_want", kTypeName);
  const song_title_look::Look* look = want ? LookOf(L32(base, want + 12)) : nullptr;
  std::u16string title, artist;
  if (look && look->lines.title) {
    answer = MakeUpperTexts(base, *look, g_glyphs[look - song_title_look::kLooks.data()]) ? 1 : 0;
  } else if (look) {
    const Glyphs& glyphs = g_glyphs[look - song_title_look::kLooks.data()];
    if (!glyphs.read || !TextOf(base, "ghwor_title_note_title", title) ||
        !TextOf(base, "ghwor_title_note_artist", artist)) {
      REXLOG_WARN("[title looks] {}: the title's characters could not be checked", look->id);
    } else {
      if (const char16_t c = Lacking(title, glyphs.title, look->glyph0)) {
        answer = 0;
        REXLOG_INFO("[title looks] {}: no glyph for U+{:04X}, the title keeps WoR's look", look->id, unsigned(c));
      } else if (const char16_t a = Lacking(artist, glyphs.artist, look->glyph0)) {
        answer = 2;
        REXLOG_INFO("[title looks] {}: no glyph for U+{:04X}, the artist's line keeps WoR's look", look->id,
                    unsigned(a));
      }
    }
  }
  S32(base, fits + 12, answer);
}

// Whether the game's lookup finds the look's three fonts, with one of WoR's own as the check's control.
void LogFonts(const song_title_look::Look& look) {
  rex::kernel::ThreadState* thread = rex::kernel::ThreadState::Get();
  PPCContext* live = thread ? thread->GetContext() : nullptr;
  if (!live) return;
  // This runs from the main thread's frame hook, whose r1 is the live context's plus the red zone (guest_call.h).
  PPCRegister r1;
  r1.u64 = live->r1.u32 + rex::ppc::kRedZone;
  ghwor::GuestCall call(r1);
  if (!call) return;
  REXLOG_INFO("[title looks] control: WoR's fontgrid_title_a1 {}",
              call(FindFont, QbKey("fontgrid_title_a1")) ? "found" : "NOT found (this check is not valid)");
  for (const char* part : {"title", "small", "artist"}) {
    const std::string name = std::string("ghwor_") + look.id + "_" + part;
    REXLOG_INFO("[title looks] font {} {}", name, call(FindFont, QbKey(name)) ? "registered" : "NOT registered");
  }
}

// A node's local_id or type, by name when it is one the descriptor uses.
std::string NameOf(uint32_t key) {
  if (key == QbKey("none")) return "-";
  for (const auto& step : song_title_look::kSteps) {
    if (QbKey(step.local_id) == key) return step.local_id;
  }
  for (const char* name : {"gradient_256", "ContainerElement", "MenuElement", "TextBlockElement", "TextElement",
                           "SpriteElement", "DescInterface", "DescInterfaceElement"}) {
    if (QbKey(name) == key) return name;
  }
  char text[12];
  std::snprintf(text, sizeof text, "#%08X", unsigned(key));
  return text;
}

// The element's tree as the script walked it: each node's place, local_id, type and children.
void LogTree(uint8_t* base) {
  for (int n = 0; n < song_title_look::kTreeSlots; ++n) {
    const std::string slot = "ghwor_title_tree" + std::to_string(n);
    const uint32_t info = Node(base, (slot + "_info").c_str(), kTypeInteger);
    if (!info || int32_t(L32(base, info + 12)) < 0) continue;
    const uint32_t value = L32(base, info + 12);
    const uint32_t id = Node(base, (slot + "_id").c_str(), kTypeName);
    const uint32_t type = Node(base, (slot + "_type").c_str(), kTypeName);
    REXLOG_INFO("[title looks] tree {}[{}] local_id {}, type {}, {} children", std::string(2 * (value / 10000), ' '),
                value / 100 % 100, id ? NameOf(L32(base, id + 12)) : "?", type ? NameOf(L32(base, type + 12)) : "?",
                value % 100);
    S32(base, info + 12, uint32_t(-1));
    if (id) S32(base, id + 12, QbKey("none"));
    if (type) S32(base, type + 12, QbKey("none"));
  }
}

// The style script's notes: the element, its tree, then each part by name and how it was reached.
void LogSteps(uint8_t* base) {
  using song_title_look::kSteps;
  const auto take = [base](const char* name) {
    const uint32_t node = Node(base, name, kTypeInteger);
    const uint32_t value = node ? L32(base, node + 12) : 0u;
    if (node) S32(base, node + 12, 0);
    return value;
  };
  const uint32_t steps = take("ghwor_title_note_steps");
  const auto way = [steps](int step) { return (steps >> (2 * step)) & 3; };
  const uint32_t exists = take("ghwor_title_note_element"), kids = take("ghwor_title_note_kids");
  const bool waited = take("ghwor_title_note_waited");
  // All well: the one line OnMainFrame writes after this is enough.
  if (steps == song_title_look::kAllByLocalId && !waited) return;
  REXLOG_INFO("[title looks] element #43823ACA: {}, {} children{}", exists ? "exists" : "does NOT exist", kids,
              waited ? " after waiting a frame" : "");
  LogTree(base);
  for (int i = 0; i < int(kSteps.size()); ++i) {
    const int parent = kSteps[i].parent;
    const char* from = parent < 0 ? "element" : kSteps[parent].local_id;
    // Without the root among its children the element is taken as the root, so step 0's parts are tried anyway.
    const char* result = parent > 0 && !way(parent) ? "not tried" : song_title_look::kStepWays[way(i)];
    REXLOG_INFO("[title looks]   {} / {}: {}", from, kSteps[i].local_id, result);
  }
}

}  // namespace

namespace song_title_look {

uint32_t GlobalsBytes() { return uint32_t(20 + 3 * kTreeSlots + kLooks.size()) * 20 + 3 * 2 * (kUpperText + 1); }

bool SetGlobals(uint8_t* base, Arena& arena) {
  rex::kernel::TitleRuntime* runtime = REX_RUNTIME();
  const bool enabled = ghwor::GetSettings().song_title_looks.Get();
  bool any = false;
  bool ok = true;
  for (const Look& look : kLooks) {
    const std::string path = std::string("game:\\data\\pak\\ghwor_title_") + look.id + ".pak.xen";
    const bool there = enabled && runtime && runtime->GetFileSystem().Stat(path);
    Glyphs& glyphs = g_glyphs[&look - kLooks.data()];
    glyphs.read = false;
    if (there) {
      const std::string pak = guest_qb::ReadGameFile(&runtime->GetFileSystem(), path.c_str(), 8u << 20);
      const std::string fonts = std::string("ghwor_") + look.id;
      glyphs.read = ReadCharacters(pak, fonts + "_title", glyphs.title) &&
                    ReadCharacters(pak, fonts + "_artist", glyphs.artist);
    }
    if (enabled) REXLOG_INFO("[title looks] {}: pak {} ({})", look.id, there ? "found" : "not found", path);
    ok = SetGlobal(base, arena, QbKey(std::string("ghwor_title_has_") + look.id), kTypeInteger, there ? 1 : 0) && ok;
    any = any || there;
  }
  if (!enabled) REXLOG_INFO("[title looks] off (ghwor.song_title_looks = false)");
  ok = SetGlobal(base, arena, QbKey("ghwor_title_on"), kTypeInteger, any ? 1 : 0) && ok;
  for (const char* name : {"ghwor_title_want", "ghwor_title_loaded", "ghwor_title_note_want"}) {
    ok = SetGlobal(base, arena, QbKey(name), kTypeName, QbKey("none")) && ok;
  }
  ok = SetGlobal(base, arena, QbKey("ghwor_title_note_load"), kTypeInteger, 0) && ok;
  ok = SetGlobal(base, arena, QbKey("ghwor_title_note_style"), kTypeInteger, uint32_t(-1)) && ok;
  for (const char* name : {"ghwor_title_note_steps", "ghwor_title_note_element", "ghwor_title_note_kids",
                           "ghwor_title_note_waited", "ghwor_title_note_shown"}) {
    ok = SetGlobal(base, arena, QbKey(name), kTypeInteger, 0) && ok;
  }
  for (int n = 0; n < kTreeSlots; ++n) {
    const std::string slot = "ghwor_title_tree" + std::to_string(n);
    ok = SetGlobal(base, arena, QbKey(slot + "_id"), kTypeName, QbKey("none")) && ok;
    ok = SetGlobal(base, arena, QbKey(slot + "_type"), kTypeName, QbKey("none")) && ok;
    ok = SetGlobal(base, arena, QbKey(slot + "_info"), kTypeInteger, uint32_t(-1)) && ok;
  }
  ok = SetGlobal(base, arena, QbKey("ghwor_title_note_fits"), kTypeInteger, 1) && ok;
  for (const char* name : {"ghwor_title_note_title", "ghwor_title_note_by", "ghwor_title_note_artist"}) {
    ok = SetGlobal(base, arena, QbKey(name), kTypeWideString, GuestWideString(base, arena, "")) && ok;
  }
  for (const char* name : {"ghwor_title_upper_title", "ghwor_title_upper_by", "ghwor_title_upper_artist"}) {
    ok = SetGlobal(base, arena, QbKey(name), kTypeWideString, arena.Alloc(2 * (kUpperText + 1))) && ok;
  }
  if (!ok || arena.failed()) REXLOG_WARN("[title looks] the globals not made");
  return ok;
}

void OnMainFrame() {
  uint8_t* base = GuestBase();
  if (!base) return;
  AnswerFits(base);
  if (const uint32_t want = Node(base, "ghwor_title_note_want", kTypeName)) {
    if (const Look* look = LookOf(L32(base, want + 12))) {
      REXLOG_INFO("[title looks] song of {}", look->id);
      S32(base, want + 12, QbKey("none"));
    }
  }
  if (const uint32_t load = Node(base, "ghwor_title_note_load", kTypeInteger)) {
    if (const uint32_t result = L32(base, load + 12)) {
      S32(base, load + 12, 0);
      const uint32_t node = Node(base, "ghwor_title_want", kTypeName);
      const Look* look = node ? LookOf(L32(base, node + 12)) : nullptr;
      if (result == 1 && look) {
        REXLOG_INFO("[title looks] {}: pak loaded", look->id);
        LogFonts(*look);
      } else {
        REXLOG_WARN("[title looks] pak NOT loaded (LoadPakAsync said no)");
      }
    }
  }
  // When the title fades in and when it is gone, for timing a capture (the log's own timestamps).
  if (const uint32_t shown = Node(base, "ghwor_title_note_shown", kTypeInteger)) {
    if (const uint32_t what = L32(base, shown + 12)) {
      S32(base, shown + 12, 0);
      REXLOG_INFO("[title looks] title {}", what == 1 ? "appears (fade in starts)" : "removed");
    }
  }
  if (const uint32_t style = Node(base, "ghwor_title_note_style", kTypeInteger)) {
    const int32_t done = int32_t(L32(base, style + 12));
    if (done >= 0) {
      S32(base, style + 12, uint32_t(-1));
      LogSteps(base);
      if (done == 0) {
        REXLOG_WARN("[title looks] element NOT restyled: pak not loaded in time, or its parts not reached");
      } else {
        REXLOG_INFO("[title looks] element restyled: {} of its texts", done);
      }
    }
  }
}

}  // namespace song_title_look
