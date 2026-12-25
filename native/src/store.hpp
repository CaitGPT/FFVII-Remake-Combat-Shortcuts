// Combat Shortcuts (Remake): the four extra sets as a text file, the settings, and the texts the setup screen shows. No game calls, so the tests run it.
#pragma once
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <sstream>
#include <string>

namespace CSR
{
    constexpr int Members = 8, Places = 6, Sets = 6;
    constexpr int Rows[4] = {4, 1, 5, 2};                   // the game's place of each row: square, triangle, circle, cross
    constexpr const char* RowNames[4] = {"square", "triangle", "circle", "cross"};

    struct Store
    {
        int32_t id[Members][Sets + 1][Places]{};            // set 1 up, 2 right, 3 down, 4 left, 5 L2, 6 R2; 0 is never used
        uint8_t magnify[Members][Sets + 1][Places]{};

        std::string Write() const
        {
            std::string s = "# Combat Shortcuts: the extra sets, written by the mod. Change them in the game's Battle Settings.\n"
                            "# member  set (1 up, 2 right, 3 down, 4 left, 5 L2, 6 R2)  button  ability  Magnify\n";
            char b[80];
            for (int m = 0; m < Members; ++m)
                for (int k = 1; k <= Sets; ++k)
                    for (int r = 0; r < 4; ++r)
                        if (const int p = Rows[r]; id[m][k][p]) {
                            std::snprintf(b, sizeof b, "%d %d %s %d %d\n", m, k, RowNames[r], id[m][k][p], magnify[m][k][p] ? 1 : 0);
                            s += b;
                        }
            return s;
        }
        int Read(const std::string& text, std::string& ignored)     // how many places were read
        {
            *this = {};
            std::istringstream in(text);
            std::string line;
            int n = 0;
            while (std::getline(in, line)) {
                if (!line.empty() && line.back() == '\r') line.pop_back();
                if (line.empty() || line[0] == '#') continue;
                std::istringstream f(line);
                int m, k, i, g; std::string b;
                int p = -1;
                const bool ok = bool(f >> m >> k >> b >> i >> g);
                for (int r = 0; ok && r < 4; ++r) if (b == RowNames[r]) p = Rows[r];
                if (!ok || m < 0 || m >= Members || k < 1 || k > Sets || p < 0 || i <= 0) { ignored += (ignored.empty() ? "" : "; ") + line; continue; }
                id[m][k][p] = i; magnify[m][k][p] = g != 0; ++n;
            }
            return n;
        }
    };

    // What holding L2 or R2 does. A tap is the ally's command menu in all three.
    enum class Hold { Off = 0, Ally = 1, Own = 2 };     // the game's own; that ally's shortcuts; two more sets for the character in play
    // The next page in Battle Settings. Sets 5 and 6 have a page only while something opens them.
    inline int NextPage(int set, Hold hold) { return set + 1 > (hold == Hold::Own ? Sets : 4) ? 0 : set + 1; }

    struct Settings
    {
        bool enabled = true;
        char magnify_key = 'U';         // with the shortcut list held open; 0 = none
        Hold hold = Hold::Ally;
        bool log = false;               // write every button and set in battle to the log
        bool operator==(const Settings&) const = default;
    };
    inline Settings ParseSettings(const std::string& text)
    {
        Settings s;
        std::istringstream in(text);
        std::string line;
        while (std::getline(in, line)) {
            if (const size_t c = line.find_first_of(";#"); c != std::string::npos) line.resize(c);
            std::string w;
            for (char c : line) if (!std::isspace(static_cast<unsigned char>(c))) w += char(std::tolower(static_cast<unsigned char>(c)));
            const size_t eq = w.find('=');
            if (eq == std::string::npos) continue;
            const std::string key = w.substr(0, eq), v = w.substr(eq + 1);
            if (key == "enabled") s.enabled = v != "0" && v != "off" && v != "false" && v != "no";
            else if (key == "triggerhold") s.hold = v == "off" || v == "0" ? Hold::Off : v == "own" || v == "2" ? Hold::Own : Hold::Ally;
            else if (key == "log") s.log = v == "1" || v == "on";
            else if (key == "magnifykey") {
                if (v == "off" || v == "none") s.magnify_key = 0;
                else if (v.size() == 1 && std::isalpha(static_cast<unsigned char>(v[0]))) s.magnify_key = char(std::toupper(static_cast<unsigned char>(v[0])));
            }
        }
        return s;
    }

    // ---- Texts. The game draws <button=...> as the picture of that button, for the pad or the keyboard in use. ----
    constexpr const wchar_t* Directions[Sets + 1] = {L"", L"<button=up>", L"<button=right>", L"<button=down>", L"<button=left>", L"<button=L2>", L"<button=R2>"};

    inline std::wstring RowLabel(int set, int row)
    {
        return std::wstring(Directions[set]) + L" + <button=shortcut" + std::to_wstring(row + 1) + L"-2nd>";
    }
    // "Change the shortcut for <button=shortcut1>." with the direction in it
    inline std::wstring RowHelp(std::wstring own, int set, int row)
    {
        const std::wstring tag = L"<button=shortcut" + std::to_wstring(row + 1) + L">";
        if (const size_t at = own.find(tag); at != std::wstring::npos) own.replace(at, tag.size(), (set > 4 ? L"" : L"<button=shortcut-menu> + ") + RowLabel(set, row));
        return own;
    }
    // "<button=L1><button=R1> Change Category" without its L1
    inline std::wstring NextHint(const std::wstring& both)
    {
        const std::wstring l1 = L"<button=L1>", r1 = L"<button=R1>";
        std::wstring s = both;
        if (const size_t at = s.find(l1); at != std::wstring::npos) s.erase(at, l1.size());
        return s.find(r1) == std::wstring::npos ? r1 : s;
    }
}
