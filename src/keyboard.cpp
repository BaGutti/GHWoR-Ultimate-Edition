// ghwor - the keyboard's and the controllers' strum on each fret, only in a song.
//
// With mnk_tap_target = "dpad_down" (GH Warriors of Rock Launcher's switch on the Keyboard page; src/startup.cpp sets the
// frets as mnk_tap_sources) the SDK's keyboard pad presses the D-pad, a strum, when a fret key is pressed, the frets
// pressed within mnk_tap_window_ms of each other making one chord; gamepad_tap_target and gamepad_tap_sources do the
// same for a controller playing guitar (its switch on the controller's page), under the same gate. The menus move
// their cursor with the D-pad, so every fret pressed to confirm (green) or go back (red) would move it too: the strum
// is allowed only while a song runs. A player's update in a song (sub_82180BA0 for a guitar or a bass, sub_82173010 for
// drums, every frame for each player that plays, the "interactive" ones, +128 of the player info) marks the time; the
// gate is open while that mark is recent, no results screen waits for the player (a playlist's next song is set up
// behind them) and the pause menu is not open (online the song goes on behind it). The buttons for songs of every
// instrument (hid.song_binds_every_instrument) are under this gate too: without the drums' mark a drummer alone played
// on the menus' keys.

#include "ingame_menu.h"
#include "keyboard.h"
#include "widescreen.h"

#include <rex/hid/input_system.h>
#include <rex/ppc/context.h>

#include <atomic>
#include <chrono>
#include <cstdint>

namespace {

using Clock = std::chrono::steady_clock;

// The input system (InitializeKeyboard), for the hooks of src/controller_layout.cpp and src/players.cpp too.
std::atomic<rex::hid::IInputSystem*> g_input{nullptr};

// When a song last updated its players (steady clock ticks), 0 if never.
std::atomic<int64_t> g_song_frame{0};

// A song's frames come at least 30 times a second; a quarter of a second without one is the menus (or the pause
// menu, where the players are not updated).
bool InSong() {
  int64_t last = g_song_frame.load(std::memory_order_relaxed);
  return last != 0 && Clock::now().time_since_epoch().count() - last <
                          std::chrono::duration_cast<Clock::duration>(std::chrono::milliseconds(250)).count();
}

// The gate: a song's updates, but not behind the results of the song before (a playlist's next song is set up while they
// wait): there the menus' keys, or Continue took the song's (the green key did nothing). Nor on the calibration screen,
// whose highway updates its player too: a menu chosen with green and strummed through, and its notes are strummed.
// Nor behind this PC's pause menu: alone the pause stops the players' updates and the gate closes by itself; online
// with someone else the song goes on behind the menu, and with the song's keys on Guitar Hero III's layout the menu
// took no arrow and no green (only START, which closes it).
bool SongTakesKeys() {
  return InSong() && !ghwor::ResultsShown() && !ghwor::CalibrationShown() && !ghwor::ingame_menu::PauseMenuShown();
}

}  // namespace

// [[midasm_hook]] 0x82180BA0 and 0x82173010: the entries of sub_82180BA0 (a guitar's or a bass's) and sub_82173010
// (drums'), a player's update in a song.
void GHWoRSongFrameHook() {
  g_song_frame.store(Clock::now().time_since_epoch().count(), std::memory_order_relaxed);
}

namespace ghwor {

void InitializeKeyboard(rex::hid::IInputSystem& input) {
  g_input.store(&input, std::memory_order_release);
  input.SetTapGate(SongTakesKeys);
}

rex::hid::IInputSystem* InputSystem() { return g_input.load(std::memory_order_acquire); }

bool PlayingSong() { return InSong() || SongRuns(); }

}  // namespace ghwor
