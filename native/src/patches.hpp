// No Popups (native part): the in-place code edits that give the player control back during and after Intel fights.
//
// Every edit is found in the running game by a byte pattern that must match exactly once in .text, then checked
// against what the code around it must be (see each piece). An edit whose pattern is missing, repeated, or fails its
// check is left out and named in NoPopupsNative.log; the others still apply. The hub lock pair is applied together or
// not at all, because the game's lock remove has no guard (a skipped add with its remove left in would underflow the
// lock count and hold the player for good). Nothing here calls the game; the edits only skip or change instructions.
// tools/check_native_patterns.py checks the patterns offline against game executables.
#pragma once

#include <Windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>

#include "scan.hpp"

namespace NoPopups::Patches
{
    using LogFn = std::function<void(const std::string&)>;

    struct Site { const char* name; const char* pattern; };

    // The patterns (?? = any byte). check_native_patterns.py reads this table.
    constexpr Site Patterns[] = {
        // World Intel in play: the jne that keeps the in-play Intel gate shut (jne -> a 4-byte skip that falls through).
        {"WorldIntelGate", "E8 ?? ?? ?? ?? 48 8B 48 08 80 79 04 00 0F 85"},
        // Intel results presenter: "if (flag) LockPlayer(this)" before the results are shown.
        {"PresenterLocks", "74 ?? 49 8B CE E8 ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 48 8B 88 70 01 00 00"},
        // The lock helper it calls: sets this+0x139 (only then does the matching release run) and adds locks 0x3f, 0x18.
        {"PresenterLockHelper", "C6 81 ?? 01 00 00 01 45 33 C0 48 8B 15 ?? ?? ?? ?? B1 3F E8"},
        // Intel results presenter: SetBlockBit(3) (idempotent; the clear runs either way).
        {"PresenterBit3", "B1 03 E8 ?? ?? ?? ?? 45 89 BE 20 01 00 00"},
        // Intel hub battle end: add locks 0x10 and 0x18 under the hub's owner (held about 15 s) ...
        {"HubLocksAdd", "B8 28 00 00 00 E8 ?? ?? ?? ?? 48 2B E0 48 8B 15 ?? ?? ?? ?? 45 33 C0 B1 10 E8 ?? ?? ?? ?? 48 8B 15 ?? ?? ?? ?? 45 33 C0 B1 18 48 83 C4 28 E9 ?? ?? ?? ?? CC 48 89 5C 24 08"},
        // ... and their remove, which has the same shape with the lock remove in place of the add.
        {"HubLocksRemove", "B8 28 00 00 00 E8 ?? ?? ?? ?? 48 2B E0 48 8B 15 ?? ?? ?? ?? 45 33 C0 B1 10 E8 ?? ?? ?? ?? 48 8B 15 ?? ?? ?? ?? 45 33 C0 B1 18 48 83 C4 28 E9 ?? ?? ?? ?? CC B8 78 00 00 00"},
        // The battle-end victory pose routine's body (xor r12b,r12b; mov r13,rcx; test r9,r9; jne): its one caller reads
        // the enemy territory row's WinFieldTransitionMotionName (row+0x104) into r9 just before the call.
        {"VictoryPoseBody", "45 32 E4 4C 8B E9 4D 85 C9 0F 85"},
        // Intel results presenter: "UiManager()->ShowProgressResults(...)" (mov rcx,rax; call; lea rdi,[r14+0x1a0]; cmp).
        // The completed-results call ("UiManager()->ShowCompletedResults(this)") is the other getter-then-call pair
        // just above it in the same function.
        {"ResultsProgress", "48 8B C8 E8 ?? ?? ?? ?? 49 8D ?? ?? 01 00 00 4C 39"},
        // FNamePool getter (cmp [ready],0; je; lea rax,[pool]; add rsp,28h; ret), to find a name's index.
        {"NamePool", "80 3D ?? ?? ?? ?? 00 0F 84 ?? ?? ?? ?? 48 8D 05 ?? ?? ?? ?? 48 83 C4 28 C3"},
    };
    enum Index { WorldIntelGate, PresenterLocks, PresenterLockHelper, PresenterBit3, HubLocksAdd, HubLocksRemove,
                 VictoryPoseBody, ResultsProgress, NamePool, SiteCount };
    static_assert(std::size(Patterns) == SiteCount);

