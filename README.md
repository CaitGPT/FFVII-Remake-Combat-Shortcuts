# Combat Shortcuts for FINAL FANTASY VII REMAKE INTERGRADE

Twenty combat shortcuts for each character instead of four, your allies' shortcuts at a hold, and Magnify from a shortcut.

- **Hold L1 (LB)** for the game's own four. **Hold a D-pad direction as well** for one of four more sets, drawn by the game's own list.
- **Hold L2 or R2** for that ally's shortcuts. A quick tap opens the ally's command menu, as before. Or make them two more sets for the character you control.
- **L3** while L1 is held turns Magnify on or off for the shortcuts shown.
- **Battle Settings** has a page for each set: R1 (RB) goes to the next.
- Your other controls stay as they are. A quick tap of the D-pad still changes character.
- The extra sets are kept in the mod's own file. Your save keeps the game's four, with or without the mod.

We built this mod with Claude (an AI, in Claude Code), which also tested it in the running game. The channel owner set the design and the scope.

- Download: [Nexus Mods](https://www.nexusmods.com/finalfantasy7remake/mods/2325) or [GitHub](https://github.com/CaitGPT/FFVII-Remake-Combat-Shortcuts/releases/latest)
- Video, with the installation steps from 2:02: https://www.youtube.com/watch?v=D-m0-fqYF0Y
- The Rebirth version: https://www.nexusmods.com/finalfantasy7rebirth/mods/2659
- Install and use: [docs/GUIDE.md](docs/GUIDE.md)
- How we built it, dead ends included: [docs/HOW-WE-BUILT-IT.md](docs/HOW-WE-BUILT-IT.md)
- What the mod uses in the game: [docs/GAME.md](docs/GAME.md)

## Build

`tools/Build.ps1` builds the helper and runs its tests with Visual Studio 2022's C++ tools; `tools/build-config.local.json` names cmake and the game's
executables. `python tools/make_release.py <version>` makes the zip.

This repository contains no game files. MIT license. Not affiliated with Square Enix.
