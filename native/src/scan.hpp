// Combat Shortcuts (Remake), from OG Summoning Mechanics: find code in the running game by a byte pattern ("48 8B 05 ?? ?? ?? ??", ?? = any byte).
// Same scan as No Popups' native part, Materia Loadouts' loader flush and Junon Colosseum's foyer helper.
#pragma once
#include <Windows.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace CSR::Scan
{
    inline std::vector<int> Parse(const char* pattern)
    {
        std::vector<int> want;
        for (const char* p = pattern; *p;) {
            if (*p == ' ') { ++p; continue; }
            if (*p == '?') { want.push_back(-1); while (*p == '?') ++p; continue; }
            want.push_back(int(strtoul(p, nullptr, 16)));
            while (*p && *p != ' ') ++p;
        }
        return want;
    }

    inline bool Matches(const uint8_t* p, const std::vector<int>& want)
    {
        for (size_t k = 0; k < want.size(); ++k)
            if (want[k] >= 0 && p[k] != uint8_t(want[k])) return false;
        return true;
    }

    // .text of the image at `base`: start and size, or {nullptr, 0}.
    inline std::pair<const uint8_t*, size_t> Text(uintptr_t base)
    {
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
        const auto* section = IMAGE_FIRST_SECTION(nt);
        for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section)
            if (memcmp(section->Name, ".text", 5) == 0)
                return {reinterpret_cast<const uint8_t*>(base) + section->VirtualAddress, section->Misc.VirtualSize};
        return {nullptr, 0};
    }

    // The EXE of `base` as it is on disk, laid out as in memory (read only). Another mod may have changed the running code before
    // this one looks (seen 2026-12-24: a co-op mod with its own hook on Rebuild). `base` is 0 if the file is not that same build.
    struct Clean
    {
        uintptr_t base = 0;
        explicit Clean(uintptr_t live)
        {
            wchar_t path[2048];
            const DWORD n = GetModuleFileNameW(reinterpret_cast<HMODULE>(live), path, 2048);
            if (!n || n >= 2048) return;
            HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
            if (f == INVALID_HANDLE_VALUE) return;
            if (HANDLE m = CreateFileMappingW(f, nullptr, PAGE_READONLY | SEC_IMAGE_NO_EXECUTE, 0, 0, nullptr)) {
                view = MapViewOfFile(m, FILE_MAP_READ, 0, 0, 0);
                CloseHandle(m);
            }
            CloseHandle(f);
            if (!view) return;
            const auto nt = [](uintptr_t b) { return reinterpret_cast<const IMAGE_NT_HEADERS64*>(b + reinterpret_cast<const IMAGE_DOS_HEADER*>(b)->e_lfanew); };
            const auto a = nt(live), b = nt(uintptr_t(view));
            if (a->FileHeader.TimeDateStamp == b->FileHeader.TimeDateStamp && a->OptionalHeader.SizeOfImage == b->OptionalHeader.SizeOfImage) base = uintptr_t(view);
        }
        ~Clean() { if (view) UnmapViewOfFile(view); }
        Clean(const Clean&) = delete;
        Clean& operator=(const Clean&) = delete;
    private:
        void* view = nullptr;
    };

    // The one place in .text where the pattern matches (an absolute address), or 0 for none; `count` says how many
    // matched (0, 1 or 2 for "more than one").
    inline uintptr_t UniqueInText(uintptr_t base, const char* pattern, int* count = nullptr)
    {
        if (count) *count = 0;
        const std::vector<int> want = Parse(pattern);
        const auto [start, size] = Text(base);
        if (!start || want.empty() || want[0] < 0 || want.size() > size) return 0;
        const uint8_t* last = start + size - want.size();
        uintptr_t found = 0;
        int n = 0;
        for (const uint8_t* p = start; p <= last; ++p) {
            p = static_cast<const uint8_t*>(memchr(p, want[0], size_t(last - p) + 1));
            if (!p) break;
            if (Matches(p, want)) {
                if (++n > 1) { if (count) *count = n; return 0; }
                found = uintptr_t(p);
            }
        }
        if (count) *count = n;
        return found;
    }

    // The one match in .text of each of `n` patterns, in one walk (0: none, or more than one; `counts` says which). Candidates
    // are looked up by the pattern's first two bytes in a row that are not wildcards.
    inline void UniqueInTextAll(uintptr_t base, const char* const* patterns, size_t n, uintptr_t* found, int* counts)
    {
        std::vector<std::vector<int>> want(n);
        std::vector<std::vector<uint16_t>> by(0x10000);
        std::vector<size_t> lead(n);
        size_t longest = 0, first = 0;
        for (size_t i = 0; i < n; ++i) {
            found[i] = 0; counts[i] = 0;
            want[i] = Parse(patterns[i]);
            size_t k = 0;
            while (k + 1 < want[i].size() && (want[i][k] < 0 || want[i][k + 1] < 0)) ++k;
            if (k + 1 >= want[i].size()) continue;
            lead[i] = k;
            if (k > first) first = k;
            by[size_t(want[i][k]) | size_t(want[i][k + 1]) << 8].push_back(uint16_t(i));
            if (want[i].size() > longest) longest = want[i].size();
        }
        std::vector<uint8_t> any(0x10000);
        for (size_t k = 0; k < by.size(); ++k) any[k] = !by[k].empty();
        const auto [start, size] = Text(base);
        if (!start || size <= longest) return;
        const uint8_t* last = start + size - longest;
        for (const uint8_t* p = start + first; p <= last; ++p) {
            const size_t k = size_t(p[0]) | size_t(p[1]) << 8;
            if (!any[k]) continue;
            for (const uint16_t i : by[k])
                if (Matches(p - lead[i], want[i])) found[i] = ++counts[i] == 1 ? uintptr_t(p - lead[i]) : 0;
        }
    }

    // Guarded matching over a raw pattern (no C++ objects here, so __try is allowed).
    inline uintptr_t FirstInRaw(uintptr_t from, size_t span, const int* want, size_t n)
    {
        __try {
            for (uintptr_t p = from; p + n <= from + span; ++p) {
                size_t k = 0;
                while (k < n && (want[k] < 0 || reinterpret_cast<const uint8_t*>(p)[k] == uint8_t(want[k]))) ++k;
                if (k == n) return p;
            }
        } __except (1) {}
        return 0;
    }

    // Does the pattern match exactly at `at`?
    inline bool At(uintptr_t at, const char* pattern)
    {
        const std::vector<int> want = Parse(pattern);
        return !want.empty() && FirstInRaw(at, want.size(), want.data(), want.size()) == at;
    }

    // The first place in [from, from + span) where the pattern matches, or 0.
    inline uintptr_t FirstIn(uintptr_t from, size_t span, const char* pattern)
    {
        const std::vector<int> want = Parse(pattern);
        if (want.empty() || span < want.size()) return 0;
        return FirstInRaw(from, span, want.data(), want.size());
    }
}
