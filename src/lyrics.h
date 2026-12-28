// ghwor - the song's lyrics on screen while playing an instrument (src/lyrics.cpp) and how every lyric looks
// (src/lyrics_look.cpp). docs/technical/lyrics.md.

#pragma once

#include <rex/ppc/context.h>

namespace ghwor::lyrics {

// With ghwor_show_lyrics on, the game's own lyrics-only highway switched on. From ghwor::mods::Configure.
void Configure();

// The lyrics highway's position and scale for the size chosen (ghwor_lyrics_size).
void SizeProps(double& x, double& y, double& scale);

// The font, the fill's color and the outline chosen (ghwor_lyrics_font, _color, _outline) read again. The lines on screen
// have them from the next frame, in a pause too. Any thread.
void LookChanged();

// Once a frame on the game's main thread (GHWoRMainFrameHook).
void OnMainFrame(PPCRegister& r1);

}  // namespace ghwor::lyrics
