// No Popups: the in-place code edits that give the player control back during and after Intel fights.
//
// Every edit is found in the player's own EXE by a byte pattern that must match exactly once, then checked against what the code around it
// must be. An edit that can't be placed safely is left out and named in NoPopups.log; the others still apply. The hub lock pair is applied
// together or not at all, because the game's lock remove has no guard (a skipped add with its remove left in would take the lock count
// below zero and hold the player for good). Nothing here calls the game; the edits only skip or change instructions.
// tests/patch_test.cpp makes the same edits on a copy of an EXE in memory.
#pragma once
#include <rb.h>
#include <string>

namespace NoPopups {

inline rb::Site sites[] = {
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
    // The battle-end victory pose routine's body (xor r12b,r12b; mov r13,rcx; test r9,r9; jne) ...
    {"VictoryPoseBody", "45 32 E4 4C 8B E9 4D 85 C9 0F 85"},
    // ... and its caller: mov r9,[r9+0x104], the enemy territory row's WinFieldTransitionMotionName, just before the call.
    {"VictoryPoseRead", "4D 8B 89 04 01 00 00"},
    // Intel results presenter: "UiManager()->ShowProgressResults(...)" (mov rcx,rax; call; lea rdi,[r14+0x1a0]; cmp). The completed-results
    // call ("UiManager()->ShowCompletedResults(this)") is the other getter-then-call pair just above it in the same function.
    {"ResultsProgress", "48 8B C8 E8 ?? ?? ?? ?? 49 8D ?? ?? 01 00 00 4C 39"},
};
enum SiteIndex { WorldIntelGate, PresenterLocks, PresenterLockHelper, PresenterBit3, HubLocksAdd, HubLocksRemove, VictoryPoseBody, VictoryPoseRead, ResultsProgress, SiteCount };
static_assert(std::size(sites) == SiteCount);

inline bool Bytes(uintptr_t at, std::string_view want)
{
    char got[16];
    return want.size() <= sizeof(got) && rb::Read(reinterpret_cast<void*>(at), got, want.size()) && std::string_view(got, want.size()) == want;
}
template <size_t N> constexpr std::string_view Code(const char (&bytes)[N]) { return {bytes, N - 1}; }   // zeros included
inline uintptr_t CallTarget(uintptr_t call) { return rb::Rel32(call + 1); }
inline bool Write(uintptr_t at, std::string_view bytes) { return rb::WriteCode(at, bytes.data(), bytes.size()); }
constexpr auto kNop5 = Code("\x0F\x1F\x44\x00\x00");

// ---- The pieces. Each returns nullptr when applied, or why not ----

inline const char* ApplyWorldIntelGate()
{
    const uintptr_t at = sites[WorldIntelGate].at;
    if (!at) return "not in this build";
    return Write(at + 13, Code("\xEB\x04")) ? nullptr : "write failed";
}

inline uintptr_t lock_add = 0;   // the game's lock add, as the presenter's helper calls it
inline const char* ApplyPresenterLocks()
{
    const uintptr_t site = sites[PresenterLocks].at, body = sites[PresenterLockHelper].at;
    if (!site || !body) return "not in this build";
    if (!Bytes(body - 0x16, Code("\xB8\x28\x00\x00\x00\xE8"))) return "helper start not where expected";
    if (CallTarget(site + 5) != body - 0x16) return "call does not reach the lock helper";
    lock_add = CallTarget(body + 19);
    return Write(site + 5, kNop5) ? nullptr : "write failed";
}

inline const char* ApplyPresenterBit3()
{
    const uintptr_t site = sites[PresenterBit3].at;
    if (!site) return "not in this build";
    if (!Bytes(CallTarget(site + 2) + 0xD, Code("\x0F\xB6\xC1"))) return "callee is not SetBlockBit (movzx eax,cl)";
    return Write(site + 2, kNop5) ? nullptr : "write failed";
}

inline const char* ApplyHubLocks()
{
    const uintptr_t add = sites[HubLocksAdd].at, rem = sites[HubLocksRemove].at;
    if (!add || !rem) return "not in this build";
    if (!lock_add) return "lock add unknown (presenter helper not found)";
    if (CallTarget(add + 25) != lock_add) return "add does not call the lock add";
    if (CallTarget(rem + 25) == lock_add) return "remove calls the lock add";
    if (rb::Rel32(add + 16) != rb::Rel32(rem + 16)) return "add and remove use different owners";
    if (!rb::Untouched(add, 1) || !rb::Untouched(rem, 1)) return "changed by another mod";
    if (!Write(rem, Code("\xC3"))) return "write failed (remove)";
    if (Write(add, Code("\xC3"))) return nullptr;
    DWORD old;                                  // WriteCode refuses to touch our own edit
    if (VirtualProtect(reinterpret_cast<void*>(rem), 1, PAGE_EXECUTE_READWRITE, &old)) *reinterpret_cast<uint8_t*>(rem) = 0xB8;
    return "write failed (add)";
}

// The Results card after an Intel fight (the objectives ticked one by one, then "Completed"). Both calls only hand the card to the UI; the
// presenter goes on to its next step either way, so the rewards and log lines are kept.
inline const char* ApplyResultsCards()
{
    const uintptr_t progress = sites[ResultsProgress].at, presenter = sites[PresenterLocks].at, getter = progress - 0x13;
    if (!progress || !presenter) return "not in this build";
    if (progress <= presenter || progress - presenter > 0x400) return "not in the Intel results presenter";
    if (!Bytes(getter, "\xE8")) return "UI getter call not where expected";
    uintptr_t complete = 0;
    int pairs = 0;
    for (uintptr_t a = getter - 0x60; a < getter; ++a)
        if (Bytes(a, "\xE8") && Bytes(a + 5, "\x48\x8B\xC8\xE8") && CallTarget(a) == CallTarget(getter)) { complete = a + 8; ++pairs; }
    if (pairs != 1) return pairs ? "completed-results call found more than once" : "completed-results call not found";
    return Write(progress + 3, kNop5) && Write(complete, kNop5) ? nullptr : "write failed";
}

// The victory pose after a Fiend Intel fight: the caller's read of the pose name goes through a check that gives no pose when the territory's
// battle scene (row+0xC4) is `intel`: btsc_World_MAI_Talk for every Fiend Intel territory, the Rare mobs and each region's ExBattle.
inline const char* ApplyIntelPose(rb::Name intel)
{
    const uintptr_t body = sites[VictoryPoseBody].at, read = sites[VictoryPoseRead].at, fn = body - 0x2B;
    if (!body || !read) return "not in this build";
    if (!intel) return "the battle scene's name could not be made";
    if (!Bytes(fn, "\x48\x8B\xC4\x48\x89\x58\x08")) return "routine start not where expected";
    int calls = 0;
    for (uintptr_t a = read + 7; a < read + 0x5B; ++a) calls += Bytes(a, "\xE8") && CallTarget(a) == fn;
    if (calls != 1) return "the pose is not read for the routine";
    uint8_t* cave = rb::NearMemory(64);
    if (!cave) return "no memory near the game for the check";
    // The caller tests r8 before the read and uses those flags after it (cmovne rax,r8 right after the read), so the check keeps the flags:
    // without pushfq/popfq an ordinary fight with r8 null took rax = 0 and the game crashed reading [0] (2026-12-09, Grasslands mob camps).
    std::string c;
    const auto rel = [&](uintptr_t to) { const auto d = int32_t(int64_t(to) - int64_t(uintptr_t(cave) + c.size() + 4)); c.append(reinterpret_cast<const char*>(&d), 4); };
    c += Code("\x9C\x50");                          // pushfq; push rax
    c += Code("\x49\x8B\x81\xC4\x00\x00\x00");      // mov rax,[r9+0xC4]     the row's battle scene
    c += Code("\x48\x3B\x05"); rel(uintptr_t(cave) + 48);   // cmp rax,[rip+..]
    c += Code("\x58");                              // pop rax
    c += Code("\x4D\x8B\x89\x04\x01\x00\x00");      // mov r9,[r9+0x104]     the original read
    c += Code("\x75\x03\x4D\x31\xC9");              // jne +3; xor r9,r9     Intel territory: no pose
    c += Code("\x9D\xE9"); rel(read + 7);           // popfq; jmp back
    memcpy(cave, c.data(), c.size());
    memcpy(cave + 48, &intel, 8);
    FlushInstructionCache(GetCurrentProcess(), cave, 64);
    const auto to = int32_t(int64_t(uintptr_t(cave)) - int64_t(read + 5));
    std::string jump = "\xE9";
    jump.append(reinterpret_cast<const char*>(&to), 4);
    return Write(read, jump + "\x66\x90") ? nullptr : "write failed";
}

// Applies every piece it can and logs each one. How many are on
inline int ApplyAll(rb::Name intel)
{
    int on = 0;
    const auto report = [&](const char* piece, const char* why, const char* what) {
        on += !why;
        if (why) rb::Log("%s: OFF, %s (%s stays)", piece, why, what);
        else rb::Log("%s: on (%s is gone)", piece, what);
    };
    report("WorldIntelGate", ApplyWorldIntelGate(), "the gate that hides World Intel in play");
    report("PresenterLocks", ApplyPresenterLocks(), "the player lock while Intel results show");
    report("PresenterBit3", ApplyPresenterBit3(), "the movement block while Intel results show");
    report("HubLocks", ApplyHubLocks(), "the 15 s hold after an Intel hub fight");
    report("ResultsCards", ApplyResultsCards(), "the Results card after an Intel fight");
    report("IntelPose", ApplyIntelPose(intel), "the victory pose after Fiend Intel fights");
    return on;
}

}  // namespace NoPopups
