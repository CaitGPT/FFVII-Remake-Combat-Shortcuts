# What the mod uses in FINAL FANTASY VII REMAKE INTERGRADE

Epic executable, UE 4.18. Addresses are offsets from the image base for this build only; the mod finds each place by code pattern (`native/src/sites.hpp`)
and stays off if one is missing.

## Shortcuts in the save

Per member `block + 0xEC30 + member * 0x30`: six bytes "follows the weapon ability", six Magnify bytes at `+0x12`, six ability ids (int32) at `+0x18`.
Places 4, 1, 5, 2 are Square, Triangle, Circle, Cross. The next member follows directly, so there is no room for more.

## Battle

| Address | Does |
| --- | --- |
| `141C7B0(menu)` | turns buttons into the menu's input table (`+0x378`): `+0x18` list held open, `+0x34` to `+0x44` a shortcut pressed. `+0x534`: a press waiting to be used |
| `13C4A80(page)` | builds the shortcut entries of the party from the save; `menu + 0x168 = -1` then draws them again |
| `1412250`, `14121C0` `(key, controller)` | went down this frame; is held. Only keys the game uses have a state: L3 has none |

L2 and R2: `141C7B0` asks for them at three places. No menu open: that ally's command menu (after `141D09D` right, `141D105` left; only these are held back).
Shortcut list open: the member shown, `menu + 0x30`, moves on. Inside a menu: the member changes. Yuffie's L2 with Sonon is asked for elsewhere (`870A80`, `871360`).

## Battle Settings (`EndMainBattleSettingMenu`)

| Address | Does |
| --- | --- |
| `1224740(screen)` | opens; fills its own table of Magnify marks (`+0x540`: member, place, mark) |
| `12277F0(screen, reply, geometry, event)` | key down. State `+0x430`: 1 characters, 2 the rows, 3 and up a list of abilities. Member `+0x478`, row `+0x47C` |
| `1229DA0(screen, row)` | the cursor is on a row: writes the button hints (`+0x520`) and the help (`+0x530`), both text ids or plain text |
| `B0E930(out, member, place)`, `B0EB80(member, place)` | the shortcut's name; its Magnify mark |
| `B0EAB0(member, place, id, -, Magnify)` | changes one |
| `1522640(list)` | draws the rows again |
| `53A1D80` | the labels of the four rows, `<button=shortcut1>` and on |

`<button=NAME>` in any text is drawn as that button for the device in use: `up`, `right`, `down`, `left`, `L1`, `R1`, `shortcut-menu`, `shortcut1-2nd`.
