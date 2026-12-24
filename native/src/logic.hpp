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
            if (wanted == shown && flip == flip_shown) return false;
            if (f.waiting) return false;
            // let go in the same frame as a press: the press meant what was on screen
            if (f.shortcut && !wanted && shown) return false;
            shown = wanted;
            flip_shown = flip;
            return true;
        }
    };
}
