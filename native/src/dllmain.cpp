// No Popups: gives the player control back during and after Intel fights, keeping every reward (patches.hpp), and runs the Lua scripts that
// start the region boss fights and repair saves of earlier versions. No UE4SS: built on the Rebirth mod base and its Lua host.
#include <rb_lua.h>
#include "patches.hpp"

static bool Ready()
{
    if (const std::wstring old = rb::OldFolder("NoPopups"); !old.empty()) rb::CopyOnce(old + L"\\settings.txt", rb::ModFolder() + L"\\settings.txt");
    NoPopups::ApplyAll(rb::MakeName(L"btsc_World_MAI_Talk"));
    rb::lua::Start();                           // logs what goes wrong; the edits above stay on either way
    return true;
}

RB_START({
    .id = "NoPopups", .name = "No Popups", .version = "1.2.0",
    .old_folders = {"NoPopups", "NoPopupsNative"},
    .search = [] { rb::FindCode(NoPopups::sites); return true; },   // a missing piece is left out, not the mod
    .ready = Ready,
})
