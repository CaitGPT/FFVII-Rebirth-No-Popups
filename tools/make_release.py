"""Make the release zip from the built paks and the mod's DLL.

    python tools/make_release.py <version> <build root> --mod-base <folder> [--no-panel-builds]

Expects Build-NoPopups.ps1 to have built Standard and JunonCompat (and, unless --no-panel-builds, the same with
-ClassifiedPanel for the "Pak only" folders), native/Build.ps1 to have built build/native/NoPopups.mod.dll, and
build/zip-readme-<version>.txt. The starter, d3d9.dll, comes from the Rebirth mod base as it is there. Writes
build/NoPopups-v<version>.zip and prints its files with their SHA-256.
"""
import hashlib
import os
import sys
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PAKS = "End/Content/Paks/~mods"
MOD = "End/Mods/NoPopups"
STARTER = "End/Binaries/Win64/d3d9.dll"
DLL = os.path.join(ROOT, "build", "native", "NoPopups.mod.dll")
SCRIPTS = ["main.lua", "boss_start.lua", "repair.lua"]   # main.lua writes settings.txt on the first start


def pak(build_root, folder, name):
    package = os.path.join(build_root, folder, "Package")
    files = [os.path.join(package, name + ext) for ext in (".pak", ".ucas", ".utoc")]
    for f in files:
        if not os.path.isfile(f):
            sys.exit(f"missing {f}: build it first")
    return files


def main():
    version, build_root = sys.argv[1], sys.argv[2]
    panel = "--no-panel-builds" not in sys.argv
    readme = os.path.join(ROOT, "build", f"zip-readme-{version}.txt")
    base = sys.argv[sys.argv.index("--mod-base") + 1]
    starter = next((p for p in (os.path.join(base, "dist", "d3d9.dll"), os.path.join(base, "build", "starter", "d3d9.dll")) if os.path.isfile(p)), None)
    if not starter:
        sys.exit(f"no d3d9.dll in {base}: run its Build-Starter.ps1 first")
    if not os.path.isfile(DLL) or version.encode() not in open(DLL, "rb").read():
        sys.exit(f"{DLL} is missing or does not say {version}: run native/Build.ps1 first")
    out = os.path.join(ROOT, "build", f"NoPopups-v{version}.zip")
    entries = []  # (path in zip, source file)
    installs = [("Install", "Standard", "NoPopups_P", True),
                ("Install - with Junon Colosseum", "JunonCompat", "NoPopups_JunonCompat_9999_P", True)]
    if panel:
        installs += [("Pak only", "Standard-Panel", "NoPopups_P", False),
                     ("Pak only - with Junon Colosseum", "JunonCompat-Panel", "NoPopups_JunonCompat_9999_P", False)]
    for top, folder, name, with_dll in installs:
        for f in pak(build_root, folder, name):
            entries.append((f"{top}/{PAKS}/{os.path.basename(f)}", f))
        entries.append((f"{top}/{PAKS}/{name}.reFramework.json", os.path.join(ROOT, "package", PAKS, name + ".reFramework.json")))   # its name in reLink
        if with_dll:
            for s in SCRIPTS:
                entries.append((f"{top}/{MOD}/Scripts/{s}", os.path.join(ROOT, "package", MOD, "Scripts", s)))
            entries.append((f"{top}/{MOD}/NoPopups.mod.dll", DLL))
            entries.append((f"{top}/{MOD}/NoPopups-reLink.dll", os.path.join(os.path.dirname(DLL), "NoPopups-reLink.dll")))
            entries.append((f"{top}/{MOD}/reFramework.json", os.path.join(ROOT, "package", MOD, "reFramework.json")))
            entries.append((f"{top}/{STARTER}", starter))
    entries.append(("README.txt", readme))
    entries.append(("LICENSE.txt", os.path.join(ROOT, "LICENSE")))
    entries.append(("LICENSE-Lua.txt", os.path.join(base, "third_party", "lua", "LICENSE")))   # the Lua in the DLL

    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        for arc, src in entries:
            data = open(src, "rb").read()
            if arc.endswith((".txt", ".lua")):
                data = data.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
            z.writestr(arc, data)
            print(f"{hashlib.sha256(data).hexdigest()[:12]}  {len(data):>9}  {arc}")
    print(f"wrote {out} ({os.path.getsize(out)} bytes), sha256 {hashlib.sha256(open(out, 'rb').read()).hexdigest()}")


if __name__ == "__main__":
    main()
