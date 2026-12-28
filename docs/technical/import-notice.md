# The notice of newer importers at Play

**What it does.** When Play is pressed and a newer launcher converts better something the player already has, a window
says what it is and what the new version brings, before the game starts:

| Looked at | How it is known to be behind |
|---|---|
| The games imported from their discs, by kind (characters, instruments, stages, highways, songs) | `import_versions.txt` in the pack and in the songs' folder, against `kBumps` (`import_versions.cpp`) |
| GHWT:DE's characters | The same record, in their pack |
| The player's own songs | The comparison of Scan again (`SurveyCloneHero`): an older chart converter or audio measure, and long songs that were cut short |

- **Convert now** does what is ticked, one after another, with the imports of DLC > Import and Custom > Songs. An import
  replaces the game's pack whole, so every kind the pack has is imported again; the songs, in a folder of their own, only
  when they are behind. A pack that was off stays off.
- **Remind me later** plays, and asks again the next time the launcher opens. B closes the window without playing.
- **Ignore** plays, and keeps those versions (`launcher_import_ignored`): no notice until a later one.

**Play never waits for it.** The packs' records are read at the launcher's start as before. The own songs are compared on
a background thread three seconds after it opens (0.8 s for 2,000 songs), and never again with the same versions once none
is behind (`launcher_clonehero_checked`). What is not known yet when Play is pressed is not asked about.

**Where a game's files are.** The other recomp's folder, as DLC > Import finds it; else where the last import read them
(`launcher_import_sources`); else the player chooses them in the window, and until then that game is not ticked.

**Not shown** when the game is started without the launcher.

**For who changes an importer.** Raise the kind's number in `kBumps`, with an `ImportNews` and its text in the five
languages (`in_news`, `gh_texts.cpp`): it is what the window says the new version brings.
