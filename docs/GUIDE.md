# Combat Shortcuts for REMAKE INTERGRADE: guide

## Install

Close the game first. The game folder is the one that contains `End` (Epic: `FFVIIRemakeIntergrade`).

1. **UE4SS 4.0.0.** From https://github.com/UE4SS-RE/RE-UE4SS/releases/tag/v4.0.0 download `UE4SS_v4.0.0.zip` and
   `zCustomGameConfigs.zip`. Unzip the first into `End\Binaries\Win64`, so `dwmapi.dll` and the `ue4ss` folder are beside `ff7remake_.exe`.
2. **Its settings for Remake.** From the second zip, copy everything in the folder `Final Fantasy 7 Remake` into that `ue4ss` folder and
   replace the file it asks about.
3. In `ue4ss\UE4SS-settings.ini`, change `HookLoadMap = 1` to `HookLoadMap = 0`. Other Remake mods report a crash on leaving the game without it.
   To start without the black console window, set `ConsoleEnabled = 0` too.
4. **The mod.** Unzip `CombatShortcutsRemake-v1.0.0.zip` into the game folder. You should now have
   `End\Binaries\Win64\ue4ss\Mods\CombatShortcuts\enabled.txt`. `mods.txt` needs no change.

If you already use UE4SS 4.0.0 with its Remake settings, only step 4 is new.

**It works when** Battle Settings shows **Change Category** (R1 / RB, or F4) at the bottom right once you are on a character's four shortcuts.
If it doesn't, look for the last line of `ue4ss\Mods\CombatShortcuts\Scripts\CombatShortcuts.log`: `ready` or the reason it is off.

**Update:** unzip the new version over the old one. Your shortcuts are kept.

**Uninstall:** delete `ue4ss\Mods\CombatShortcuts`. Your save still has the game's own four shortcuts for each character; the sixteen extra ones
are in that folder's `Scripts\shortcuts.txt`.

## In battle

| | Controller | Keyboard |
| --- | --- | --- |
| The game's own four | hold L1 (LB), then press a face button | 1 to 4, as before |
| One of four more sets | hold L1 and hold a D-pad direction, then press a face button | hold the shortcut menu key (Alt) and hold an arrow key, then press 1 to 4 |
| Magnify on or off for the shortcuts shown | L3 while L1 is held | U while the shortcut menu key is held |
| Change character | tap the D-pad, also while L1 is held | as before |

The list shows the set you are holding, with the game's own names, costs and greying, and its title shows the direction. Let go of the direction
to go back to the first four. With L2 or R2 you see an ally's list, and the same sets work there.

Magnify changes only spells, and goes back to your setting when you let go of L1. A spell that isn't linked with the Magnify Materia
turns grey while Magnify is on: that is the game's own rule. It works in the main story and in INTERmission.

While L1 is held, a quick tap of the D-pad (under a fifth of a second) changes character when you let go of it; a longer press shows a set.

## Setting shortcuts

Open **Battle Settings** in the main menu and choose a character. **R1 (RB)**, or **F4** on the keyboard, goes to the next set: the game's four, up, right, down, left.
Each row shows the buttons it is on. Everything else on the screen works as before: confirm to choose an ability, spell, item or limit break,
L1 (F3) for Magnify, Square / X (F2) to delete, L2 and R2 for another character. The hints at the bottom show your buttons.

The extra sets are the same on all your saves. A character who can't use an ability yet sees it greyed.

## Settings

`Scripts\CombatShortcuts.ini`, picked up while the game runs: `Enabled` (1 or 0) `MagnifyKey` (a letter, or off) and `Log`
(1 writes every button and set in battle to `CombatShortcuts.log`, for a bug report).

## Known limits

- Tested on Epic Games. The Steam version hasn't been tested.
- With the game's option to change targets on the D-pad, holding L1 and a direction hasn't been tested.
- L3 is read as an Xbox controller. With a controller that the game sees in another way, use the keyboard's key for Magnify.
