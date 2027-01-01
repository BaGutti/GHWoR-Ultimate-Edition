// ghwor - the game's own venues switched off in the launcher (venues.h; local_docs/179 step 2,
// docs/technical/venues-off.md).
//
// The game asks is_venue_unlocked (venuelist.qb's LevelZones entry, the save's unlock tag) wherever it lists or picks a
// venue in Quickplay+ and Party Play: the band lobby's venue list (band_lobby_build_select_venue_submenu), its default
// (band_lobby_pick_default_venue: the current venue if unlocked, else the first unlocked one), Party Play's pause menu
// (freeplay_pause_generate_entries_venue) and its start (ui_create_freeplay draws again when the current venue is
// not unlocked), and the random draw (quickplay_choose_random_venue: the game's start, Party Play's changes, an online
// host's song). Our is_venue_unlocked (src/imported_scripts.cpp) answers false for a venue in ghwor_venues_off, so a
// switched-off venue is gone from all of them. The Quest loads its venues itself; an online friend's venue is played
// (net_songlist_continue_msg only checks that it exists).
//
// The thirteen venues are LevelZoneArray's entries without debug_only (viewer, load_z_Screenshot and load_z_GH6Intro
// have it); their names are the same in every language.

#include "venues.h"

#include "guest_qb.h"
#include "imported_venues.h"
#include "settings.h"

#include <rex/logging/log_category.h>

#include <algorithm>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

namespace {

using namespace guest_qb;

struct Venue {
  const char* key;  // LevelZones'
  const char* title;
};

constexpr Venue kVenues[] = {
    {"load_z_punkstage", "CBGB's"},
    {"load_z_riothouse", "Metallic Lab"},
    {"load_z_houseband", "Infernal Hall"},
    {"load_z_mansionstudio", "Paramourn Manor"},
    {"load_z_modular", "Rush - 2112"},
    {"load_z_epicstage", "Thorn Fortress"},
    {"load_z_festival", "Razorback Forest"},
    {"load_z_barbarian", "Serpent's Stronghold"},
    {"load_z_egypt", "The Stage of Kings"},
    {"load_z_finalbattle", "The Monument"},
    {"load_z_credits", "Beast Dethroned"},
    {"load_z_visualizer", "Wormhole"},
    {"load_z_cube", "Hypersphere"},
};

std::string Lower(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return char(std::tolower(c)); });
  return s;
}

// The switched-off ids of the setting, in lower case.
std::vector<std::string> Off() {
  std::vector<std::string> out;
  const std::string list = ghwor::GetSettings().venues_off.Get();
  for (size_t a = 0; a <= list.size();) {
    size_t b = list.find('|', a);
    if (b == std::string::npos) b = list.size();
    if (b > a) out.push_back(Lower(Trim(list.substr(a, b - a))));
    a = b + 1;
  }
  return out;
}

}  // namespace

