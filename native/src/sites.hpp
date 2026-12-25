// Combat Shortcuts (Remake): the places in the game this mod uses, found by pattern. Nothing here is a fixed address.
#pragma once
#include <string>
#include "scan.hpp"

namespace CSR
{
    struct Sites
    {
        uintptr_t input = 0;        // the combat menu reads its buttons (once a frame)
        uintptr_t rebuild = 0;      // the combat menu builds the shortcut entries of the party from the save
        uintptr_t pressed = 0;      // (key, controller): did this key go down this frame
        uintptr_t held = 0;         // (key, controller): is it held
        uintptr_t save = 0;         // where the pointer to the game's state is kept
        uintptr_t key[5]{};         // up, right, down, left at 1 to 4
        uintptr_t ally_key[3]{};    // the ally on the left and on the right (L2, R2) at 1 and 2
        uintptr_t ally_asked[3]{};  // where Input goes on after asking for them with no menu open
        uintptr_t face[4]{};        // the four shortcut buttons, as the open list reads them
        uintptr_t party = 0;        // (): the party; the character in play at +233
        // the Battle Settings screen
        uintptr_t ability = 0;      // (out name, member, place): the shortcut as the screen shows it
        uintptr_t magnify = 0;      // (member, place): its Magnify mark
        uintptr_t set = 0;          // (member, place, id, -, Magnify): change one
        uintptr_t focus = 0;        // (screen, row): the cursor moved to a row; fills the help and the button hints
        uintptr_t open = 0;         // (screen): the screen opens
        uintptr_t key_down = 0;     // (screen, reply, geometry, key event)
        uintptr_t can_magnify = 0;  // (ability name): is it one Magnify works on
        uintptr_t id_name = 0;      // (id): where the ability's name is kept
        uintptr_t refresh = 0;      // (list): draw its rows again
        uintptr_t handled = 0;      // (reply, true)
        uintptr_t sound_owner = 0, sound = 0, sound_name = 0, sound_data = 0;   // the sound of changing character on that screen
        uintptr_t next_key = 0;     // the name of R1
        uintptr_t labels = 0;       // the texts of the four rows
        // texts and widgets
        uintptr_t localise = 0;     // (out, id, language): an "$id" to its text
        uintptr_t copy = 0;         // (out, text): a copy the game can free
        uintptr_t release = 0;      // (memory)
        uintptr_t find_widget = 0;  // (widget tree, name)
        uintptr_t is_text = 0;      // (widget)
        uintptr_t set_text = 0;     // (text widget, text)
        uintptr_t title_name = 0;   // the name of the shortcut list's title
        uintptr_t objects = 0;      // the game's table of objects: the pointer; the count is 12 bytes on
    };
    inline constexpr const char* Input = "40 55 57 48 8D 6C 24 B8 48 81 EC 48 01 00 00 48 8B F9 E8 ?? ?? ?? ?? 48 85 C0 0F 84 ?? ?? ?? ?? 48 83 3D";
    inline constexpr const char* Rebuild = "48 89 4C 24 08 53 55 56 57 41 55 41 56 48 83 EC 68 83 B9 E8 00 00 00 00 4C 8B F1 0F 85 ?? ?? ?? ?? 48 8D B9 E0 00 00 00";
    // set a shortcut: (member, place, id, ..., Magnify)
    inline constexpr const char* Save = "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 48 8B 05 ?? ?? ?? ?? 41 8B F0 0F B6 DA 0F B6 F9 48 85 C0 75";
    // in Input: left, right (left out when they switch targets), up, down
    inline constexpr const char* Pad = "49 8B D6 48 8D 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 84 C0 74 05 41 8B DD EB 15 49 8B D6 48 8D 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 84 C0 41 0F 45 DC "
                                       "49 8B D6 48 8D 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 84 C0 74 05 41 8B DD EB 1C 49 8B D6 48 8D 0D";
    // the first key read with "is it held" in Input
    inline constexpr const char* Held = "48 8B D6 48 8D 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 84 C0 74 0B 48 8B 87 78 03 00 00 44 89 60 64";
    inline constexpr const char* Ability = "48 89 5C 24 10 48 89 6C 24 18 56 41 56 41 57 48 83 EC 20 41 0F B6 D8 44 0F B6 FA 4C 8B F1 E8 ?? ?? ?? ?? 48 8B A8 80 6D 0B 00";
    inline constexpr const char* Magnify = "48 89 5C 24 08 57 48 83 EC 20 0F B6 DA 0F B6 F9 E8 ?? ?? ?? ?? 40 80 FF 08 72 0F 32 C0 24 01";
    inline constexpr const char* Focus = "40 53 55 56 57 41 54 41 56 41 57 48 83 EC 30 80 B9 92 05 00 00 00 48 8B F9 48 63 EA 48 8D 54 24 70 89 A9 7C 04 00 00";
    inline constexpr const char* Open = "4C 8B DC 55 53 56 41 56 41 57 49 8D AB ?? ?? ?? ?? 48 81 EC ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 85 ?? ?? ?? ?? 33 F6 C6 81 30 04 00 00 00";
    inline constexpr const char* KeyDown = "40 55 53 56 57 41 55 41 56 48 8D 6C 24 E8 48 81 EC 18 01 00 00 49 8B 59 30 4D 8B E9 49 8B 41 20 4C 8B F2 4C 89 44 24 70";
    // the screen draws a row's label: table + row * 16, copied
    inline constexpr const char* Labels = "4C 63 7C 24 40 48 8D 05 ?? ?? ?? ?? 49 8B D7 48 8D 8D ?? ?? ?? ?? 48 C1 E2 04 48 03 D0 E8";
    inline constexpr const char* Localise = "40 55 53 56 57 41 54 48 8D 6C 24 C9 48 81 EC D0 00 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 45 17 49 63 78 08 45 33 E4";
    // the shortcut list is made: its title gets its text
    inline constexpr const char* Title = "84 C0 48 8B CE 0F 94 C2 E8 ?? ?? ?? ?? 48 8B 8F 98 01 00 00 48 8D 15 ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8B D8 48 85 C0 74 1B 48 8B C8 E8 ?? ?? ?? ?? "
                                         "84 C0 74 0F 48 8D 15 ?? ?? ?? ?? 48 8B CB E8";
    // the shortcut list is drawn: its widget from the place and number at page + 28
    inline constexpr const char* Objects = "45 8B 46 2C 45 33 E4 44 88 7C 24 30 45 85 C0 74 38 49 63 46 28 85 C0 78 30 3B 05 ?? ?? ?? ?? 7D 28 48 8D 0C 40 48 8B 05";

