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
    Logic l; uint64_t t = 1000; bool l1 = true, on = true; int dir = 0, before = 0;
    bool Frame_(bool shortcut = false, bool waiting = false, bool l3 = false)
    {
        Frame f{on, l1, {}, {}, l3, shortcut, waiting, t += 16};
        if (dir) { f.down[dir] = true; f.pressed[dir] = dir != before; }
        before = dir;
        l.pass = 0;
        return l.Step(f);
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
    { Store a, b; std::string bad_lines; a.id[0][1][4] = 123; a.magnify[0][1][4] = 1; a.id[7][4][2] = 9;          // written and read again
      CHECK(b.Read(a.Write(), bad_lines) == 2); CHECK(bad_lines.empty()); CHECK(memcmp(&a, &b, sizeof a) == 0);
      CHECK(b.Read("# x\r\n0 1 square 5 0\r\n9 1 square 5 0\n0 5 cross 5 0\n0 1 up 5 0\nrubbish\n1 2 circle 7 1", bad_lines) == 2);
      CHECK(b.id[0][1][4] == 5 && b.id[1][2][5] == 7 && b.magnify[1][2][5] == 1 && b.id[0][1][1] == 0 && !bad_lines.empty()); }
    CHECK(ParseSettings("") == Settings{}); CHECK(ParseSettings("[x]\nEnabled = 0 ; no\nMagnifyKey = k") == (Settings{false, 'K'}));
    CHECK(ParseSettings("MagnifyKey=off").magnify_key == 0); CHECK(ParseSettings("Log = 1").log); CHECK(ParseSettings("MagnifyKey=F5").magnify_key == 'U');
    CHECK(RowLabel(1, 0) == L"<button=up> + <button=shortcut1-2nd>");
    CHECK(RowHelp(L"Change the shortcut for <button=shortcut3>.", 4, 2) == L"Change the shortcut for <button=shortcut-menu> + <button=left> + <button=shortcut3-2nd>.");
    CHECK(RowHelp(L"nothing here", 4, 2) == L"nothing here");
    CHECK(NextHint(L"<button=L1><button=R1> Change Category") == L"<button=R1> Change Category"); CHECK(NextHint(L"") == L"<button=R1>");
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
            {"sound_data", s.sound_data}, {"next_key", s.next_key}, {"labels", s.labels}, {"localise", s.localise}, {"copy", s.copy}, {"release", s.release}, {"find_widget", s.find_widget},
            {"is_text", s.is_text}, {"set_text", s.set_text}, {"title_name", s.title_name}, {"objects", s.objects}};
        for (const auto& x : more) printf("  %s %llx", x.n, x.a - base);
        printf("\n");
        // every hook's first bytes, as the mod checks them
        CHECK(Scan::At(s.key_down, "40 55 53 56 57") && Scan::At(s.focus, "40 53 55 56 57") && Scan::At(s.open, "4C 8B DC 55 53"));
        CHECK(Scan::At(s.ability, "48 89 5C 24 10") && Scan::At(s.magnify, "48 89 5C 24 08") && Scan::At(s.set, "48 89 5C 24 08"));
        CHECK(Scan::At(s.pressed, "48 83 EC 48 4C 8B C2 48 85 D2"));
        CHECK(Scan::At(s.held, "48 83 EC 48 4C 8B C2 48 85 D2"));
    }
    printf(bad ? "%d checks failed\n" : "all checks passed\n", bad);
    return bad != 0;
}
