local here = debug.getinfo(1, "S").source:gsub("^@", ""):match("^(.*[\\/])") or ""
local f, why = package.loadlib(here .. "standin.dll", "standin_start")
if f then f() else print("[standin] " .. tostring(why) .. "\n") end
