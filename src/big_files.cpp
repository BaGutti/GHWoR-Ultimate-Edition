// ghwor - files of more than 2 GB: the sound of the player's own albums (docs/technical/files-over-2-gb.md).
//
// The game's file streamer keeps a position as 32 bits and seeks to it before each read. sub_8256CFF8 widened it with
// its sign (extsw at 0x8256D03C), so from 2 GB on it was a negative position: the seek failed with
// ERROR_NEGATIVE_SEEK and the game showed "the disc is damaged" and closed. No file of the disc is as large; a Clone
// Hero song's first bank is (8 channels, 16 bits: 768,000 bytes a second at 48 kHz, 2 GB after 46:36). A position from
// the start of the file has no sign: up to 4 GB now (93 minutes at 48 kHz). The two relative seeks keep theirs.

#include <rex/ppc/context.h>

#include <cstdint>

bool GHWoRBigFileSeekHook(PPCRegister& r4, PPCRegister& r5, PPCRegister& r6) {
  constexpr uint32_t kFromStart = 0;
  if (r5.u32 != kFromStart) return false;
  r4.u64 = r6.u32;
  return true;
}