    // `memory`: the address of a byte of the game, for reading (the tests pass a mapped file)
    inline uintptr_t Rel(uintptr_t at, int disp, int length)
    {
        int32_t d; memcpy(&d, reinterpret_cast<const void*>(at + disp), 4);
        return at + length + d;
    }
    inline std::string Find(uintptr_t base, Sites& s)
    {
        const char* p[] = {Input, Rebuild, Save, Pad, Held, Ability, Magnify, Focus, Open, KeyDown, Labels, Localise, Title, Objects};
        const char* n[] = {"Input", "Rebuild", "Save", "Pad", "Held", "Ability", "Magnify", "Focus", "Open", "KeyDown", "Labels", "Localise", "Title", "Objects"};
        constexpr int N = 14;
        uintptr_t at[N]; int counts[N];
        Scan::UniqueInTextAll(base, p, N, at, counts);
        for (int i = 0; i < N; ++i) if (counts[i] != 1) return std::string(n[i]) + " matched " + std::to_string(counts[i]) + " times";
        s.input = at[0]; s.rebuild = at[1];
        if (at[3] < s.input || at[3] > s.input + 0x1000 || at[4] < s.input || at[4] > s.input + 0x1000) return "the pad part is not in Input";
        s.save = Rel(at[2] + 15, 3, 7);
        s.key[4] = Rel(at[3] + 3, 3, 7);
        s.key[2] = Rel(at[3] + 27, 3, 7);
        s.key[1] = Rel(at[3] + 48, 3, 7);
        s.key[3] = Rel(at[3] + 72, 3, 7);
        s.pressed = Rel(at[3] + 10, 1, 5);
        s.held = Rel(at[4] + 10, 1, 5);
        for (int i : {34, 55}) if (Rel(at[3] + i, 1, 5) != s.pressed) return "the pad keys are read in different ways";

        const uintptr_t right = Scan::FirstIn(s.input, 0x1000, "84 C0 74 55 44 39 AF A0 03 00 00 74 ??");
        const uintptr_t left = Scan::FirstIn(s.input, 0x1000, "84 C0 0F 84 ?? ?? ?? ?? 44 38 AF 7C 02 00 00 0F 84 ?? ?? ?? ?? E8 ?? ?? ?? ?? 80 B8 33 02 00 00 05");
        if (!left || !right || Rel(left - 5, 1, 5) != s.pressed || Rel(right - 5, 1, 5) != s.pressed) return "the ally buttons were not found";
        s.ally_asked[1] = left; s.ally_asked[2] = right;
        s.ally_key[1] = Rel(left - 12, 3, 7); s.ally_key[2] = Rel(right - 12, 3, 7);
        s.party = Rel(left + 21, 1, 5);
        const char* faces[4] = {"48 8B 87 78 03 00 00 44 89 60 34", "48 8B 87 78 03 00 00 44 89 60 38", "48 8B 87 78 03 00 00 44 89 60 3C", "48 8B 87 78 03 00 00 44 89 60 40"};
        for (int i = 0; i < 4; ++i) {
            const uintptr_t f = Scan::FirstIn(s.input, 0x1000, faces[i]);
            if (!f || Rel(f - 9, 1, 5) != s.pressed) return "the shortcut buttons were not found";
            s.face[i] = Rel(f - 16, 3, 7);
        }

        s.set = at[2]; s.ability = at[5]; s.magnify = at[6]; s.focus = at[7]; s.open = at[8]; s.key_down = at[9]; s.localise = at[11];
        s.labels = Rel(at[10] + 5, 3, 7);
        s.copy = Rel(at[10] + 29, 1, 5);
        s.title_name = Rel(at[12] + 20, 3, 7);
        s.find_widget = Rel(at[12] + 27, 1, 5);
        s.is_text = Rel(at[12] + 43, 1, 5);
        s.set_text = Rel(at[12] + 62, 1, 5);
        s.objects = Rel(at[13] + 37, 3, 7);
        if (Rel(at[13] + 25, 2, 6) != s.objects + 12) return "the object table is laid out differently";

        // parts inside those functions
        const uintptr_t name = Scan::FirstIn(s.ability, 0x180, "48 8B 8D 60 3E 00 00 8B 0C 31 E8 ?? ?? ?? ?? 48 8B 18");
        const uintptr_t can = Scan::FirstIn(s.focus, 0x5A0, "48 8B 4C 24 70 E8 ?? ?? ?? ?? 84 C0 74 ?? 48 81 C7 20 05 00 00");
        const uintptr_t free = Scan::FirstIn(s.localise, 0x340, "48 8B 4D 97 48 85 C9 74 05 E8 ?? ?? ?? ?? 48 8B C3 48 8B 4D 17 48 33 CC");
        const uintptr_t again = Scan::FirstIn(s.key_down, 0xD40, "48 8B 86 50 04 00 00 48 8B 88 D8 07 00 00 48 85 C9 74 0C 48 8B 89 F8 04 00 00 E8");
        const uintptr_t change = Scan::FirstIn(s.key_down, 0xD40, "83 BE 70 04 00 00 01 0F 8E ?? ?? ?? ?? 80 BE 30 04 00 00 02 0F 85 ?? ?? ?? ?? 0F 28 05");
        const uintptr_t l2 = Scan::FirstIn(s.key_down, 0xD40, "49 8B 4D 20 48 89 45 D8 49 8B 45 30 48 89 4D D0 48 89 45 E0 48 85 C0 74 03 FF 40 08 48 3B 0D");
        const uintptr_t done = Scan::FirstIn(s.key_down, 0xD40, "B2 01 49 8B CE E8");
        if (!name || !can || !free || !again || !change || !l2 || !done) return "a part of the Battle Settings screen was not found";
        const uintptr_t play = Scan::FirstIn(change, 0x80, "E8 ?? ?? ?? ?? 48 89 45 80 48 8D 4D 80 48 8B 05 ?? ?? ?? ?? 41 BF FF FF FF FF 48 89 45 88 44 89 7D 90 E8");
        if (!play) return "the sound of the Battle Settings screen was not found";
        s.id_name = Rel(name + 10, 1, 5);
        s.can_magnify = Rel(can + 5, 1, 5);
        s.release = Rel(free + 9, 1, 5);
        s.refresh = Rel(again + 26, 1, 5);
        s.handled = Rel(done + 5, 1, 5);
        s.sound_data = Rel(change + 26, 3, 7);
        s.sound_owner = Rel(play, 1, 5);
        s.sound_name = Rel(play + 13, 3, 7);
        s.sound = Rel(play + 34, 1, 5);
        s.next_key = Rel(l2 + 28, 3, 7) - 0x18;     // the keys lie L1, R1, L2, R2, 18 bytes each
        return "";
    }

    // The places in the running game at `live`: looked up in its EXE on disk, or in memory if that can't be read
    inline std::string FindLive(uintptr_t live, Sites& s)
    {
        const Scan::Clean clean(live);
        if (!clean.base) return Find(live, s);
        if (std::string e = Find(clean.base, s); !e.empty()) return e;
        static_assert(sizeof(Sites) % sizeof(uintptr_t) == 0);
        auto* at = reinterpret_cast<uintptr_t*>(&s);            // Sites holds addresses only
        for (size_t i = 0; i < sizeof(Sites) / sizeof(uintptr_t); ++i) if (at[i]) at[i] += live - clean.base;
        return "";
    }
}
