// Offline tests: the button logic, the hook, and the patterns against the game's executable (paths as arguments).
#include <Windows.h>
#include <cstdio>
#include "../native/src/detour.hpp"
#include "../native/src/logic.hpp"
#include "../native/src/sites.hpp"
#include "../native/src/store.hpp"
using namespace CSR;
int bad = 0;
#define CHECK(x) do { if (!(x)) { ++bad; printf("FAILED line %d: %s\n", __LINE__, #x); } } while (0)

struct Play
{
    Logic l; uint64_t t = 1000; bool l1 = true, on = true; int dir = 0, before = 0, base = 0;
    bool Frame_(bool shortcut = false, bool waiting = false, bool l3 = false)
    {
        Frame f{on, l1, {}, {}, l3, shortcut, waiting, t += 16, base};
        if (dir) { f.down[dir] = true; f.pressed[dir] = dir != before; }
        before = dir;
        l.pass = 0;
        return l.Step(f);
    }
    void Wait(int n) { while (n--) Frame_(); }
};
struct Ally
{
    AllyHold h; uint64_t t = 1000; int side = 0, before = 0, frames_open = 0, place = -1; bool on = true, idle = true, alive = true, party = true, own = false; int menus = 0, moves = 0;
    void Frame_()                                                                                               // the game: the list opens a frame late, then an ally press moves on
    {
        t += 16;
        const bool really = side && side != before; before = side;
        bool open = false;
        if (idle && alive) {
            if (h.Force()) { open = true; ++frames_open; for (int s = 1; s <= 2; ++s) if (frames_open > 2 && party && h.Next(s, place > 0)) { place = s; ++moves; } if (place < 0) place = 0; }
            else for (int s = 1; s <= 2; ++s) if (h.Press(s, really && s == side, t, on, own)) ++menus;
        }
        if (!open) { frames_open = 0; place = -1; }
        h.Step({on, alive, idle, side != 0, open, place > 0, t});
    }
    void Wait(int n) { while (n--) Frame_(); }
};
__declspec(noinline) int Twice(int x) { volatile int y = x; return y * 2; }

