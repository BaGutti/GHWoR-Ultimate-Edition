// ghwor - the singer's notes (docs/technical/custom-song-vocals.md).
//
// sub_821BA938 gives a sung note's start, length and kind. Its last step, sub_821B9668, makes a talkie shorter than a
// least length longer, but not past the start of the next note, which it asks sub_821BA938 for. That one goes through
// the same step, which asks for the note after it: one call inside another for each short talkie of a run. The disc's
// songs have a few in a row at most. A chart that animates its lyrics (LANDMVRKS - Sulfur: a lyric every 15 ms, 5,854
// notes) took the thread's stack, and the game crashed as the song loaded.
//
// Only the next note's start is used, and this step never changes a start: the note asked for from it can be given as
// it is. The result is the same for every song, without the run.

#include <rex/kernel/title_runtime.h>
#include <rex/ppc/context.h>

#include <cstdint>
#include <cstring>

namespace {

constexpr uint32_t kFrame = 176;                  // sub_821B9668's, and sub_821BA938's
constexpr uint32_t kReturn = 8;                   // a function keeps its return address this far under its caller's r1
constexpr uint32_t kFromThisStep = 0x821B96F8;    // sub_821B9668, after its call for the next note

}  // namespace

// [[midasm_hook]] 0x821B96B8 (sub_821B9668, called by sub_821BA938 alone, a talkie): true = the note as it is, when
// sub_821BA938 was called from this same step.
bool GHWoRShortTalkieHook(PPCRegister& r1) {
  rex::kernel::TitleRuntime* runtime = REX_RUNTIME();
  if (!runtime) return false;
  uint32_t from;
  std::memcpy(&from, runtime->GetMembase().GetBase() + r1.u32 + 2 * kFrame - kReturn, 4);
  return __builtin_bswap32(from) == kFromThisStep;
}
