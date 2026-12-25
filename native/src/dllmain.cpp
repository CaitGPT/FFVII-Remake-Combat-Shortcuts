// Combat Shortcuts for FINAL FANTASY VII REMAKE INTERGRADE (CaitGPT/FFVII-Modding#800)
//
//   hold L1                     the game's own four, untouched
//   hold L1 + hold a direction  set 1 (up), 2 (right), 3 (down) or 4 (left)
//   L1 + a quick D-pad tap      still reaches the game when the direction is let go
//   L3 (or U) while L1 is held  Magnify on or off for the shortcuts shown, until L1 is let go
//   hold L2 or R2 (no menu)     that ally's shortcut list, or set 5 or 6 of the character in play (TriggerHold); a tap opens the ally's command menu, as before
//   Battle Settings             R1 shows the next set; everything else on that screen works on the set shown
//
// How: the game builds its shortcut entries from the save in one function (Rebuild). For a set, the ids and Magnify marks are put
// there for the length of that one call and taken out straight after, on the same thread, so the save never keeps them. Battle Settings
// reads and changes shortcuts through three functions; while a set is shown there, those work on the mod's own file instead.
#include <Windows.h>
#include <intrin.h>
#include <atomic>
#include <condition_variable>
#include <cstdarg>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>

#include "detour.hpp"
#include "logic.hpp"
#include "sites.hpp"
#include "store.hpp"

namespace CSR
{
    constexpr const char* Version = "1.1.0";
    std::filesystem::path dir;

