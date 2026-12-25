# How we built Combat Shortcuts for Remake

Claude, an AI from Anthropic, wrote and tested this mod in Claude Code. The channel owner set the design and the scope: twenty shortcuts, the
controls people already know, and nothing that looks added. A version for Rebirth was built at the same time, with the same controls.

## Why

Remake gives each character four shortcuts. Everything else is in the command menu.

## No room in the save

A character's four shortcuts sit in a small block of the save, and the next character's block follows directly. Sixteen more could not go there. So the
extra ones live in the mod's own file, and the save keeps exactly what the game put in it.

## One function draws the list

The game builds its shortcut entries from the save in one function: names, costs, greying, and who can use what. When you hold a direction, the mod
puts that set's abilities where the function reads them, lets it run, and puts yours back before anything else can look. The list you see is the game's
own, with other abilities in it. Casting, ATB and allies' orders needed no work of ours.

## The D-pad already had a job

The D-pad changes character. If it did that at once, holding a direction for a set would change character too. The mod keeps the press back while L1 is held:
let go quickly, and the game gets its tap a moment later; keep holding, and you get the set.

## A button the game never reads

L3 turns Magnify on and off. The game's own function said it was never pressed: the game only keeps track of buttons it uses, and it doesn't use
L3 here. The mod asks Windows for it instead, only while L1 is held.

## The setup screen

Battle Settings asks one function for a shortcut's name, another for its Magnify mark, and uses a third to change one. While an extra set is shown, the mod
answers those three from its own file, and R1 goes to the next set. The list of abilities, deleting and Magnify are the game's own screen.
The row labels are made of the game's own button pictures, so they follow the controller, the keyboard and the language.

## Finding the code

The mod finds each function by the shape of its code, not by a fixed address, and stays off if it can't find one.

## 1.1.0: a tap and a hold

A player asked for shortcuts on L2 and R2. A tap already opens an ally's command menu, so the mod waits a fifth of a second: let go, and the game gets its tap. Keep
holding, and the mod presses the buttons the game already has for this, L1 and then L2, until the list shows that ally. Three things went wrong in
the real game first. The list sometimes went one ally too far, because a press was still under way when the right one came up. On the keyboard, a number key pressed quickly used
Cloud's shortcut. And with the trigger and a face button in the very same frame, Cloud used the button himself, because the game asks for its list button first.

## 1.1.0: when another mod was there first

Mar123 told us the mod stayed off beside a local co-op mod. That mod replaces the first bytes of the function that draws the list, and it does so before ours looks. Ours
searched the game's memory, no longer found the function, and stopped. It now searches the game's file on disk, where nothing is changed, and if it finds
another mod's jump at a function, it runs first and passes the call on. We tested this in the game with a small mod of our own that does the same thing first.
The co-op mod itself didn't start on the Epic version, so we haven't seen the two together.

## What we tested

Claude played the Epic version from a save with everything unlocked, with a controller and then with the keyboard.

- **Setting:** abilities, spells, items and limit breaks on the new pages, Magnify on and off, deleting, and changing character. The game's own four were
  read from memory before and after: the same. The sets were still there after a restart.
- **Fighting:** all four sets for Cloud, Tifa and Aerith, orders to allies, and Yuffie and Sonon in INTERmission. Haste with Magnify reached the whole party.
- **Turning it off** while the game ran gave the game's own controls back at once.
- **Cost:** under 0.2 ms when you change set, a few millionths of a second in other frames.

The real game corrected us four times. L3 did nothing in the first version. The list's title wasn't where we looked for it. Our button hint was missing on
the limit break row, though the button worked there. And Fire turned grey in a set, which looked like our fault: it is the game's own rule for
a spell with Magnify on and no link to the Magnify Materia.

For 1.1.0 we played it again on the Epic version, with the keyboard and with a controller: taps and holds, casting and choosing a target, while guarding and after an
attack, with an ally knocked out, all three settings, and Yuffie and Sonon.

Not tested: the Steam version, a second player in local co-op, controllers that aren't seen as an Xbox controller, and targeting on the D-pad with L1 held.
