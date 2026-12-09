"""Offline check of the No Popups native part (native/src/patches.hpp) against game executables.

    python tools/check_native_patterns.py <ff7rebirth_.exe> [<another exe> ...]

Reads each file only. Counts every pattern's matches in .text, then runs the same checks the mod runs before each
edit and prints, per piece, "on" or why the mod would leave it out on that build. Exit code 0 when every piece would
be applied on every file given.
"""
import pathlib, re, struct, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = (ROOT / "native" / "src" / "patches.hpp").read_text(encoding="utf-8")
PATTERNS = dict(re.findall(r'\{"(\w+)",\s*"([0-9A-F? ]+)"\}', SRC))
POSE_READ = bytes.fromhex("4D8B8904010000")


def regex(pattern):
    return re.compile(b"".join(b"." if t == "??" else re.escape(bytes([int(t, 16)])) for t in pattern.split()), re.DOTALL)


class Exe:
    def __init__(self, path):
        self.data = pathlib.Path(path).read_bytes()
        d = self.data
        pe = struct.unpack_from("<I", d, 0x3C)[0]
        n = struct.unpack_from("<H", d, pe + 6)[0]
        opt = struct.unpack_from("<H", d, pe + 20)[0]
        self.image_base = struct.unpack_from("<Q", d, pe + 24 + 24)[0]
        self.sections = []
        for i in range(n):
            name, vs, va, rs, raw = struct.unpack_from("<8sIIII", d, pe + 24 + opt + i * 40)
            self.sections.append((name.rstrip(b"\0"), va, vs, raw, rs))
            if name.rstrip(b"\0") == b".text":
                self.text_va, self.text = va, d[raw:raw + min(vs, rs)]

    def read(self, rva, n):   # bytes at an RVA in any section (file-backed part only)
        for name, va, vs, raw, rs in self.sections:
            if va <= rva < va + rs:
                return self.data[raw + rva - va: raw + rva - va + n]
        return b""

    def unique(self, pattern):
        hits = [m.start() for m in regex(pattern).finditer(self.text)]
        return (self.text_va + hits[0] if len(hits) == 1 else None), len(hits)

    def rel32(self, rva, disp_at, length):
        return rva + length + struct.unpack("<i", self.read(rva + disp_at, 4))[0]


def check(path):
    x = Exe(path)
    f, counts = {}, {}
    for name, pat in PATTERNS.items():
        f[name], counts[name] = x.unique(pat)
    out = {}

    def need(*names):
        bad = [n for n in names if f[n] is None]
        return "pattern " + ", ".join(f"{n} ({counts[n]} matches)" for n in bad) if bad else ""

    out["WorldIntelGate"] = need("WorldIntelGate") or ("" if x.read(f["WorldIntelGate"] + 13, 2) == b"\x0f\x85" else "not a jne")

    lock_add = None
    why = need("PresenterLocks", "PresenterLockHelper")
    if not why:
        call, helper = f["PresenterLocks"] + 5, f["PresenterLockHelper"] - 0x16
        if x.read(helper, 6) != bytes.fromhex("B828000000E8"):
            why = "helper start not where expected"
        elif x.rel32(call, 1, 5) != helper:
            why = "call does not reach the lock helper"
        else:
            lock_add = x.rel32(f["PresenterLockHelper"] + 19, 1, 5)
    out["PresenterLocks"] = why

    why = need("PresenterBit3")
    if not why and x.read(x.rel32(f["PresenterBit3"] + 2, 1, 5) + 0xD, 3) != b"\x0f\xb6\xc1":
        why = "callee is not SetBlockBit"
    out["PresenterBit3"] = why

    why = need("HubLocksAdd", "HubLocksRemove")
    if not why:
        add, rem = f["HubLocksAdd"], f["HubLocksRemove"]
        if lock_add is None:
            why = "lock add unknown"
        elif x.rel32(add + 25, 1, 5) != lock_add:
            why = "add does not call the lock add"
        elif x.rel32(rem + 25, 1, 5) == lock_add:
            why = "remove calls the lock add"
        elif x.rel32(add + 13, 3, 7) != x.rel32(rem + 13, 3, 7):
            why = "different owners"
    out["HubLocks"] = why

    why = need("ResultsProgress", "PresenterLocks")
    if not why:
        progress = f["ResultsProgress"]
        if not 0 < progress - f["PresenterLocks"] <= 0x400:
            why = "not in the Intel results presenter"
        elif x.read(progress - 0x13, 1) != bytes([0xE8]):
            why = "UI getter call not where expected"
        else:
            getter = x.rel32(progress - 0x13, 1, 5)
            pairs = [a for a in range(progress - 0x13 - 0x60, progress - 0x13)
                     if x.read(a, 1) == bytes([0xE8]) and x.rel32(a, 1, 5) == getter and x.read(a + 5, 4) == bytes.fromhex("488BC8E8")]
            why = "" if len(pairs) == 1 else f"{len(pairs)} completed-results calls"
    out["ResultsCards"] = why

    why = need("VictoryPoseBody", "NamePool")
    if not why:
        fn = f["VictoryPoseBody"] - 0x2B
        if x.read(fn, 7) != bytes.fromhex("488BC448895808"):
            why = "routine start not where expected"
        else:
            calls = [x.text_va + m.start() for m in re.finditer(b"\xe8", x.text)
                     if m.start() + 5 <= len(x.text) and x.rel32(x.text_va + m.start(), 1, 5) == fn]
            if len(calls) != 1:
                why = f"{len(calls)} callers"
            else:
                window = x.read(calls[0] - 0x60, 0x60)
                reads = [m.start() for m in re.finditer(re.escape(POSE_READ), window)]
                why = "" if len(reads) == 1 else f"{len(reads)} pose reads"
    out["IntelPose"] = why
    return out, f, counts


def main():
    ok = True
    for path in sys.argv[1:]:
        out, f, counts = check(path)
        print(path)
        for piece, why in out.items():
            print(f"  {piece:16} {'on' if not why else 'OFF: ' + why}")
            ok &= not why
    print("every piece on every build" if ok else "some pieces would stay off")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
