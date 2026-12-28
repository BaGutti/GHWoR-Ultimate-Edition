# Missing game files: the notice at Play

**Symptom.** The game closes at its start with `0xC0000005`. The log has, just before, lines such as
`NtCreateFile failed` for files of `data\`. Setting the game up again changed nothing.

**Cause.** The launcher, the setup step and the game took the game for installed when `assets\default.xex` was there. An
installation from the ISO writes that file last, so it is whole; a folder made by hand, or by a tool that extracted part
of the disc, may not be. The game does not check the files it opens at its start, and reads through a null pointer.

**What was done.** `launcher/game.h` lists the disc's 15 folders of `data\` and how many files each has
(`kGameFolders`, 1,349 files). When Play is pressed the launcher counts them (`FindMissingFiles`; it reads no file). With
fewer, a window says how many are missing and where:

- **Install again** asks for the ISO and installs the game over what is there. Saves, settings, DLC and mods are not in
  `assets\` and stay as they are.
- **Play anyway** starts the game; it is not asked again until the launcher is opened again.
- **Cancel** goes back.

Under RecompLauncher the first button quits, and Set Up on the game's page installs the files again
([RecompLauncher](recomplauncher.md)).

**What it does not find.** It counts files, so more files than the disc's, or files changed by a mod, are never
reported. A file that is there with the wrong contents is not found, and an added file can hide a missing one of the
same folder. Installing again from the ISO repairs both.

**Turning it off.** An empty `kGameFolders` looks for nothing. A game started without the launcher (`--gxnova_play`) is
not checked.
