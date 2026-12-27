// ghwor - parts of more than 8,192 notes: the player's own albums and long medleys (docs/technical/long-custom-songs.md).
//
// A note track (the object sub_8218BF88 works on) holds three arrays of 8,192 floats, one entry a note: the notes'
// lengths at +0xC4, their times at +0x80C4 and the lengths summed at +0x100C4; its own fields come right after, at
// +0x180C4. sub_82189F08 fills them as the song loads and does not look at the count: a longer part wrote over the
// track's fields, an array pointer at +0x180FC among them, and the game crashed. The entries from 8,192 on are kept
// here instead, by the track's address; those below stay in the game's arrays. The lengths have one reader
// (0x82189B30), the other two arrays none.
//
// It changes nothing for a part of 8,192 notes or fewer.

#include <rex/kernel/title_runtime.h>
#include <rex/ppc/context.h>

#include <cstdint>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace {

constexpr uint32_t kGameNotes = 8192;      // the game's arrays
constexpr uint32_t kLengths = 0xC4;        // the lengths' array in a note track
constexpr uint32_t kMostNotes = 1u << 20;  // no chart has as many: a wrong index takes no memory

std::mutex g_mutex;                                             // the loading thread writes, the game's reads
std::unordered_map<uint32_t, std::vector<float>> g_lengths;  // by note track, from note 8,192 on

void StoreLength(uint32_t track, uint32_t note, float value) {
  if (note < kGameNotes) {
    rex::kernel::TitleRuntime* runtime = REX_RUNTIME();
    if (!runtime) return;
    uint32_t bits;
    std::memcpy(&bits, &value, 4);
    bits = __builtin_bswap32(bits);
    std::memcpy(runtime->GetMembase().GetBase() + track + kLengths + 4 * note, &bits, 4);
    return;
  }
  if (note >= kMostNotes) return;
  const std::lock_guard lock(g_mutex);
  std::vector<float>& lengths = g_lengths[track];
  const size_t at = note - kGameNotes;
  if (at >= lengths.size()) lengths.resize(at + 1, 0.0f);
  lengths[at] = value;
}

}  // namespace

bool GHWoRLongChartLengthHook(PPCRegister& r16, PPCRegister& r21, PPCRegister& f31) {
  if (r16.u32 < kGameNotes) return false;
  StoreLength(r21.u32, r16.u32, float(f31.f64));
  return true;
}

bool GHWoRLongChartBackfillHook(PPCRegister& r11, PPCRegister& r16, PPCRegister& r21, PPCRegister& f31) {
  if (r16.u32 < kGameNotes) return false;  // the game's own loop: every note of it is in its array
  for (int32_t note = r16.s32; note > r11.s32 && note >= 0; --note) StoreLength(r21.u32, uint32_t(note), float(f31.f64));
  return true;
}

bool GHWoRLongChartNoLengthHook(PPCRegister& r16, PPCRegister& r21, PPCRegister& f25) {
  if (r16.u32 < kGameNotes) return false;
  StoreLength(r21.u32, r16.u32, float(f25.f64));
  return true;
}

bool GHWoRLongChartTimesHook(PPCRegister& r16) { return r16.u32 >= kGameNotes; }

bool GHWoRLongChartReadHook(PPCRegister& r4, PPCRegister& r31, PPCRegister& f27) {
  const uint32_t note = (r4.u32 - kLengths) / 4;
  if (r4.u32 < kLengths || note < kGameNotes) return false;
  const std::lock_guard lock(g_mutex);
  const auto track = g_lengths.find(r31.u32);
  const size_t at = note - kGameNotes;
  f27.f64 = track != g_lengths.end() && at < track->second.size() ? double(track->second[at]) : 0.0;
  return true;
}