namespace wor_venues {

namespace {

// The random venue's entry in the game's language (kernel.user_language: 3 German, 4 French, 5 Spanish, 6 Italian).
const char* RandomText() {
  switch (ghwor::SettingValue<uint32_t>("kernel.user_language", 1)) {
    case 3: return "Zuf\xC3\xA4llig";
    case 4: return "Al\xC3\xA9"
                   "atoire";
    case 5: return "Al azar";
    case 6: return "Casuale";
    default: return "Random";
  }
}

// The zone's name of $current_level ("" unknown): the game's venues and the imported ones alike.
std::string_view CurrentZone(const uint8_t* base, uint32_t& level) {
  static const uint32_t current_level = QbKey("current_level");
  const uint32_t node = GlobalNode(base, current_level);
  const uint32_t zones = GlobalStruct(base, "LevelZones");
  if (!node || !zones) return {};
  level = L32(base, node + 12);
  const uint32_t entry = Component(base, zones, level);
  const uint32_t name = entry ? Component(base, L32(base, entry + 8), QbKey("name")) : 0;
  const uint32_t text = name && base[name + 2] == kTypeString ? L32(base, name + 8) : 0;
  if (!text) return {};
  const char* zone = reinterpret_cast<const char*>(base + text);
  return std::string_view(zone, strnlen(zone, 64));
}

// The playlist finished, emptied or cancelled, by whatever path: the game's list of the songs still to play
// ($#B50594F8, each taken out as it ends) has nothing left, and the next one is a new one. So is a venue chosen by hand
// for what was started, once back in the song list (3, docs/technical/song-venue.md).
void EndEmptyPlaylist(uint8_t* base) {
  static const uint32_t set_key = QbKey("ghwor_venue_random_set");
  static const uint32_t hand_key = QbKey("ghwor_song_venue_by_hand");
  constexpr uint32_t kPlaylist = 0xB50594F8;
  const uint32_t set = GlobalNode(base, set_key), hand = GlobalNode(base, hand_key);
  const bool set_open = set && L32(base, set + 12) == 1, hand_open = hand && L32(base, hand + 12) == 3;
  if (!set_open && !hand_open) return;
  const uint32_t list = GlobalNode(base, kPlaylist);
  if (!list || base[list + 2] != kTypeArray) return;
  const uint32_t array = L32(base, list + 12);
  if (array && L32(base, array + 4) != 0) return;
  if (set_open) {
    S32(base, set + 12, 0);
    REXLOG_INFO("[random venue] the playlist is over: the next one draws");
  }
  if (hand_open) {
    S32(base, hand + 12, 0);
    REXLOG_INFO("[song venue] what was started in the venue chosen by hand is over");
  }
}

// What a song's own venue did ($ghwor_song_venue_event, our ghwor_song_venue_*), to the log.
void LogSongVenue(uint8_t* base) {
  static const uint32_t event_key = QbKey("ghwor_song_venue_event");
  const uint32_t event = GlobalNode(base, event_key);
  if (!event) return;
  const uint32_t what = L32(base, event + 12);
  if (what == 0 || what > 3) return;
  S32(base, event + 12, 0);
  uint32_t level = 0;
  const std::string_view zone = CurrentZone(base, level);
  REXLOG_INFO("[song venue] {} ({:08X}): {}", zone, level,
              what == 1   ? "the song's own"
              : what == 2 ? "the one before the song's own again"
                          : "chosen by hand, kept for a song with its own");
}

}  // namespace

// The switched-off venues, the random venue's globals and text (7 globals and the text's) and the songs' venues' 4.
uint32_t GlobalsBytes() { return 20 + 8 + 16 * uint32_t(std::size(kVenues)) + 13 * 20 + 64; }

bool SetGlobals(uint8_t* base, Arena& arena) {
  const std::vector<std::string> off = Off();
  std::vector<const Venue*> left_out;
  for (const Venue& v : kVenues) {
    if (std::find(off.begin(), off.end(), v.key) != off.end()) left_out.push_back(&v);
  }
  if (left_out.size() == std::size(kVenues) && imported_venues::Added() == 0) {
    REXLOG_WARN("[venues] every venue of the game switched off and no imported venue on: all of them kept");
    left_out.clear();
  }
  StructBuilder venues(base, arena);
  std::string names;
  for (const Venue* v : left_out) {
    venues.Add(QbKey(v->key), kTypeInteger, 1);
    names += (names.empty() ? "" : ", ") + std::string(v->title);
  }
  if (arena.failed() || !SetGlobal(base, arena, QbKey("ghwor_venues_off"), kTypeStruct, venues.address())) {
    REXLOG_WARN("[venues] ghwor_venues_off not made: every venue of the game kept");
    return false;
  }
  // "Random" in the lobby's venue list (our ghwor_venue_random_*): chosen for the session only, never in the save.
  bool made = SetGlobal(base, arena, QbKey("ghwor_venue_random_last"), kTypeName, QbKey("none")) &&
              SetGlobal(base, arena, QbKey("ghwor_venue_random_text"), kTypeWideString,
                        GuestWideString(base, arena, RandomText()));
  for (const char* name : {"ghwor_venue_random", "ghwor_venue_random_index",
                           "ghwor_venue_random_restart", "ghwor_venue_random_count", "ghwor_venue_random_event",
                           "ghwor_venue_random_set"}) {
    made = SetGlobal(base, arena, QbKey(name), kTypeInteger, 0) && made;
  }
  if (!made) REXLOG_WARN("[random venue] its globals not made");
  // A song's own venue (our ghwor_song_venue_*, docs/technical/song-venue.md).
  made = true;
  for (const char* name : {"ghwor_song_venue_before", "ghwor_song_venue_seen"}) {
    made = SetGlobal(base, arena, QbKey(name), kTypeName, QbKey("none")) && made;
  }
  for (const char* name : {"ghwor_song_venue_by_hand", "ghwor_song_venue_event"}) {
    made = SetGlobal(base, arena, QbKey(name), kTypeInteger, 0) && made;
  }
  if (!made) REXLOG_WARN("[song venue] its globals not made");
  if (!left_out.empty()) {
    REXLOG_INFO("[venues] switched off in the launcher (out of the lobby, Party Play and the random venues): {}", names);
  }
  return true;
}

void LogCurrent(const uint8_t* base) {
  uint32_t level = 0;
  const std::string_view zone = CurrentZone(base, level);
  if (!level) return;
  if (zone.empty()) {
    REXLOG_INFO("[venues] the song's venue: level {:08X}, without a name in LevelZones", level);
    return;
  }
  REXLOG_INFO("[venues] the song's venue: {}", zone);
}

void OnMainFrame() {
  uint8_t* base = GuestBase();
  if (!base) return;
  EndEmptyPlaylist(base);
  LogSongVenue(base);
  static const uint32_t event_key = QbKey("ghwor_venue_random_event");
  const uint32_t event = GlobalNode(base, event_key);
  if (!event) return;
  const uint32_t reason = L32(base, event + 12);
  if (reason == 0 || reason > 4) return;
  S32(base, event + 12, 0);
  uint32_t level = 0;
  const std::string_view zone = CurrentZone(base, level);
  const uint32_t count = GlobalNode(base, QbKey("ghwor_venue_random_count"));
  if (reason <= 2) {
    REXLOG_INFO("[random venue] drew {} ({:08X}) from {}: {}", zone, level, count ? L32(base, count + 12) : 0,
                reason == 1 ? "single song" : "new playlist");
  } else {
    REXLOG_INFO("[random venue] {} ({:08X}) again: {}", zone, level, reason == 3 ? "kept for the playlist" : "restart");
  }
}

}  // namespace wor_venues