int main(int argc, char** argv)
{
    { Play p; p.dir = 1; CHECK(p.Frame_()); CHECK(p.l.shown == 1); p.Wait(30); CHECK(p.l.shown == 1);          // hold up, then let go
      p.dir = 0; CHECK(p.Frame_()); CHECK(p.l.shown == 0); CHECK(p.l.pass == 0); }                              // a long hold passes nothing on
    { Play p; p.dir = 3; p.Wait(5); p.dir = 0; p.Frame_(); CHECK(p.l.pass == 3); p.Frame_(); CHECK(p.l.pass == 0); }   // a quick tap, once
    { Play p; p.dir = 3; p.Wait(3); p.Frame_(true); p.dir = 0; p.Frame_(); CHECK(p.l.pass == 0); }             // used: nothing passed on
    { Play p; p.dir = 2; p.Wait(5); p.dir = 0; CHECK(!p.Frame_(true)); CHECK(p.l.shown == 2); CHECK(p.l.pass == 0);   // press and release in one frame
      CHECK(!p.Frame_(false, true)); CHECK(p.l.shown == 2); CHECK(p.Frame_()); CHECK(p.l.shown == 0); }        // the set stays until the press is used
    { Play p; p.dir = 4; CHECK(p.Frame_(true)); CHECK(p.l.shown == 4); }                                       // direction and press in one frame: that set
    { Play p; p.dir = 1; p.Wait(4); p.Frame_(true); p.dir = 0; p.l1 = false; for (int i = 0; i < 60; ++i) CHECK(!p.Frame_(false, true)); CHECK(p.l.shown == 1);
      CHECK(p.Frame_()); CHECK(p.l.shown == 0); }                                                              // L1 let go while the press waits
    { Play p; p.dir = 1; p.Wait(4); p.dir = 2; CHECK(p.Frame_()); CHECK(p.l.shown == 2); CHECK(p.l.pass == 0); }   // straight to another direction
    { Play p; CHECK(p.Frame_(false, false, true)); CHECK(p.l.flip_shown); p.dir = 1; p.Frame_(); CHECK(p.l.shown == 1 && p.l.flip_shown);
      p.l1 = false; CHECK(p.Frame_()); CHECK(!p.l.flip_shown && !p.l.shown); }                                 // Magnify until L1 is let go
    { Play p; p.on = false; p.dir = 1; for (int i = 0; i < 9; ++i) CHECK(!p.Frame_(false, false, true)); p.dir = 0; p.Frame_(); CHECK(p.l.pass == 0); }   // observe
    { Play p; p.l1 = false; p.dir = 1; for (int i = 0; i < 9; ++i) CHECK(!p.Frame_()); p.l1 = true; CHECK(!p.Frame_()); }   // held before L1: not a set
    CHECK(Twice(21) == 42);
    for (int s = 1; s <= 2; ++s) { Ally a; a.side = s; a.Wait(6); CHECK(!a.menus && !a.h.held); a.side = 0; a.Wait(3); CHECK(a.menus == 1 && !a.h.side); }   // tap: the game's menu, once
    { Ally a; a.side = 2; a.Wait(14); CHECK(a.h.held && a.h.Drop()); a.Wait(6); CHECK(a.h.there && !a.h.Drop() && a.place == 2); a.Wait(200); CHECK(a.h.Force());
      a.side = 0; a.Wait(1); CHECK(!a.h.Force()); a.Wait(5); CHECK(!a.menus); }                                 // hold: the ally's list until it is let go, no menu
    { Ally a; a.party = false; a.side = 1; a.Wait(60); CHECK(!a.h.Force() && !a.h.side); a.Wait(60); CHECK(!a.h.Force() && !a.menus); }     // nobody there: closes, stays closed
    { Ally a; a.on = false; a.side = 1; a.Wait(40); CHECK(a.menus == 1 && !a.h.side); }                          // switched off: the game's press at once
    { Ally a; a.side = 1; a.Wait(4); a.idle = false; a.Wait(4); a.side = 0; a.Wait(3); a.idle = true; a.Wait(3); CHECK(!a.menus && !a.h.side); }   // a menu opened meanwhile
    { Ally a; a.side = 1; a.Wait(30); a.alive = false; a.Wait(1); CHECK(!a.h.Force()); a.alive = true; a.Wait(30); CHECK(!a.h.Force()); }   // cut off: only a new press opens it again
    { Ally a; a.side = 1; a.Wait(30); a.idle = false; a.Wait(20); a.idle = true; a.Wait(8); CHECK(a.h.Force()); }  // choosing a target with the button held, as with L1
    { Ally a; a.own = true; a.side = 1; a.Wait(14); CHECK(a.h.Base() == 5 && !a.h.Drop() && !a.h.Next(1, false)); a.party = false; a.Wait(100); CHECK(a.h.Base() == 5);   // for the character in play, also alone
      a.side = 0; a.Wait(4); CHECK(!a.h.Base() && !a.menus); a.side = 2; a.Wait(5); a.side = 0; a.Wait(3); CHECK(a.menus == 1); a.side = 2; a.Wait(14); CHECK(a.h.Base() == 6); }
    { Ally a; a.side = 2; a.Wait(3); a.h.Early(); a.h.Keep(0x34); a.side = 0; int used = 0; for (int i = 0; i < 8 && !used; ++i) { a.Frame_(); used = a.h.Use(); }   // L2 and a face button, both let go at once
      CHECK(used == 0x34 && a.place == 2 && a.moves == 1); a.Wait(3); CHECK(!a.h.side && !a.menus && !a.h.Use()); }
    { Ally a; a.party = false; a.side = 1; a.Wait(3); a.h.Early(); a.h.Keep(0x34); a.Wait(40); CHECK(!a.h.side && !a.h.Use() && !a.menus); }   // no ally: the press is dropped
    { Ally a; a.own = true; a.side = 1; a.Wait(3); a.h.Early(); CHECK(a.h.Base() == 5 && !a.h.Drop()); }        // the character's own: counts at once
    { Play p; p.base = 5; CHECK(p.Frame_()); CHECK(p.l.shown == 5); p.dir = 2; CHECK(p.Frame_()); CHECK(p.l.shown == 2); p.Wait(20); p.dir = 0; CHECK(p.Frame_()); CHECK(p.l.shown == 5);   // directions on top, then back
      CHECK(!p.Frame_(true)); CHECK(p.l.shown == 5); p.l1 = false; p.base = 0; CHECK(!p.Frame_(false, true)); CHECK(p.l.shown == 5); CHECK(p.Frame_()); CHECK(p.l.shown == 0); }
    { Play p; p.base = 6; CHECK(p.Frame_(true)); CHECK(p.l.shown == 6); }                                      // opened and pressed in one frame: that set
    CHECK(RowHelp(L"For <button=shortcut3>.", 5, 2) == L"For <button=L2> + <button=shortcut3-2nd>.");
    { Store a, b; std::string bad_lines; a.id[0][1][4] = 123; a.magnify[0][1][4] = 1; a.id[7][4][2] = 9;          // written and read again
      CHECK(b.Read(a.Write(), bad_lines) == 2); CHECK(bad_lines.empty()); CHECK(memcmp(&a, &b, sizeof a) == 0);
      CHECK(b.Read("# x\r\n0 1 square 5 0\r\n9 1 square 5 0\n0 7 cross 5 0\n0 1 up 5 0\nrubbish\n1 2 circle 7 1", bad_lines) == 2);
      CHECK(b.id[0][1][4] == 5 && b.id[1][2][5] == 7 && b.magnify[1][2][5] == 1 && b.id[0][1][1] == 0 && !bad_lines.empty()); }
    CHECK(ParseSettings("") == Settings{}); CHECK(ParseSettings("[x]\nEnabled = 0 ; no\nMagnifyKey = k") == (Settings{false, 'K'}));
    CHECK(ParseSettings("MagnifyKey=off").magnify_key == 0); CHECK(ParseSettings("Log = 1").log); CHECK(ParseSettings("").hold == Hold::Ally && ParseSettings("TriggerHold = Own ; x").hold == Hold::Own && ParseSettings("TriggerHold=off").hold == Hold::Off && ParseSettings("triggerhold=2").hold == Hold::Own);
    CHECK(NextPage(3, Hold::Ally) == 4 && NextPage(4, Hold::Ally) == 0 && NextPage(4, Hold::Own) == 5 && NextPage(6, Hold::Own) == 0 && NextPage(5, Hold::Off) == 0);
    CHECK(ParseSettings("MagnifyKey=F5").magnify_key == 'U');
    CHECK(RowLabel(1, 0) == L"<button=up> + <button=shortcut1-2nd>");
    CHECK(RowHelp(L"Change the shortcut for <button=shortcut3>.", 4, 2) == L"Change the shortcut for <button=shortcut-menu> + <button=left> + <button=shortcut3-2nd>.");
    CHECK(RowHelp(L"nothing here", 4, 2) == L"nothing here");
    CHECK(NextHint(L"<button=L1><button=R1> Change Category") == L"<button=R1> Change Category"); CHECK(NextHint(L"") == L"<button=R1>");
    // Hooks beside another mod's, on code of our own: f(x) = x + 1, whose first instruction is 5 bytes
    for (int kind = 0; kind < 4; ++kind) {              // 0 no other mod, 1 a short jump there, 2 a long one, 3 other bytes
        using F = int (*)(int, int);
        auto* code = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
        memset(code, 0xCC, 0x1000);
        const uint8_t body[] = {0x48, 0x89, 0x4C, 0x24, 0x08, 0x8D, 0x41, 0x01, 0xC3};     // mov [rsp+8], rcx; lea eax, [rcx+1]; ret
        memcpy(code, body, sizeof body);
        const uint8_t theirs[] = {0x8D, 0x81, 0xE8, 0x03, 0x00, 0x00, 0xC3};               // another mod: x + 1000
        memcpy(code + 0x100, theirs, sizeof theirs);
        if (kind == 1) { code[0] = 0xE9; const int32_t d = 0x100 - 5; memcpy(code + 1, &d, 4); }
        if (kind == 2) { const uint8_t j[] = {0xFF, 0x25, 0, 0, 0, 0}; memcpy(code, j, 6); const uint64_t to = uint64_t(code) + 0x100; memcpy(code + 6, &to, 8); }
        if (kind == 3) code[0] = 0x90;
        uint8_t before[16]; memcpy(before, code, 16);
        static F next; next = nullptr;
        Detour::Hook h; Detour::Page page;
        const std::string e = Detour::Install(h, page, uintptr_t(code), "48 89 4C 24 08", 5, reinterpret_cast<void*>(+[](int x, int y) { return next(x, y) * 2; }), reinterpret_cast<void**>(&next));
        if (kind == 3) { CHECK(!e.empty() && !memcmp(before, code, 16)); continue; }
        CHECK(e.empty()); if (!e.empty()) continue;
        CHECK(h.shared == (kind != 0));
        CHECK(reinterpret_cast<F>(code)(5, 0) == (kind ? 2010 : 12));                      // ours, then theirs
        if (kind != 2) CHECK(reinterpret_cast<F>(h.game)(5, 0) == 6);                      // past theirs, the function itself
        Detour::Remove(h); CHECK(!memcmp(before, code, 16));
    }
    for (int i = 1; i < argc; ++i) {
        HMODULE m = LoadLibraryExA(argv[i], nullptr, DONT_RESOLVE_DLL_REFERENCES);
        if (!m) { ++bad; printf("cannot open %s (%lu)\n", argv[i], GetLastError()); continue; }
        const auto base = reinterpret_cast<uintptr_t>(m);
        Sites s; const std::string e = Find(base, s);
        printf("%s: %s\n", argv[i], e.empty() ? "all found" : e.c_str());
        CHECK(e.empty());
        if (!e.empty()) continue;
        printf("  input %llx rebuild %llx pressed %llx held %llx save %llx up %llx right %llx down %llx left %llx\n", s.input - base, s.rebuild - base, s.pressed - base, s.held - base,
            s.save - base, s.key[1] - base, s.key[2] - base, s.key[3] - base, s.key[4] - base);
        const struct { const char* n; uintptr_t a; } more[] = {{"set", s.set}, {"ability", s.ability}, {"magnify", s.magnify}, {"focus", s.focus}, {"open", s.open}, {"key_down", s.key_down},
            {"can_magnify", s.can_magnify}, {"id_name", s.id_name}, {"refresh", s.refresh}, {"handled", s.handled}, {"sound_owner", s.sound_owner}, {"sound", s.sound}, {"sound_name", s.sound_name},
            {"sound_data", s.sound_data}, {"ally left", s.ally_key[1]}, {"ally right", s.ally_key[2]}, {"party", s.party}, {"face 34", s.face[0]}, {"38", s.face[1]}, {"3C", s.face[2]}, {"40", s.face[3]}, {"next_key", s.next_key}, {"labels", s.labels}, {"localise", s.localise}, {"copy", s.copy}, {"release", s.release}, {"find_widget", s.find_widget},
            {"is_text", s.is_text}, {"set_text", s.set_text}, {"title_name", s.title_name}, {"objects", s.objects}};
        for (const auto& x : more) printf("  %s %llx", x.n, x.a - base);
        printf("\n");
        // every hook's first bytes, as the mod checks them
        CHECK(Scan::At(s.key_down, "40 55 53 56 57") && Scan::At(s.focus, "40 53 55 56 57") && Scan::At(s.open, "4C 8B DC 55 53"));
        CHECK(Scan::At(s.ability, "48 89 5C 24 10") && Scan::At(s.magnify, "48 89 5C 24 08") && Scan::At(s.set, "48 89 5C 24 08"));
        CHECK(Scan::At(s.pressed, "48 83 EC 48 4C 8B C2 48 85 D2"));
        CHECK(Scan::At(s.held, "48 83 EC 48 4C 8B C2 48 85 D2"));
        // As with a co-op mod in: a jump at the start of every function we hook, there before us
        Sites same; CHECK(FindLive(base, same).empty() && !memcmp(&same, &s, sizeof s));
        for (uintptr_t a : {s.rebuild, s.pressed, s.input, s.ability, s.magnify, s.set, s.focus, s.open, s.key_down}) {
            const uint8_t jump[5] = {0xE9, 0x10, 0x32, 0x54, 0x06}; CHECK(Detour::WriteCode(a, jump, 5));
        }
        Sites with; CHECK(Find(base, with) == "Input matched 0 times"); CHECK(FindLive(base, with).empty() && !memcmp(&with, &s, sizeof s));
    }
    printf(bad ? "%d checks failed\n" : "all checks passed\n", bad);
    return bad != 0;
}
