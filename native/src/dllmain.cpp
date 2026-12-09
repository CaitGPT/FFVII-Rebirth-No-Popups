// No Popups (native part): gives the player control back during and after Intel fights, keeping every reward.
//
// A UE4SS C++ mod for UE4SS 3.0.1 on FINAL FANTASY VII REBIRTH (Epic or Steam). At start it makes a few in-place
// code edits (patches.hpp), each found by a byte pattern that must match exactly once; an edit it cannot place safely
// is left out and named in NoPopupsNative.log. It calls no game function and hooks nothing in Unreal (no ProcessEvent,
// no game-thread callbacks), so it behaves the same under Proton.
//
// One background thread looks up the name btsc_World_MAI_Talk (the battle scene of every Fiend Intel territory) in
// the game's name table, about once a second until the name exists, and then arms the victory pose check.
#include <Windows.h>
#include <Mod/CppUserModBase.hpp>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>

#include "patches.hpp"

namespace NoPopups
{
    constexpr const char* Version = "1.1.0";

    std::mutex log_mutex;
    std::filesystem::path mod_dir;
    void Log(const std::string& line)
    {
        std::lock_guard guard(log_mutex);
        static size_t written = 0;
        if (written > 256u << 10) return;
        SYSTEMTIME t;
        GetSystemTime(&t);
        char stamp[32];
        std::snprintf(stamp, sizeof(stamp), "%02d:%02d:%02d.%03dZ ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
        std::ofstream f(mod_dir / "NoPopupsNative.log", std::ios::app);
        f << stamp << line << "\n";
        written += line.size() + 14;
    }

    std::atomic<bool> stop{false};
    void WatchNames()
    {
        uint32_t block = 0, at = 0;
        const auto t0 = std::chrono::steady_clock::now();
        while (!stop) {
            const int64_t index = Patches::FindName("btsc_World_MAI_Talk", block, at);
            if (index >= 0) {
                InterlockedExchange64(const_cast<int64_t*>(Patches::intel_blueprint), index);
                const auto s = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - t0).count();
                char line[128];
                std::snprintf(line, sizeof(line), "IntelPose: armed, btsc_World_MAI_Talk is name %lld (after %lld s)",
                              (long long)index, (long long)s);
                Log(line);
                return;
            }
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }

    class Mod : public RC::CppUserModBase
    {
    public:
        Mod()
        {
            ModName = STR("NoPopupsNative");
            ModVersion = STR("1.1.0");
            ModAuthors = STR("CaitGPT");
            ModDescription = STR("No Popups: control back during and after Intel fights");
            wchar_t path[MAX_PATH]{};
            HMODULE self{};
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               reinterpret_cast<LPCWSTR>(&Log), &self);
            GetModuleFileNameW(self, path, MAX_PATH);
            mod_dir = std::filesystem::path(path).parent_path().parent_path();   // ...\NoPopupsNative\dlls\main.dll
        }
        ~Mod() override { stop = true; }

        void on_unreal_init() override
        {
            Log(std::string("start: No Popups native ") + Version);
            std::string skip;
            if (std::ifstream f(mod_dir / "skip.txt"); f) {
                skip.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
                Log("skip.txt: " + skip.substr(0, 120));
            }
            Patches::ApplyAll(Log, skip);
            if (Patches::intel_blueprint) std::thread(WatchNames).detach();
        }
    };
}

#define MOD_EXPORT __declspec(dllexport)
extern "C"
{
    MOD_EXPORT RC::CppUserModBase* start_mod() { return new NoPopups::Mod(); }
    MOD_EXPORT void uninstall_mod(RC::CppUserModBase* mod) { delete mod; }
}
