// Combat Shortcuts (Remake): which set is shown, decided once per frame. No game calls, so the tests run it as it is.
#pragma once
#include <cstdint>

namespace CSR
{
    struct Frame
    {
        bool on;            // mode "sets"
        bool l1;            // the game says the shortcut list is held open
        bool pressed[5];    // 1 up, 2 right, 3 down, 4 left: went down this frame
        bool down[5];       // is down (this includes the frame it went down)
        bool l3;            // went down this frame
        bool shortcut;      // the game took a shortcut press this frame
        bool waiting;       // an earlier press is still waiting to be used: the game reads its slot only then
        uint64_t now;       // milliseconds
        int base = 0;       // the set without a direction: 0 the game's own four, 5 or 6 while L2 or R2 holds the list open for the character in play
    };
    struct Logic
    {
        static constexpr uint64_t Tap = 200;
        int wanted = 0, shown = 0;          // the set, 0 = the game's own four
        bool flip = false, flip_shown = false;
        bool used = false;                  // a shortcut was pressed while the direction was held
        uint64_t since = 0;
        int pass = 0;                       // a direction the game is to see as pressed next frame

        // True when the list must be rebuilt now, before the game looks up this frame's press.
        bool Step(const Frame& f)
        {
            if (!f.on || !f.l1) { wanted = 0; flip = false; }
            else {
                for (int i = 1; i <= 4; ++i) if (f.pressed[i]) { wanted = i; since = f.now; used = false; }
                if (f.shortcut) used = true;
                if (wanted && !f.down[wanted]) {
                    if (!used && f.now - since < Tap) pass = wanted;
                    wanted = 0;
                }
                if (f.l3) flip = !flip;
            }
            const int target = wanted ? wanted : f.on && f.l1 ? f.base : 0;
            if (target == shown && flip == flip_shown) return false;
            if (f.waiting) return false;
            // let go in the same frame as a press: the press meant what was on screen
            if (f.shortcut && !wanted && shown) return false;
            shown = target;
            flip_shown = flip;
            return true;
        }
    };

    // Hold an ally's button (1 = L2, 2 = R2) for that ally's shortcut list, or for another set of the character in play; a tap goes on to the game, which opens the ally's command menu.
    // The game reads the button at one place while no menu is open; only there a press is taken from it.
    struct AllyFrame
    {
        bool on;            // the setting
        bool alive;         // the menu read its buttons this frame
        bool idle;          // ... with no menu open: it asked for the shortcut button
        bool down;          // the button of the side in question is down
        bool open;          // the list is open
        bool at_ally;       // it shows somebody else than the character in play
        uint64_t now;
    };
    struct AllyHold
    {
        static constexpr uint64_t Tap = Logic::Tap;
        static constexpr int Tries = 20;    // frames for the list to reach the ally; without one it closes again
        int side = 0;
        bool held = false;                  // long enough: the list is held open
        bool own = false;                   // for the character in play: no ally to go to
        bool there = false;                 // the right list is up, so shortcuts count
        int tries = 0;
        uint64_t since = 0;
        int pass = 0;                       // a tap the game is to see next frame
        int kept = 0;                       // a shortcut pressed before the ally's list was up: used as soon as it is

        // The game asks for a press where it would open the ally's command menu. What does it get?
        bool Press(int s, bool really, uint64_t now, bool take, bool for_own = false)
        {
            if (pass == s) return true;
            if (!really || !take) return really;
            if (!side) { side = s; since = now; held = there = false; tries = kept = 0; own = for_own; }
            return false;
        }
        void Early() { if (side && !held) { held = true; there = own; } }         // a shortcut button within the tap time: not a tap any more
        void Keep(int press) { kept = press; }
        int Use() { const int k = there ? kept : 0; if (k) kept = 0; return k; }
        bool Force() const { return held; }                                     // "the shortcut button is down"
        // "the ally button went down", once the list is open and until it is at an ally: one press too many goes on to the next one
        bool Next(int s, bool at_ally) const { return held && !there && !at_ally && tries > 0 && side == s; }
        bool Drop() const { return held && !there; }                            // shortcuts pressed now would be the character's own
        void Step(const AllyFrame& f)
        {
            pass = 0;
            if (!side) return;
            if (!f.on || !f.alive) { Clear(); return; }
            if (!held) {
                if (!f.idle) Clear();
                else if (!f.down) { const int s = side; Clear(); pass = s; }
                else if (f.now - since >= Tap) { held = true; there = own; }
                return;
            }
            if (!f.down && (there || !kept)) { Clear(); return; }
            if (there || !f.open) return;
            if (f.at_ally) there = true;
            else if (++tries > Tries) Clear();
        }
        int Base() const { return held && own ? 4 + side : 0; }                  // the set it holds open
        void Clear() { side = 0; held = there = false; tries = kept = 0; }
    };
}
