// A stand-in for a co-op mod, for tests only, never shipped: its own jump at the start of Rebuild, there before Combat Shortcuts looks.
// With a file change.txt beside it, it changes Rebuild's first instruction to another way of writing the same one instead: then
// Combat Shortcuts can't go in, and must say so on the screen.
// It runs the game's function and counts the calls. Listed in mods.txt, so it loads before mods with an enabled.txt.
#include <cstdio>
#include <string>
#include "../../native/src/detour.hpp"
#include "../../native/src/sites.hpp"
using namespace CSR;
static void (*original)(void*, uint64_t);
static Detour::Hook hook;
static Detour::Page near_page;
static volatile long calls;
static void Mine(void* page, uint64_t arg) { InterlockedIncrement(&calls); original(page, arg); }
extern "C" __declspec(dllexport) int standin_start(void*)
{
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&standin_start), &self);
    static char path[1024]; GetModuleFileNameA(self, path, 1000); strcat_s(path, ".log");
    Sites s; std::string e = FindLive(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)), s);
    char flag[1024]; strcpy_s(flag, path); strcpy_s(strrchr(flag, '\\') + 1, 20, "change.txt");
    if (e.empty() && GetFileAttributesA(flag) != INVALID_FILE_ATTRIBUTES) {
        const uint8_t same[5] = {0x48, 0x89, 0x4C, 0x64, 0x08};     // mov [rsp+8], rcx: the scale means nothing without an index
        e = Detour::WriteCode(s.rebuild, same, 5) ? "Rebuild changed, no jump" : "could not change Rebuild";
    }
    if (e.empty()) e = Detour::Install(hook, near_page, s.rebuild, "48 89 4C 24 08", 5, reinterpret_cast<void*>(&Mine), reinterpret_cast<void**>(&original));
    static std::string first; first = e.empty() ? "in first" : e;
    CreateThread(nullptr, 0, [](void*) -> DWORD {
        for (long was = -1;; Sleep(2000)) if (const long n = calls; n != was) { was = n; FILE* f; if (!fopen_s(&f, path, "a")) { fprintf(f, "%s, %ld calls\n", first.c_str(), n); fclose(f); } }
    }, nullptr, 0, nullptr);
    return 0;
}
