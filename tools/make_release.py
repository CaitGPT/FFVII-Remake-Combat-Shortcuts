"""Build the release zip, laid out so a player unzips it into the game folder. Publishes nothing.

    python tools/make_release.py <version>
"""
import hashlib
import json
import os
import sys
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MOD = "End/Binaries/Win64/ue4ss/Mods/CombatShortcuts/"


def read(*parts):
    with open(os.path.join(ROOT, *parts), "rb") as f:
        return f.read()


def main(version):
    dll = read("build", "native", "Release", "CombatShortcuts.dll")
    if version.encode() not in dll:
        sys.exit("the helper says another version: build it again")
    scripts = ("package", "End", "Binaries", "Win64", "ue4ss", "Mods", "CombatShortcuts", "Scripts")
    files = {MOD + "enabled.txt": b"", MOD + "Scripts/CombatShortcuts.dll": dll}
    for name in ("main.lua", "CombatShortcuts.ini", "reFramework.json"):    # never shortcuts.txt: unzipping an update must not replace a player's sets
        files[MOD + "Scripts/" + name] = read(*scripts, name).replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
    for source, name in (("docs/GUIDE.md", "README.txt"), ("LICENSE", "LICENSE.txt"), ("CHANGELOG.md", "CHANGELOG.txt")):
        text = read(*source.split("/")).replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
        files[MOD + name] = b"\xef\xbb\xbf" + text
    # Vortex's Remake extension would put everything under End/Content/Paks/~mods; this tells it the places in the game folder ("dinput" is that folder).
    # https://github.com/Nexus-Mods/Vortex/wiki/File-Based-Override-Instructions
    steps = [{"type": "copy", "source": n.replace("/", "\\"), "destination": n.replace("/", "\\")} for n in files]
    files["vortex_override_instructions.json"] = json.dumps(steps + [{"type": "setmodtype", "value": "dinput"}], indent=2).encode()
    out = os.path.join(ROOT, "build", "release", "CombatShortcutsRemake-v%s.zip" % version)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        for name, data in files.items():
            z.writestr(zipfile.ZipInfo(name, (2026, 12, 25, 0, 0, 0)), data, zipfile.ZIP_DEFLATED)
    with open(out, "rb") as f:
        print(out, os.path.getsize(out), hashlib.sha256(f.read()).hexdigest())
    for name, data in files.items():
        print("%8d  %s" % (len(data), name))


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
