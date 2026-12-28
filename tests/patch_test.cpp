// patch_test <EXE file> ...    Makes No Popups' code edits on a copy of the game's EXE in memory (never the file) and checks the bytes.
// Exit code: how many builds had a piece off, other than WorldIntelGate, which the builds before November 2025 don't have.
#include <internal.h>
#include "patches.hpp"

static bool Changed(uintptr_t at, std::string_view now) { return NoPopups::Bytes(at, now) && !rb::Untouched(at, now.size()); }

int wmain(int count, wchar_t** files)
{
    using namespace NoPopups;
    if (count != 2) {                           // one process per EXE: the library keeps the file it read
        int bad = 0;
        for (int i = 1; i < count; ++i) bad += _wsystem((L"\"\"" + std::wstring(files[0]) + L"\" \"" + files[i] + L"\"\"").c_str()) != 0;
        return bad;
    }
    rb::exe = reinterpret_cast<uintptr_t>(LoadLibraryExW(files[1], nullptr, DONT_RESOLVE_DLL_REFERENCES));
    if (!rb::exe) { printf("%ls: can't be loaded\n", files[1]); return 1; }
    rb::FindCode(sites);
    const rb::Name intel{0x12345678, 0};
    const char* why[] = {ApplyWorldIntelGate(), ApplyPresenterLocks(), ApplyPresenterBit3(), ApplyHubLocks(), ApplyResultsCards(), ApplyIntelPose(intel)};
    const char* names[] = {"WorldIntelGate", "PresenterLocks", "PresenterBit3", "HubLocks", "ResultsCards", "IntelPose"};
    printf("%ls\n", files[1]);
    for (int i = 0; i < 6; ++i) printf("  %-15s %s\n", names[i], why[i] ? why[i] : "on");
    bool ok = true;
    for (int i = 1; i < 6; ++i) ok &= !why[i];
    if (!why[0]) ok &= Changed(sites[WorldIntelGate].at + 13, "\xEB\x04");
    if (ok) {
        ok &= Changed(sites[PresenterLocks].at + 5, kNop5) && Changed(sites[PresenterBit3].at + 2, kNop5) && Changed(sites[ResultsProgress].at + 3, kNop5);
        ok &= Changed(sites[HubLocksAdd].at, "\xC3") && Changed(sites[HubLocksRemove].at, "\xC3");
        // The check itself, run: a copy with `ret` in place of the jump back, in both kinds of territory and with either flag
        const uintptr_t read = sites[VictoryPoseRead].at;
        const auto* cave = reinterpret_cast<const uint8_t*>(rb::Rel32(read + 1));
        ok &= Changed(read, "\xE9");
        ok &= cave[31 - 1] == 0xE9 && rb::Rel32(uintptr_t(cave) + 31) == read + 7;
        uint8_t* run = rb::NearMemory(128);
        const uint8_t head[] = {0x49, 0x89, 0xC9, 0x48, 0x85, 0xD2, 0x48, 0xC7, 0xC0, 0x07, 0, 0, 0};   // mov r9,rcx; test rdx,rdx; mov rax,7
        const uint8_t tail[] = {0x74, 0x03, 0x49, 0xFF, 0xC1, 0x4C, 0x01, 0xC8, 0xC3};                  // jz +3; inc r9; add rax,r9; ret
        memcpy(run, head, 13);
        memcpy(run + 13, cave, 30);
        const auto data = int32_t(cave + 48 - (run + 13 + 16));
        memcpy(run + 13 + 12, &data, 4);
        memcpy(run + 43, tail, sizeof(tail));
        uint8_t row[0x110] = {};
        const auto go = [&](rb::Name scene, uint64_t flag) {
            const uint64_t pose = 1000;
            memcpy(row + 0xC4, &scene, 8);
            memcpy(row + 0x104, &pose, 8);
            return reinterpret_cast<uint64_t (*)(void*, uint64_t)>(run)(row, flag);
        };
        ok &= go(intel, 0) == 7 && go(intel, 5) == 8 && go({5, 0}, 0) == 1007 && go({5, 0}, 5) == 1008 && go({intel.index, 1}, 0) == 1007;
    }
    printf("  %s\n", ok ? "PASS" : "FAIL");
    return !ok;
}
