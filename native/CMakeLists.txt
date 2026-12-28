cmake_minimum_required(VERSION 3.22)
# No Popups. Use Build.ps1. MOD_BASE: the Rebirth mod base, compiled into the DLL with its Lua host.
project(NoPopups LANGUAGES CXX)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
add_subdirectory("${MOD_BASE}" modbase EXCLUDE_FROM_ALL)
add_subdirectory("${MOD_BASE}/lua" lua EXCLUDE_FROM_ALL)
add_library(NoPopups SHARED "src/dllmain.cpp")
target_link_libraries(NoPopups PRIVATE rebirth_lua)
target_compile_options(NoPopups PRIVATE /W4)
set_target_properties(NoPopups PROPERTIES OUTPUT_NAME "NoPopups.mod")
rebirth_relink_helper(NoPopups)   # NoPopups-reLink.dll: reLink starts the mod through it

# Offline check of the code edits (tests/); not shipped.
add_executable(patch_test "../tests/patch_test.cpp")
target_include_directories(patch_test PRIVATE "src" "${MOD_BASE}/src")
target_link_libraries(patch_test PRIVATE rebirth_mod_base)
