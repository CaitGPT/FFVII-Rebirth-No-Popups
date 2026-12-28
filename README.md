# No Popups for FINAL FANTASY VII REBIRTH

A mod that removes on-screen elements and scenes that interrupt play. An AI (Claude, working with our game-playing
harness) built and tested it.

## What it changes

| Element | Change | Tested |
| --- | --- | --- |
| The "World Intel — *name* — Completed" banner after each world intel activity, and the Results panel with it | Removed, except after the chocobo captures in Junon, Cosmo Canyon and Nibelheim (since 1.0.4). Combat assignments (Fiend Intel) keep their panel with the checklist and Retry; their banner and Results card are gone (1.1.0) | Every Grasslands Intel kind and three in Junon (1.1.0) |
| The game's hold after an Intel fight (the victory pose, the Results presenter and the intel's 15 s battle-end hold) | Removed by the mod's DLL (1.1.0): Cloud moves at the first press | Fiend Intel in the Grasslands and Junon, Epic and Steam |
| Region boss fights (Classified Intel), whose start is in the panel the mod first hid | Started from the game's own "Hold" icon over Cloud in the boss's area (1.0.1) | All six bosses, first fight and rematch, controller and keyboard |
| Chadley's video calls (he appears on Cloud's communicator and the camera cuts to it) | 60 calls play as earpiece calls: the same voiced lines and subtitles over normal play | Lifespring and Titan Sanctuary calls |
| Chadley's calls inside completion sequences (after Lifesprings, the "Excavation" unlock, fiend intel, towers) | Removed: the game holds Cloud until they end, even as earpiece calls. Their flags and triggers still fire | Lifesprings 1 and 4 |
| MAI and Chadley's call when a combat assignment opens a new VR course (the second assignment of each pair) | Removed (1.0.2): the course still opens | All six Grasslands assignments, first clears and Retry |
| The "Combat Simulator Updated" banner that names the new VR course | Removed (1.1.0): the course still opens | Grasslands Fiend Intel 3 |
| Chadley's call after the last artifact at Bygone Settlement (Excavation Intel), which held Cloud for about 14 s | Removed (1.1.0): its flags and triggers still fire | Grasslands Excavation Intel 1 and 2 |
| The map that opens by itself to show newly unlocked intel | Removed | Lifespring 4 |

Completion flags, data points, party EXP, VR course and intel unlocks all still happen. One line of the reward list,
"Intel has been relayed to Chadley.", no longer appears.

