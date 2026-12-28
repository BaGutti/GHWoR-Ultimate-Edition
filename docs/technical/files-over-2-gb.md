# Files of more than 2 GB (long albums)

**Symptom.** A custom song longer than 46 min 36 s (48 kHz; 50 min 43 s at 44.1 kHz) closes the game near that point with
"There's been an issue reading content from the game disc". The log has `XamShowDirtyDiscErrorUI called!`, then
`[ghwor] Title exited: title_data_error`. The number of notes makes no difference.

**Cause.** The game's own. The file streamer keeps a position in a file as 32 bits and seeks to
it before every read. `sub_8256CFF8` widens it to 64 bits with its sign (`extsw r4,r6` at `0x8256D03C`), so a position from
2 GB on is a negative one: the seek (`sub_826C5CF8`) fails with ERROR_NEGATIVE_SEEK (131) and the game shows the damaged
disc message. No file of the disc is that large, but a custom song's first bank is made as 8 channels of 16 bits
(`src/clonehero_audio.cpp`): 768,000 bytes a second at 48 kHz, 2 GB after 2,796 seconds.

**Fix.** `hooks/big_files.toml` and `src/big_files.cpp`: a position counted from the start of the file is widened without a
sign. The seeks relative to the position and to the end keep theirs. The rest of the path was already unsigned: the file's
size, FMOD's file callbacks (`sub_823BE550`, the read; `sub_823BE0C8`, the seek), the banks' decryption and the host's read.

**Limit.** 4 GB, the bank's 32-bit sizes: 93 min 12 s at 48 kHz, 101 min 26 s at 44.1 kHz. A longer song is not handled.

**How to turn it off.** Always on: it changes nothing for a file under 2 GB. To take it out, remove `hooks/big_files.toml`
from the `includes` in `ghwor_functions.toml` and `src/big_files.cpp` from `CMakeLists.txt`.

Found and fixed by shreddingvegeta.