    // Enemy territory row: the battle scene blueprint FName (btsc_World_MAI_Talk for every Fiend Intel territory, the
    // Rare mobs and each region's ExBattle) and the victory pose name read at the caller.
    constexpr uint32_t RowBlueprint = 0xC4;
    constexpr uint8_t PoseRead[] = {0x4D, 0x8B, 0x89, 0x04, 0x01, 0x00, 0x00};   // mov r9,[r9+0x104]

    inline uintptr_t base = 0;
    inline uintptr_t found[SiteCount]{};
    inline int counts[SiteCount]{};
    inline uintptr_t pool = 0;                  // FNamePool, once found
    inline volatile int64_t* intel_blueprint;   // the cave's comparison value: FName index of btsc_World_MAI_Talk, or -1

    inline uintptr_t Find(const char* pattern, int* count)
    {
        __try { return Scan::UniqueInText(base, pattern, count); } __except (1) { *count = -1; return 0; }
    }
    inline uintptr_t Va(Index i) { return found[i] ? base + found[i] : 0; }
    inline uintptr_t Rel32(uintptr_t insn, size_t disp_at, size_t len)
    {
        return insn + len + uintptr_t(intptr_t(*reinterpret_cast<const int32_t*>(insn + disp_at)));
    }
    inline bool ReadGuarded(void* dst, uintptr_t src, size_t n)
    {
        __try { memcpy(dst, reinterpret_cast<const void*>(src), n); return true; } __except (1) { return false; }
    }
    inline bool Bytes(uintptr_t at, const char* hex)   // exact bytes ("0F 85"), no wildcards
    {
        const auto want = Scan::Parse(hex);
        uint8_t got[32];
        if (want.size() > sizeof(got) || !ReadGuarded(got, at, want.size())) return false;
        for (size_t k = 0; k < want.size(); ++k)
            if (got[k] != uint8_t(want[k])) return false;
        return true;
    }
    inline bool Write(uintptr_t at, const void* bytes, size_t n)
    {
        DWORD old = 0;
        if (!VirtualProtect(reinterpret_cast<void*>(at), n, PAGE_EXECUTE_READWRITE, &old)) return false;
        memcpy(reinterpret_cast<void*>(at), bytes, n);
        VirtualProtect(reinterpret_cast<void*>(at), n, old, &old);
        FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(at), n);
        return true;
    }
    inline std::string Hex(uintptr_t va) { char b[24]; std::snprintf(b, sizeof(b), "+0x%llx", (unsigned long long)(va - base)); return b; }

    // A page within rel32 reach of `near` (searched downward from the image base), for the code cave.
    inline uint8_t* AllocNear(uintptr_t near_va)
    {
        SYSTEM_INFO si{};
        GetSystemInfo(&si);
        const uintptr_t gran = si.dwAllocationGranularity;
        const uintptr_t lowest = near_va > 0x7FF00000 ? near_va - 0x7FF00000 : gran;
        for (uintptr_t a = (base & ~(gran - 1)) - gran; a > lowest; a -= gran) {
            MEMORY_BASIC_INFORMATION mbi{};
            if (!VirtualQuery(reinterpret_cast<void*>(a), &mbi, sizeof(mbi))) continue;
            if (mbi.State != MEM_FREE) continue;
            if (void* p = VirtualAlloc(reinterpret_cast<void*>(a), 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE))
                return static_cast<uint8_t*>(p);
        }
        return nullptr;
    }

    // ---- The pieces. Each returns "" when applied, or why not. ----

    inline std::string ApplyWorldIntelGate()
    {
        const uintptr_t at = Va(WorldIntelGate);
        if (!at) return "pattern";
        const uintptr_t jne = at + 13;
        if (!Bytes(jne, "0F 85")) return "not a jne";
        const uint8_t skip[] = {0xEB, 0x04};
        return Write(jne, skip, 2) ? "" : "write failed";
    }

    inline uintptr_t lock_add = 0;   // the game's lock add, as the presenter's helper calls it
    inline std::string ApplyPresenterLocks()
    {
        const uintptr_t site = Va(PresenterLocks), helper_body = Va(PresenterLockHelper);
        if (!site || !helper_body) return "pattern";
        const uintptr_t call = site + 5, helper = helper_body - 0x16;
        if (!Bytes(helper, "B8 28 00 00 00 E8")) return "helper start not where expected";
        if (Rel32(call, 1, 5) != helper) return "call does not reach the lock helper";
        lock_add = Rel32(helper_body + 19, 1, 5);
        const uint8_t nop5[] = {0x0F, 0x1F, 0x44, 0x00, 0x00};
        return Write(call, nop5, 5) ? "" : "write failed";
    }

    inline std::string ApplyPresenterBit3()
    {
        const uintptr_t site = Va(PresenterBit3);
        if (!site) return "pattern";
        const uintptr_t call = site + 2, fn = Rel32(call, 1, 5);
        if (!Bytes(fn + 0xD, "0F B6 C1")) return "callee is not SetBlockBit (movzx eax,cl)";
        const uint8_t nop5[] = {0x0F, 0x1F, 0x44, 0x00, 0x00};
        return Write(call, nop5, 5) ? "" : "write failed";
    }

    inline std::string ApplyHubLocks()
    {
        const uintptr_t add = Va(HubLocksAdd), rem = Va(HubLocksRemove);
        if (!add || !rem) return "pattern";
        if (!lock_add) return "lock add unknown (presenter helper not found)";
        if (Rel32(add + 25, 1, 5) != lock_add) return "add does not call the lock add";
        if (Rel32(rem + 25, 1, 5) == lock_add) return "remove calls the lock add";
        if (Rel32(add + 13, 3, 7) != Rel32(rem + 13, 3, 7)) return "add and remove use different owners";
        const uint8_t ret[] = {0xC3};
        if (!Write(rem, ret, 1)) return "write failed (remove)";
        if (!Write(add, ret, 1)) {
            const uint8_t orig[] = {0xB8};
            Write(rem, orig, 1);
            return "write failed (add); remove restored";
        }
        return "";
    }

    inline std::string ApplyIntelPose()
    {
        const uintptr_t body = Va(VictoryPoseBody);
        if (!body) return "pattern";
        const uintptr_t fn = body - 0x2B;
        if (!Bytes(fn, "48 8B C4 48 89 58 08")) return "routine start not where expected";
        // Its one direct caller in .text.
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
        const auto* sec = IMAGE_FIRST_SECTION(nt);
        uintptr_t call = 0;
        int calls = 0;
        for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
            if (memcmp(sec->Name, ".text", 5) != 0) continue;
            const uint8_t* p = reinterpret_cast<const uint8_t*>(base + sec->VirtualAddress);
            const uint8_t* end = p + sec->Misc.VirtualSize - 5;
            for (; p < end; ++p) {
                p = static_cast<const uint8_t*>(memchr(p, 0xE8, size_t(end - p)));
                if (!p) break;
                if (Rel32(uintptr_t(p), 1, 5) == fn) { call = uintptr_t(p); ++calls; }
            }
        }
        if (calls != 1) return calls ? "more than one caller" : "no caller";
        // The pose name read in the 0x60 bytes before the call.
        uintptr_t read = 0;
        int reads = 0;
        for (uintptr_t a = call - 0x60; a + sizeof(PoseRead) <= call; ++a)
            if (memcmp(reinterpret_cast<const void*>(a), PoseRead, sizeof(PoseRead)) == 0) { read = a; ++reads; }
        if (reads != 1) return reads ? "pose read found more than once" : "pose read not found";

        uint8_t* cave = AllocNear(read);
        if (!cave) return "no memory near the game for the check";
        const uintptr_t data = uintptr_t(cave) + 0x40;
        *reinterpret_cast<int64_t*>(data) = -1;   // matches no row until the name is known
        intel_blueprint = reinterpret_cast<volatile int64_t*>(data);
        // The caller tests r8 before the read and uses those flags after it (cmovne rax,r8 right after the read), so the
        // check keeps the flags as they were: without pushfq/popfq an ordinary fight with r8 null took rax = 0 and the
        // game crashed reading [0] (live 2026-12-09: frozen battle, then the game gone, at Grasslands mob camps).
        uint8_t c[64];
        size_t n = 0;
        auto put = [&](std::initializer_list<uint8_t> b) { for (uint8_t x : b) c[n++] = x; };
        auto put32 = [&](int32_t v) { memcpy(c + n, &v, 4); n += 4; };
        put({0x9C});                                           // pushfq                     (the caller's flags)
        put({0x50});                                           // push rax
        put({0x49, 0x8B, 0x81}); put32(int32_t(RowBlueprint)); // mov rax,[r9+RowBlueprint]   (row's blueprint FName)
        put({0x48, 0x3B, 0x05}); put32(int32_t(data - (uintptr_t(cave) + n + 4)));   // cmp rax,[rip+data]
        put({0x58});                                           // pop rax
        for (uint8_t x : PoseRead) c[n++] = x;                 // mov r9,[r9+0x104]          (the original read)
        put({0x75, 0x03});                                     // jne +3
        put({0x4D, 0x31, 0xC9});                               // xor r9,r9                  (Intel territory: no pose)
        put({0x9D});                                           // popfq                      (the caller's flags back)
        put({0xE9}); put32(int32_t((read + sizeof(PoseRead)) - (uintptr_t(cave) + n + 4)));   // jmp back
        memcpy(cave, c, n);
        FlushInstructionCache(GetCurrentProcess(), cave, n);
        uint8_t jmp[7] = {0xE9, 0, 0, 0, 0, 0x66, 0x90};
        const int32_t rel = int32_t(uintptr_t(cave) - (read + 5));
        memcpy(jmp + 1, &rel, 4);
        return Write(read, jmp, sizeof(jmp)) ? "" : "write failed";
    }

    // The Results card after an Intel fight (the objectives ticked one by one, then "Completed"). Both calls only hand
    // the card to the UI; the presenter goes on to its next step either way, so the rewards and log lines are kept.
    inline std::string ApplyResultsCards()
    {
        const uintptr_t progress = Va(ResultsProgress), presenter_site = Va(PresenterLocks);
        if (!progress) return "pattern";
        if (!presenter_site || progress <= presenter_site || progress - presenter_site > 0x400)
            return "not in the Intel results presenter";
        const uintptr_t getter_call = progress - 0x13;
        if (!Bytes(getter_call, "E8")) return "UI getter call not where expected";
        const uintptr_t getter = Rel32(getter_call, 1, 5);
        uintptr_t complete = 0;
        int pairs = 0;
        for (uintptr_t a = getter_call - 0x60; a < getter_call; ++a) {
            uint8_t b[13];
            if (!ReadGuarded(b, a, sizeof(b))) continue;
            if (b[0] == 0xE8 && Rel32(a, 1, 5) == getter && b[5] == 0x48 && b[6] == 0x8B && b[7] == 0xC8 && b[8] == 0xE8)
            { complete = a + 8; ++pairs; }
        }
        if (pairs != 1) return pairs ? "completed-results call found more than once" : "completed-results call not found";
        const uint8_t nop5[] = {0x0F, 0x1F, 0x44, 0x00, 0x00};
        if (!Write(progress + 3, nop5, 5)) return "write failed (progress)";
        if (!Write(complete, nop5, 5)) return "write failed (completed)";
        return "";
    }

    inline bool PoolLooksRight(uintptr_t p)   // the first name in the first block is "None"
    {
        __try {
            const uint8_t* block0 = *reinterpret_cast<uint8_t* const*>(p + 0x10);
            if (!block0) return false;
            const uint16_t hdr = *reinterpret_cast<const uint16_t*>(block0 + 4);
            return (hdr >> 6) == 4 && !(hdr & 1) && memcmp(block0 + 6, "None", 4) == 0;
        } __except (1) { return false; }
    }
    inline std::string FindPool()
    {
        const uintptr_t at = Va(NamePool);
        if (!at) return "pattern";
        const uintptr_t p = Rel32(at + 13, 3, 7);
        if (!PoolLooksRight(p)) return "first name is not None";
        pool = p;
        return "";
    }

    // Look for an ANSI name in the pool, from where the last call stopped (block, byte). Returns its comparison index or
    // -1. Entries: 4-byte prefix, 2-byte header (length << 6 | wide), the characters and a terminator; 4-byte aligned;
    // 64K slots a block; a block's unused tail reads as length 0.
    inline int64_t FindName(const char* want, uint32_t& block, uint32_t& at)
    {
        const size_t want_len = strlen(want);
        __try {
            const uint32_t current = *reinterpret_cast<const uint32_t*>(pool + 0x8);
            const uint32_t cursor = *reinterpret_cast<const uint32_t*>(pool + 0xC);
            for (; block <= current; ++block, at = 0) {
                const uint8_t* b = *reinterpret_cast<uint8_t* const*>(pool + 0x10 + size_t(block) * 8);
                if (!b) break;
                const uint32_t limit = block == current ? cursor : 0x40000;
                while (at + 6 <= limit) {
                    const uint16_t hdr = *reinterpret_cast<const uint16_t*>(b + at + 4);
                    const uint32_t len = hdr >> 6, wide = hdr & 1;
                    if (len == 0) { at = limit; break; }
                    if (!wide && len == want_len && memcmp(b + at + 6, want, len) == 0)
                        return int64_t((uint64_t(block) << 16) | (at >> 2));
                    at = (at + 6 + (len + 1) * (wide ? 2 : 1) + 3) & ~3u;   // the characters and a terminator
                }
                if (block == current) return -1;   // stay at the cursor for the next call
            }
        } __except (1) {}
        return -1;
    }

    // Find every pattern, apply every piece it can, and log each one. A piece named in `skip` (the mod folder's
    // skip.txt, for testing one piece at a time) is left as in the game.
    inline void ApplyAll(const LogFn& log, const std::string& skip = "")
    {
        base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
        std::string where;
        for (size_t i = 0; i < SiteCount; ++i) {
            found[i] = Find(Patterns[i].pattern, &counts[i]);
            char line[96];
            std::snprintf(line, sizeof(line), "%s%s %s", where.empty() ? "" : ", ", Patterns[i].name,
                          found[i] ? Hex(base + found[i]).c_str() : (counts[i] > 1 ? "repeated" : counts[i] < 0 ? "unreadable" : "missing"));
            where += line;
        }
        log("patterns: " + where);
        auto report = [&](const char* piece, const std::string& why, const char* what) {
            log(std::string(piece) + (why.empty() ? std::string(": on (") + what + ")" : ": OFF, " + why + " (" + what + " stays as in the game)"));
        };
        auto skipped = [&](const char* piece) { return skip.find(piece) != std::string::npos; };
        auto run = [&](const char* piece, const std::function<std::string()>& apply, const char* what) {
            report(piece, skipped(piece) ? std::string("named in skip.txt") : apply(), what);
        };
        run("WorldIntelGate", ApplyWorldIntelGate, "in-play World Intel without the Intel gate");
        run("PresenterLocks", ApplyPresenterLocks, "Intel results shown without locking the player");
        run("PresenterBit3", ApplyPresenterBit3, "Intel results shown without the movement block bit");
        run("HubLocks", ApplyHubLocks, "no 15 s hold after an Intel hub fight");
        run("ResultsCards", ApplyResultsCards, "no Results card after an Intel fight");
        const std::string pool_why = FindPool();
        if (!pool_why.empty()) report("IntelPose", "name pool " + pool_why, "victory pose after Fiend Intel fights");
        else run("IntelPose", ApplyIntelPose, "no victory pose hold after Fiend Intel fights");
    }
}