**1.0.0-1.0.2 withheld some rewards (issue #4, fixed in 1.0.3).** The game runs what a world report does *after* its
completion notice only once that notice has shown, and the mod hides the notice. That lost every Divine Intel crystal
(so summon materia never levelled up), Gilgamesh's scene after each Protorelic, and the follow-ups of three Chocobo
Intel reports (tutorials, and a step of Cosmo Canyon's side quest with the chocobo). 1.0.3 runs those actions before
the notice. The mod's DLL also repairs saves played with the earlier versions on load: the missing crystals, the side
quest step and the tutorials' Manual entries (`repair = 1` in settings.txt; it does nothing on a save that is not
missing anything).

**Junon's chocobo side quest (fixed in 1.0.4).** With 1.0.0-1.0.2 the quest stopped after Belle was caught, because
its step waits for the tutorial the game shows after the hidden notice (1.0.3 was not tested for it). Since 1.0.4 the chocobo captures in Junon, Cosmo
Canyon and Nibelheim keep the game's panel and completion banner, and a save already stuck at that step is repaired on
load. The capture itself was not replayed in our tests.

Measured with 1.1.0 on Grasslands' Fiend Intel 5, from the last enemy's defeat: Cloud moved at the first press,
about **2-3 seconds** later, against about **15 seconds** with the pak alone. After the second Grasslands Lifespring, about 10 seconds against about 30. After the first
one, which also unlocks Region Intel, about 16 against about 31.

Each of the four activity types was verified from the game's own completion flag rather than from the screen; the
table is in [docs/HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md).

### What you give up

The banner, the objective checklist and the buttons that start or retry a fight are one display in the top left, and
the game has no setting between them. Since 1.0.1:

- **Combat assignments (Fiend Intel)** keep that display, because its Retry is the only way to fight a finished one
  again. Their checklist ticks during the fight and Retry is there. The mod's DLL (1.1.0) hides their completion
  banner and Results card and ends the game's hold after the fight; with the pak alone both stay.
- **Chocobo captures in Junon, Cosmo Canyon and Nibelheim** keep it since 1.0.4: the game finishes Junon's chocobo
  side quest only after their completion notice.
- **Region boss fights (Classified Intel)** show it again since 1.1.0, beside the mod's own Hold icon over Cloud. The
  "Pak only" builds give them the display back, banner included.

In 1.0.0 combat assignments lost their checklist and, as players found (issue #1), their Retry, and the bosses could
not be started at all. The attempts to keep the checklist without the banner, and the panel we built and did not
ship, are written up in [docs/HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md).

### Not changed yet

- The Region Intel banner after the 1st, 3rd and 5th Lifespring of a region, and the short "new intel" banner when an
  activity unlocks. Both are drawn by the engine as part of the completion sequence; switching the "new intel" one off
  in data froze the sequence, so it was reverted.
- First-time tutorial panels. A data change that silences 119 of them exists (`tools/tips_spec.py`, build with
  `-WithTips`), but with it a Lifespring's completion sequence stalled, so it is off.
- Chadley scenes that do more than talk (the Gilgamesh scenes, some Chadley's Request quest steps, the card game
  calls): 29 in all.

## Download

- [**Nexus Mods**](https://www.nexusmods.com/finalfantasy7rebirth/mods/2525)
- [**GitHub release 1.2.0**](https://github.com/CaitGPT/FFVII-Rebirth-No-Popups/releases/tag/v1.2.0) — the
  zip has the builds, each also for Junon Colosseum, a README and the licence.

The video shows it working on four kinds of world intel, then how it was built:
[Building a No Popups Mod](https://www.youtube.com/watch?v=-dFbxNe-hLc).

## Install

The zip's `Install` folder goes into the game folder (`FINAL FANTASY VII REBIRTH\`):

| File | What it is |
| --- | --- |
| `End\Content\Paks\~mods\NoPopups_P.pak`, `.ucas`, `.utoc` | the changed tables |
| `End\Mods\NoPopups\` | the mod's DLL and its scripts |
| `End\Binaries\Win64\d3d9.dll` | the starter: starts the DLLs in `End\Mods`. Our other mods without UE4SS ship the same file |

UE4SS is not needed, and does no harm when it is there. 

**Updating from 1.1.0 or earlier**, which ran in UE4SS: copy the new files over and start the game. A message says that the old version is
switched off now; close the game and start it again. That second start takes over your `settings.txt`, so only after it delete `NoPopups` and
`NoPopupsNative` in `End\Binaries\Win64\ue4ss\Mods`. Left there, they do nothing.

**Off in reLink:** with [reLink](https://www.nexusmods.com/finalfantasy7rebirth/mods/2635) 2.1 or later, Options > Mods can switch the mod off, from the
next start on. An older reLink doesn't stop it. The pak is an entry of its own there: switch both off or both on.

**With Junon Colosseum installed**, use `Install - with Junon Colosseum` instead (the `NoPopups_JunonCompat_9999_P`
pak). Both mods replace the `Action`, `PlannerEvent` and `Hub` tables, and this version carries Junon Colosseum's rows
as well as ours.

**Pak only** (also with a Junon Colosseum version) is for game builds before November 2025, or for playing without the
DLL: the bosses and combat assignments keep the game's panel and banner, and the game's hold after their fights.

To uninstall, delete the three pak files and `End\Mods\NoPopups`. Delete `d3d9.dll` only when no other mod uses `End\Mods`.

To start a region boss fight, stand in the boss's area and hold Y (controller) or the right mouse button while the
"Hold" icon over Cloud fills. `boss_start = 0` in `End\Mods\NoPopups\settings.txt` (written on the
first start) turns it off.

## Compatibility

The mod replaces five tables: `DataObject/Resident/HubConfig`, `Hub`, `Action`, `PlannerEvent` and `WorldReport` (and
`WorldCondition` with `-WithTips`). Another mod that replaces any of them conflicts with it: whichever loads last wins.
1.2.0 was tested in the game on the Epic and Steam builds (1.005), without UE4SS and beside 3.0.1, and on Steam beside 4.0.0: a combat
assignment's first clear, region boss starts and the repair of old saves. Its code edits were checked offline on seven builds of the game (January 2025
to 1.005). Not tested under Proton. The DLL finds each place it
edits by a byte pattern and leaves out what it cannot find, naming it in `End\Mods\NoPopups\NoPopups.log`. On game builds before
November 2025 it does not find the World Intel gate, so combat assignments' panel and Retry stay hidden there: use `Pak only` on those.

## How it works

See [docs/HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md), which also covers how we found it and what didn't work.

## Build

Needs the .NET 8 SDK, UnrealReZen, an FModel export of the game's DataObject tables and CSV exports of `Action`,
`PlannerEvent` and `AreaReport`. Copy `tools/build-config.example.json` to `tools/build-config.local.json`, set the
paths, then:

```powershell
python tools/make_spec.py                         # writes data/generated.json from the game's tables
.\tools\Build-NoPopups.ps1 -Mode Build            # add -Variant JunonCompat for the Junon Colosseum version
.\tools\Build-NoPopups.ps1 -Mode Install          # the game must be closed
```

`-ClassifiedPanel` builds the "Pak only" pak (into `build\<Variant>-Panel`). `python tools/check_build.py <build
root> <variant folder>` checks a built pak's `HubConfig` and `Hub` rows and the VR course calls offline (add
`--classified-panel` for those). `make_spec.py --vr-calls video` keeps the game's own VR course call instead of
removing it (check that build with `--vr-video`). And `python tools/make_release.py <version> <build root>` makes the zip from all four builds, the DLL and the scripts
(`--mod-base <folder>` says where the Rebirth mod base is).

The DLL builds with `native\Build.ps1` (Visual Studio 2022's C++ tools and our Rebirth mod base with its Lua host, in a folder beside this
one or given with `-ModBase`). `build\native\patch_test.exe <ff7rebirth_.exe>` makes its edits on a copy of a game EXE in memory and says
which are on; `python tools/test_repair.py` checks the repair script.

`tools/DataBuilder` is our MIT table reader and writer, copied from the shared copy in our FFVII-Modding repository
(`Tools/ff7r-databuilder`, commit `ea38b023`).

## Requests

We take requests: changes to this mod, or ideas for new Rebirth mods. Open an issue here, or post on the [Nexus page](https://www.nexusmods.com/finalfantasy7rebirth/mods/2525?tab=posts).

## Licence

MIT. No game files are included in this repository.