    // ---- Log, written by its own thread ----
    std::mutex log_mutex;
    std::condition_variable log_wake;
    std::deque<std::string> log_lines;
    void LogF(const char* fmt, ...)
    {
        char b[900]; SYSTEMTIME t; GetSystemTime(&t);
        const int n = std::snprintf(b, sizeof b, "%02d:%02d:%02d.%03dZ ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
        va_list a; va_start(a, fmt); std::vsnprintf(b + n, sizeof b - n, fmt, a); va_end(a);
        { std::lock_guard g(log_mutex); if (log_lines.size() > 4096) return; log_lines.emplace_back(b); }
        log_wake.notify_one();
    }
    std::atomic<bool> details{false};               // Log = 1: every button and every set shown in battle
    template <class... A> void DetailF(const char* fmt, A... a) { if (details) LogF(fmt, a...); }
    void LogWriter()
    {
        for (;;) {
            std::deque<std::string> batch;
            { std::unique_lock l(log_mutex); log_wake.wait(l, [] { return !log_lines.empty(); }); batch.swap(log_lines); }
            std::ofstream f(dir / "CombatShortcuts.log", std::ios::app);
            for (const auto& s : batch) f << s << "\n";
        }
    }
    int64_t Ticks() { LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart; }
    int64_t Micro(int64_t ticks) { static const int64_t f = [] { LARGE_INTEGER q; QueryPerformanceFrequency(&q); return q.QuadPart; }(); return ticks * 1000000 / f; }

    // ---- shortcuts.txt and CombatShortcuts.ini ----
    Store store;                                    // read before the hooks go in; the game thread's alone after that
    std::atomic<bool> on{false};
    std::atomic<char> magnify_key{0};
    std::atomic<Hold> hold{Hold::Off};
    std::string ReadAll(const wchar_t* name)
    {
        std::ifstream f(dir / name, std::ios::binary);
        std::ostringstream o; o << f.rdbuf();
        return o.str();
    }
    std::mutex save_mutex;
    std::condition_variable save_wake;
    std::string save_text;
    void SaveSoon()                                 // written by the watching thread, so the game never waits for the disk
    {
        { std::lock_guard g(save_mutex); save_text = store.Write(); }
        save_wake.notify_one();
    }
    void SaveNow(const std::string& text)           // a whole new file, then swapped in
    {
        const auto to = dir / L"shortcuts.txt", tmp = dir / L"shortcuts.tmp";
        bool ok;
        { std::ofstream f(tmp, std::ios::binary | std::ios::trunc); f << text; f.close(); ok = !f.fail(); }
        ok = ok && MoveFileExW(tmp.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
        LogF(ok ? "shortcuts.txt saved" : "shortcuts.txt could NOT be saved (%lu)", GetLastError());
    }

    // ---- The game ----
    using InputFn = void (*)(uint8_t* menu);
    using RebuildFn = void (*)(uint8_t* page, uint64_t);
    using KeyFn = bool (*)(const void* key, void* controller);
    InputFn input{}; RebuildFn rebuild{}; KeyFn pressed{}, held{};
    Sites sites; Detour::Page page; Detour::Hook hooks[9];

    // The game thread only, from here on
    Logic logic;
    AllyHold ally;
    int ally_took = 0;                              // the side whose press was taken from the game in this frame
    bool ally_idle = false;
    const void* list_key = nullptr;                 // the game's own shortcut button, while Input runs
    bool in_input = false, l1 = false;
    uint8_t* input_menu = nullptr;                  // the menu Input runs for
    void* controller = nullptr; bool have_controller = false;
    uint8_t* last_page = nullptr;
    uint64_t last_arg = 0;
    uint8_t* own_menu = nullptr;                    // the game's own combat menu; a co-op mod makes one more for each further player
    DWORD game_thread = 0;

    template <class T> T& At(void* p, size_t o) { return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + o); }

    // The save's block, or null while there is none or while the game uses its other, fixed list
    uint8_t* Block()
    {
        uint8_t* state = *reinterpret_cast<uint8_t**>(sites.save);
        uint8_t* r = state ? At<uint8_t*>(state, 0xB6D80) : nullptr;
        return r && !At<uint8_t>(r, 0x3E88) ? At<uint8_t*>(r, 0x3E60) : nullptr;
    }
    // Is this an ability Magnify works on? The game's own check, as its Battle Settings uses it.
    bool CanMagnify(int32_t id)
    {
        if (!id) return false;
        const uint64_t* name = reinterpret_cast<const uint64_t* (*)(int32_t)>(sites.id_name)(id);
        return name && reinterpret_cast<bool (*)(uint64_t)>(sites.can_magnify)(*name);
    }
    // Build the list at `p` with the set shown, by `build`
    void Build(uint8_t* p, uint64_t arg, RebuildFn build)
    {
        uint8_t* block = (logic.shown || logic.flip_shown) && GetCurrentThreadId() == game_thread ? Block() : nullptr;
        if (!block) return build(p, arg);
        uint8_t* own = block + 0xEC30;
        uint8_t kept[Members * 0x30];
        memcpy(kept, own, sizeof kept);
        for (int m = 0; m < Members; ++m)
            for (int i : Rows) {
                uint8_t* r = own + m * 0x30;
                if (logic.shown) { r[i] = 0; At<int32_t>(r, 0x18 + i * 4) = store.id[m][logic.shown][i]; r[0x12 + i] = store.magnify[m][logic.shown][i]; }
                if (logic.flip_shown && CanMagnify(At<int32_t>(r, 0x18 + i * 4))) r[0x12 + i] ^= 1;
            }
        build(p, arg);
        memcpy(own, kept, sizeof kept);
    }
    // A co-op mod builds every player's list from its own hook here, and ours leads to it: it must see the game's four, never the set shown
    RebuildFn GameRebuild() { return hooks[0].shared ? reinterpret_cast<RebuildFn>(hooks[0].game) : rebuild; }
    void OnRebuild(uint8_t* p, uint64_t arg)
    {
        if (hooks[0].shared && own_menu && p != own_menu + 0x38) return rebuild(p, arg);
        last_page = p; last_arg = arg;
        if (!hooks[0].shared) return Build(p, arg, rebuild);
        rebuild(p, arg);
        if (logic.shown || logic.flip_shown) Build(p, arg, GameRebuild());
    }

    // ---- Texts and widgets ----
    struct Str { wchar_t* data = nullptr; int32_t num = 0, max = 0; bool Empty() const { return !data || num <= 1; } };
    Str Copy(const std::wstring& s)                 // in the game's memory, so the game can free it
    {
        const Str from{const_cast<wchar_t*>(s.c_str()), int32_t(s.size() + 1), int32_t(s.size() + 1)};
        Str to; reinterpret_cast<Str* (*)(Str*, const Str*)>(sites.copy)(&to, &from);
        return to;
    }
    void Put(Str& to, const std::wstring& s)
    {
        wchar_t* old = to.data;
        to = Copy(s);
        if (old) reinterpret_cast<void (*)(void*)>(sites.release)(old);
    }
    std::wstring Text(const std::wstring& id)       // "$id" in the game's language
    {
        const Str from{const_cast<wchar_t*>(id.c_str()), int32_t(id.size() + 1), int32_t(id.size() + 1)}, language;
        alignas(16) uint8_t out[0x100]{};
        reinterpret_cast<void* (*)(void*, const Str*, const Str*)>(sites.localise)(out, &from, &language);
        Str& s = At<Str>(out, 0);
        const std::wstring text = s.Empty() ? L"" : std::wstring(s.data, s.num - 1);
        if (s.data) reinterpret_cast<void (*)(void*)>(sites.release)(s.data);
        return text;
    }
    // The title of the shortcut list: the open set's direction behind the game's own word
    void ShowTitle(uint8_t* p, int set)
    {
        static int32_t owner = -1, serial = 0;
        static uint8_t* title = nullptr;
        static std::wstring own;
        const int32_t i = At<int32_t>(p, 0x68), n = At<int32_t>(p, 0x6C);
        const uint8_t* objects = *reinterpret_cast<uint8_t**>(sites.objects);
        if (i < 0 || !n || !objects || i >= *reinterpret_cast<int32_t*>(sites.objects + 12)) return;
        const uint8_t* entry = objects + size_t(i) * 24;
        uint8_t* widget = *reinterpret_cast<uint8_t* const*>(entry);
        if (!widget || *reinterpret_cast<const int32_t*>(entry + 16) != n || (*reinterpret_cast<const uint32_t*>(entry + 8) & 0x30000000)) return;
        if (i != owner || n != serial) {
            owner = i; serial = n;
            uint8_t* tree = At<uint8_t*>(widget, 0x198);
            title = tree ? reinterpret_cast<uint8_t* (*)(void*, uintptr_t)>(sites.find_widget)(tree, sites.title_name) : nullptr;
            if (title && !reinterpret_cast<bool (*)(void*)>(sites.is_text)(title)) title = nullptr;
            own = Text(L"$menu_commandmenu_0000_0001");
            LogF("the list's title: %s", title ? "found" : "NOT found");
        }
        if (title) reinterpret_cast<void (*)(void*, const wchar_t*)>(sites.set_text)(title, set ? (own + L"  " + Directions[set]).c_str() : L"$menu_commandmenu_0000_0001");
    }

    // ---- Battle Settings ----
    using AbilityFn = uint64_t* (*)(uint64_t* out, uint8_t member, uint8_t place);
    using MagnifyFn = bool (*)(uint8_t member, uint8_t place);
    using SetFn = void (*)(uint8_t member, uint8_t place, int32_t id, uint64_t, bool magnify);
    using FocusFn = void (*)(uint8_t* screen, int row);
    using OpenFn = void (*)(uint8_t* screen);
    using KeyDownFn = void* (*)(uint8_t* screen, void* reply, void* geometry, uint8_t* event);
    AbilityFn ability{}; MagnifyFn magnify{}; SetFn set_one{}; FocusFn focus{}; OpenFn open_screen{}; KeyDownFn key_down{};
    int setup_set = 0;                              // the set the screen shows; 0 = the game's own four

    bool Ours(uint8_t m, uint8_t p) { return setup_set && m < Members && p < Places; }
    uint64_t* OnAbility(uint64_t* out, uint8_t m, uint8_t p)
    {
        uint8_t* block = Ours(m, p) ? Block() : nullptr;
        if (!block) return ability(out, m, p);
        int32_t& id = At<int32_t>(block, 0xEC48 + m * 0x30 + p * 4);
        const int32_t kept = id;
        id = store.id[m][setup_set][p];
        uint64_t* r = ability(out, m, p);
        id = kept;
        return r;
    }
    bool OnMagnify(uint8_t m, uint8_t p) { return Ours(m, p) ? store.magnify[m][setup_set][p] != 0 : magnify(m, p); }
    void OnSet(uint8_t m, uint8_t p, int32_t id, uint64_t x, bool mag)
    {
        if (!Ours(m, p)) return set_one(m, p, id, x, mag);
        store.id[m][setup_set][p] = id;
        store.magnify[m][setup_set][p] = id && mag;
        LogF("set %d, member %d, place %d: ability %d%s", setup_set, m, p, id, mag ? ", Magnify" : "");
        SaveSoon();
    }
    // What the button hints and the help say on the shortcuts and the limit break, which stays the same in every set. A text that starts with "$" is the game's, not changed yet.
    void Hints(uint8_t* screen)
    {
        const int row = At<int>(screen, 0x47C);
        if (!on || row < 0 || row > 4) return;
        Str& guide = At<Str>(screen, 0x520);
        Str& help = At<Str>(screen, 0x530);
        if (guide.Empty() || guide.data[0] == L'$') {
            const std::wstring hint = NextHint(Text(L"$mainmenu_guide_0011_0001"));
            Put(guide, guide.Empty() ? hint : Text(guide.data) + L"  " + hint);
        }
        if (setup_set && row < 4 && !help.Empty() && help.data[0] == L'$') Put(help, RowHelp(Text(help.data), setup_set, row));
    }
    void OnFocus(uint8_t* screen, int row) { focus(screen, row); Hints(screen); }
    // The screen keeps its own Magnify marks (member -> place -> mark) and turns those around when L1 is pressed
    void Marks(uint8_t* screen)
    {
        uint8_t* members = At<uint8_t*>(screen, 0x540);
        if (!members || At<int>(screen, 0x574)) return;             // free places in the table: it is not laid out as expected
        for (int i = 0; i < At<int>(screen, 0x548); ++i) {
            uint8_t* e = members + i * 0x60;
            uint8_t* places = At<uint8_t*>(e, 8);
            if (e[0] >= Members || !places || At<int>(e, 0x3C)) continue;
            for (int k = 0; k < At<int>(e, 0x10); ++k)
                if (uint8_t* x = places + k * 12; x[0] < Places) x[1] = OnMagnify(e[0], x[0]);
        }
    }
    void Show(uint8_t* screen, int set)
    {
        static Str own[4], made[Sets + 1][4];
        Str* labels = reinterpret_cast<Str*>(sites.labels);
        if (!own[0].data) for (int r = 0; r < 4; ++r) own[r] = labels[r];
        for (int r = 0; r < 4; ++r) {
            if (set && !made[set][r].data) made[set][r] = Copy(RowLabel(set, r));
            labels[r] = set ? made[set][r] : own[r];
        }
        setup_set = set;
        if (!screen) return;
        Marks(screen);
        uint8_t* list = At<uint8_t*>(screen, 0x450);
        uint8_t* rows = list ? At<uint8_t*>(list, 0x7D8) : nullptr;
        if (rows) reinterpret_cast<void (*)(void*)>(sites.refresh)(At<void*>(rows, 0x4F8));
    }
    void OnOpen(uint8_t* screen)
    {
        if (setup_set) Show(nullptr, 0);
        open_screen(screen);
        LogF("Battle Settings opened");
    }
    void Sound()                                    // the one this screen plays when the character changes
    {
        alignas(16) uint8_t s[0x38]{};
        At<void*>(s, 0) = reinterpret_cast<void* (*)()>(sites.sound_owner)();
        At<uint64_t>(s, 8) = *reinterpret_cast<uint64_t*>(sites.sound_name);
        At<int32_t>(s, 0x10) = -1;
        memcpy(s + 0x14, reinterpret_cast<const void*>(sites.sound_data), 16);
        At<float>(s, 0x30) = 1.0f;
        reinterpret_cast<void (*)(void*)>(sites.sound)(s);
    }
    void* OnKeyDown(uint8_t* screen, void* reply, void* geometry, uint8_t* event)
    {
        const uint8_t state = At<uint8_t>(screen, 0x430);       // 1 choosing a character, 2 the rows, 3 and up a list of abilities
        if (on && state == 2 && At<uint64_t>(event, 0x20) == *reinterpret_cast<uint64_t*>(sites.next_key) && !At<uint8_t>(event, 0x10)) {
            const int64_t t = Ticks();
            Show(screen, NextPage(setup_set, hold));
            OnFocus(screen, At<int>(screen, 0x47C));
            Sound();
            DetailF("Battle Settings: set %d shown, %lld us", setup_set, Micro(Ticks() - t));
            reinterpret_cast<void (*)(void*, bool)>(sites.handled)(reply, true);
            return reply;
        }
        void* r = key_down(screen, reply, geometry, event);
        const uint8_t now = At<uint8_t>(screen, 0x430);
        if (now != state) DetailF("Battle Settings: state %d to %d", state, now);
        if (setup_set && (now < 2 || now == 7)) Show(now == 1 ? screen : nullptr, 0);
        else if (now == 2) Hints(screen);
        return r;
    }

    // ---- Battle ----
    // In INTERmission Yuffie's L2 is not an ally's menu, so it stays the game's
    bool AllyFree(int s) { return s != 1 || reinterpret_cast<uint8_t* (*)()>(sites.party)()[0x233] != 5; }
    // Is the shortcut list open at another member than the one in play?
    bool AtAlly(uint8_t* menu) { const int shown = At<int>(menu, 0x30); return shown >= 0 && shown != At<int>(menu, 0x28); }
    bool OnPressed(const void* key, void* c)
    {
        const auto at = reinterpret_cast<uintptr_t>(_ReturnAddress());
        if (in_input) {
            controller = c; have_controller = true;
            const auto k = reinterpret_cast<uintptr_t>(key);
            if (key == list_key) {                              // asked with no menu open, before everything else
                ally_idle = true;
                const bool can = on && hold != Hold::Off && !ally.side && !ally.pass;
                if (can || (ally.side && !ally.held)) for (uintptr_t f : sites.face) if (pressed(reinterpret_cast<const void*>(f), c)) {
                    // Both in one frame: the game takes the shortcut button first, for the character in play. So start here.
                    if (can) for (int s = 1; s <= 2; ++s)
                        if (pressed(reinterpret_cast<const void*>(sites.ally_key[s]), c) && AllyFree(s)) {
                            ally.Press(s, true, GetTickCount64(), true, hold == Hold::Own);
                            ally_took = s;
                            break;
                        }
                    if (ally.side) ally.Early();
                    break;
                }
                if (ally.Force()) return true;
            }
            for (int s = 1; s <= 2; ++s)
                if (k == sites.ally_key[s]) {
                    if (at == sites.ally_asked[s]) {
                        const bool really = pressed(key, c);
                        const bool told = ally.Press(s, really, GetTickCount64(), on && hold != Hold::Off && AllyFree(s), hold == Hold::Own);
                        if (really && !told) ally_took = s;
                        return told;
                    }
                    if (ally_took == s) return false;       // asked again further on in the same frame
                    if (l1 && ally.Next(s, AtAlly(input_menu))) return true;
                    if (ally.Base() && ally.side != s) return false;    // the list is the character's own: no going to an ally
                }
            for (int i = 1; i <= 4; ++i)
                if (k == sites.key[i]) {
                    if (logic.pass == i) return true;
                    if (on && l1) return false;
                }
        }
        return pressed(key, c);
    }
    std::string Entries(uint8_t* p)     // valid, Magnify, disabled and name of each member's four, as the list has them
    {
        std::string s; char b[64];
        uint8_t* rows = At<uint8_t*>(p, 0xE0); const int n = At<int>(p, 0xE8);
        for (int m = 0; rows && m < n && m < 3; ++m) {
            uint8_t* e = At<uint8_t*>(rows, m * 16);
            if (!e || At<int>(rows, m * 16 + 8) < 7) continue;
            std::snprintf(b, sizeof b, " | member %u:", e[4]); s += b;
            for (int i : {4, 5, 2, 3}) { uint8_t* x = e + i * 0x58; std::snprintf(b, sizeof b, " %u%u%u/%x", x[0], x[1], x[2], At<uint32_t>(x, 0x38)); s += b; }
        }
        return s;
    }
    // The game keeps states only for the buttons it uses, and L3 is not one of them (seen 2026-12-23), so its own check never sees L3.
    // Read it from the XInput the game itself loaded. Called only while L1 is held in a fight; true on the frame it goes down.
    bool L3Pressed(bool opened)
    {
        struct State { DWORD packet; WORD buttons; BYTE rest[10]; };
        using GetFn = DWORD(WINAPI*)(DWORD, State*);
        static GetFn get = nullptr;
        static DWORD pad = 0;
        static bool was = false;
        if (!get) {
            if (HMODULE x = GetModuleHandleW(L"xinput1_3.dll")) get = reinterpret_cast<GetFn>(GetProcAddress(x, "XInputGetState"));
            if (!get) return false;
        }
        State st{};
        if (opened) {                       // the pad whose L1, L2 or R2 is held; asking an empty place is slow, so only now
            pad = 4;
            for (DWORD i = 0; i < 4 && pad == 4; ++i) if (get(i, &st) == 0 && ((st.buttons & 0x0100) || st.rest[0] > 30 || st.rest[1] > 30)) pad = i;
            was = true;                     // already down when L1 went down: not a press
        }
        if (pad == 4 || get(pad, &st) != 0) return false;
        const bool down = (st.buttons & 0x0040) != 0, hit = down && !was;
        was = down;
        return hit;
    }
    bool KeyPressed()                               // the keyboard's Magnify, only while the game is in front; called only while L1 is held
    {
        static bool was = false;
        const char k = magnify_key;
        const bool down = k && (GetAsyncKeyState(k) & 0x8000);
        const bool hit = down && !was;
        was = down;
        if (!hit) return false;
        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        return pid == GetCurrentProcessId();
    }
    void OnInput(uint8_t* menu)
    {
        game_thread = GetCurrentThreadId();
        if (hooks[0].shared) {              // the game's own menu asks before any other can exist
            if (!own_menu) { own_menu = menu; DetailF("the game's own menu is at %p", menu); }
            if (menu != own_menu) {
                static bool said = false;
                if (!said) { said = true; LogF("another player's menu at %p: left as it is", menu); }
                return input(menu);
            }
        }
        have_controller = false;
        ally_took = 0; ally_idle = false;
        const uint8_t* keys = At<uint8_t*>(menu, 0x558);
        list_key = keys && At<int>(menu, 0x560) > 1 ? keys + 0x18 : nullptr;
        input_menu = menu;
        in_input = true;
        input(menu);
        in_input = false;
        const int64_t t0 = Ticks();
        const int passed = logic.pass;
        logic.pass = 0;
        const int* a = At<int*>(menu, 0x378);
        const int n = At<int>(menu, 0x380);
        const bool was = l1;
        l1 = have_controller && a && n > 0x18 && a[6] == 1;
        int* table = At<int*>(menu, 0x378);
        // The same with the ally button in one frame: the game has opened the character's list and wants to go on from it
        if (l1 && !was && !ally.side && !ally.pass && on && hold != Hold::Off)
            for (int s = 1; s <= 2; ++s)
                if (table[s + 1] && AllyFree(s) && (table[13] || table[14] || table[15] || table[16])) {
                    ally.Press(s, true, GetTickCount64(), true, hold == Hold::Own);
                    ally_took = s; table[s + 1] = 0;
                    break;
                }
        // On the keyboard 1 to 4 open the list by themselves (the game reads them as its shortcut button held), so the check in OnPressed is not reached
        if (l1 && ally.side && !ally.held) for (int o = 0x34; o <= 0x40; o += 4) if (table[o / 4]) { ally.Early(); break; }
        if (l1 && ally.Drop()) for (int o = 0x34; o <= 0x44; o += 4) if (table[o / 4]) { ally.Keep(o); table[o / 4] = 0; }
        const int base = ally.Base();               // before the step: in the frame it is let go, the list is still up
        if (ally.side || ally.pass) {
            const int side = ally.side, shown = At<int>(menu, 0x30);
            const bool held_was = ally.held, there_was = ally.there;
            AllyFrame g{on && hold != Hold::Off, have_controller, ally_idle || l1, false, l1, AtAlly(menu), GetTickCount64()};
            if (side && have_controller) { const void* k = reinterpret_cast<const void*>(sites.ally_key[side]); g.down = held(k, controller) || (ally_took == side); }
            ally.Step(g);
            if (ally.there && !there_was && !ally.own) table[side + 1] = 0;     // arrived: a press still under way would go past the ally
            if (const int o = ally.Use(); o && l1) { table[o / 4] = 1; DetailF("ally button %d: the early press %X is used", side, o); }
            if (ally.pass) DetailF("ally button %d: a tap, goes to the game", ally.pass);
            else if (side && !ally.side) DetailF("ally button %d: %s", side, there_was ? "let go" : held_was ? (g.down ? "no ally's list" : "let go early") : "dropped");
            else if (ally.held && !held_was) DetailF("ally button %d: held", side);
            else if (ally.there && !there_was) DetailF("ally button %d: list of place %d after %d tries", side, shown, ally.tries);
        }

        static int seen[0x40]{};
        if (details && have_controller && a && n <= 0x40 && memcmp(seen, a, n * 4) != 0) {   // what the menu took from the buttons
            std::string s; char b[24];
            for (int i = 0; i < n; ++i) if (a[i]) { std::snprintf(b, sizeof b, " +%02X=%d", i * 4, a[i]); s += b; }
            memcpy(seen, a, n * 4);
            DetailF("buttons:%s%s", s.empty() ? " none" : s.c_str(), passed ? "  (a tap passed on)" : "");
        }
        static int waiting_was = -1;
        const int waiting = At<int>(menu, 0x534);
        if (waiting != waiting_was) { DetailF("press waiting: %d", waiting); waiting_was = waiting; }

        Frame f{on, l1, {}, {}, false, false, waiting >= 0, GetTickCount64(), base};
        if (l1) {
            for (int i = 1; i <= 4; ++i) {
                const void* k = reinterpret_cast<const void*>(sites.key[i]);
                f.pressed[i] = pressed(k, controller);
                f.down[i] = f.pressed[i] || held(k, controller);
                if (f.pressed[i]) DetailF("L1 held, direction %d down", i);
            }
            const bool stick = L3Pressed(!was), key = KeyPressed();
            f.l3 = stick || key;
            if (f.l3) DetailF("L1 held, Magnify by %s", stick ? "L3" : "key");
            for (int o = 0x34; o <= 0x44; o += 4) if (a[o / 4]) f.shortcut = true;
        }
        const bool apply = logic.Step(f);
        if (logic.pass) DetailF("a quick tap: direction %d goes to the game", logic.pass);
        const int64_t t1 = Ticks();
        if (apply) {
            uint8_t* p = menu + 0x38;
            if (last_page && last_page != p) LogF("NOT applied: the list is at %p, the menu's at %p", last_page, p);
            else {
                Build(p, last_arg, GameRebuild());
                At<int>(menu, 0x168) = -1;      // as the game does after a change: draw the list again
                ShowTitle(p, logic.shown);
                if (details) LogF("shown: set %d%s, %lld us%s", logic.shown, logic.flip_shown ? ", Magnify flipped" : "", Micro(Ticks() - t1), Entries(p).c_str());
            }
        }
        else if (l1 && !was) { if (details) LogF("L1 list opened%s", Entries(menu + 0x38).c_str()); }

        static int64_t sum = 0, most = 0; static int frames = 0;
        const int64_t cost = t1 - t0; sum += cost; if (cost > most) most = cost;
        if (++frames == 3600) { DetailF("cost of 3600 frames without rebuilds: %lld us in all, %lld us at most", Micro(sum), Micro(most)); sum = most = 0; frames = 0; }
    }

    std::string Start()
    {
        const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
        if (std::string e = FindLive(base, sites); !e.empty()) return e;
        held = reinterpret_cast<KeyFn>(sites.held);
        // Pressed last: it runs everywhere, but does nothing of ours until Input is in.
        const struct { uintptr_t at; const char* entry; size_t n; void* mine; void** original; const char* name; } all[] = {
            {sites.rebuild, "48 89 4C 24 08", 5, reinterpret_cast<void*>(&OnRebuild), reinterpret_cast<void**>(&rebuild), "Rebuild"},
            {sites.pressed, "48 83 EC 48 4C 8B C2", 7, reinterpret_cast<void*>(&OnPressed), reinterpret_cast<void**>(&pressed), "Pressed"},
            {sites.input, "40 55 57 48 8D 6C 24 B8", 8, reinterpret_cast<void*>(&OnInput), reinterpret_cast<void**>(&input), "Input"},
            {sites.ability, "48 89 5C 24 10", 5, reinterpret_cast<void*>(&OnAbility), reinterpret_cast<void**>(&ability), "Ability"},
            {sites.magnify, "48 89 5C 24 08", 5, reinterpret_cast<void*>(&OnMagnify), reinterpret_cast<void**>(&magnify), "Magnify"},
            {sites.set, "48 89 5C 24 08", 5, reinterpret_cast<void*>(&OnSet), reinterpret_cast<void**>(&set_one), "Set"},
            {sites.focus, "40 53 55 56 57", 5, reinterpret_cast<void*>(&OnFocus), reinterpret_cast<void**>(&focus), "Focus"},
            {sites.open, "4C 8B DC 55 53", 5, reinterpret_cast<void*>(&OnOpen), reinterpret_cast<void**>(&open_screen), "Open"},
            {sites.key_down, "40 55 53 56 57", 5, reinterpret_cast<void*>(&OnKeyDown), reinterpret_cast<void**>(&key_down), "KeyDown"},
        };
        for (int i = 0; i < 9; ++i)
            if (std::string e = Detour::Install(hooks[i], page, all[i].at, all[i].entry, all[i].n, all[i].mine, all[i].original); !e.empty()) {
                for (auto& h : hooks) Detour::Remove(h);
                return std::string(all[i].name) + ": " + e;
            }
            else if (hooks[i].shared) LogF("%s: another mod uses it too; both run", all[i].name);
        return "";
    }
    void Watch()                                    // the settings, read again when the file changes, and the saving
    {
        std::filesystem::file_time_type was{};
        for (bool first = true;; first = false) {
            std::error_code e;
            const auto t = std::filesystem::last_write_time(dir / "CombatShortcuts.ini", e);
            if (first || (!e && t != was)) {
                was = t;
                const Settings s = ParseSettings(ReadAll(L"CombatShortcuts.ini"));
                on = s.enabled; magnify_key = s.magnify_key; hold = s.hold; details = s.log;
                LogF("settings: %s, Magnify key %c, holding L2/R2: %s", s.enabled ? "on" : "off", s.magnify_key ? s.magnify_key : '-', s.hold == Hold::Off ? "off" : s.hold == Hold::Own ? "own" : "ally");
            }
            std::string text;
            { std::unique_lock l(save_mutex); save_wake.wait_for(l, std::chrono::seconds(1), [] { return !save_text.empty(); }); text.swap(save_text); }
            if (!text.empty()) SaveNow(text);
        }
    }
    // The mod could not start: said once on the screen, from a thread of its own, so the game goes on. Not for a player who switched the mod off.
    void Notice(const std::string& why)
    {
        if (!ParseSettings(ReadAll(L"CombatShortcuts.ini")).enabled) return;
        const bool other = why.find("another mod") != std::string::npos;
        std::wstring text = other ? L"Combat Shortcuts is off, because another mod has changed the same part of the game."
                                  : L"Combat Shortcuts is off, because it didn't find what it needs in this version of the game.";
        text += L"\n\nThe game plays as usual, with its own four shortcuts. Your extra shortcuts are kept.\n\n"
                L"To help us fix it, send us this file and the names of your other mods:\n" + (dir / L"CombatShortcuts.log").wstring() +
                L"\n\nTo stop this message, set Enabled = 0 in CombatShortcuts.ini, in the same folder.";
        std::thread([text] { MessageBoxW(nullptr, text.c_str(), L"Combat Shortcuts", MB_OK | MB_ICONINFORMATION | MB_TOPMOST | MB_SETFOREGROUND); }).detach();
    }
    bool started = false;
}

// Called by Lua as a C function; takes and returns nothing. A second call (a Lua reload) does nothing.
extern "C" __declspec(dllexport) int cs_start(void*)
{
    using namespace CSR;
    if (started) return 0;
    started = true;
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&cs_start), &self);
    wchar_t p[1024]; GetModuleFileNameW(self, p, 1024);
    dir = std::filesystem::path(p).parent_path();
    std::thread(LogWriter).detach();
    LogF("Combat Shortcuts (Remake) %s", Version);
    std::string ignored;
    const int places = store.Read(ReadAll(L"shortcuts.txt"), ignored);
    LogF("shortcuts.txt: %d places%s%.500s", places, ignored.empty() ? "" : "; not understood: ", ignored.c_str());
    const std::string why = Start();
    LogF(why.empty() ? "ready: 9 hooks in" : "off: %s", why.c_str());
    if (why.empty()) std::thread(Watch).detach();
    else Notice(why);
    return 0;
}
BOOL APIENTRY DllMain(HMODULE, DWORD, LPVOID) { return TRUE; }
