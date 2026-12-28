# Changelog

## 1.2.0

- No UE4SS needed any more: one DLL (`End\Mods\NoPopups\NoPopups.mod.dll`) makes the code edits of 1.1.0 and runs the two scripts (region
  boss start, repair of earlier versions' saves). `End\Binaries\Win64\d3d9.dll` starts it. What the mod does in the game is the same.
- With reLink 2.1 or later, the mod can be switched off in Options > Mods, from the next start on. Without reLink it starts by itself as before. Its game files
  (`NoPopups_P`) stay in effect until they are removed.
- The zip's "Without UE4SS" folders are now called "Pak only"; they are for game builds before November 2025.
- Updating: the old UE4SS part is switched off by itself and its `settings.txt` is taken over. `settings.txt` is now written on the first
  start instead of being in the zip.
- The game's own loading can get stuck, rarely, on a black screen. The mod repairs that fault on game version 1.005 (not in the "Pak only" folders).
- One log, `NoPopups.log`, in place of `NoPopupsNative.log`.
- Left out: the development scripts that were off by default (the last version with them is the tag `v1.1.0`).

## 1.1.0 - 2026-12-09

- New: a native part, `NoPopupsNative` (a UE4SS C++ mod, in the "Install" folders), gives control back as soon as an
  Intel fight ends. After a Fiend Intel fight the game held Cloud for about 12 s (the victory pose, the results
  presenter's locks and the intel's own battle-end hold); now he moves at the first press. Rewards, data points, EXP,
  the "Combat assignments updated" notice and the completion flags are kept. It edits a few places in the game's code,
  each found by a byte pattern that must match once, calls no game function and hooks nothing in Unreal, so it
  behaves the same under Proton. A piece it cannot place is left out and named in `NoPopupsNative.log`.
- Changed: Fiend Intel (combat assignments) no longer show the completion banner or the Results card. Their panel
  stays, with the checklist ticking during the fight, "Engage Enemy" and Retry. Without UE4SS they keep the panel and
  banner as in 1.0.4.
- Fixed: under Proton (Linux, Steam Deck) the UE4SS part could stop the game at start-up, by asking for the game
  thread while UE4SS was still starting mods. It now makes its first such call from the game thread once the player
  exists, and queues nothing before.
- Removed: the "Combat Simulator Updated" banner that names a newly opened Chadley's combat simulator battle after a
  pair of Fiend Intel. The battle still opens as in the game. Checked in game on Grasslands' Fiend Intel 3: no banner;
  the course's open flag was set; Cloud moved at every press after the fight.
- Removed: Chadley's video call after the last artifact at Bygone Settlement (Grasslands Excavation Intel 1, "That's
  quite the transmuter chip you've found"), which held Cloud for about 14 s. The tool that converts calls skipped it
  because its steps are shared with a call no action starts; such calls no longer count. It now ends like the first
  Lifespring's call: its flags and quest triggers are set without the call. Checked in game: control back 14 s after
  the dig (33 s before), chip, data points and EXP shown, Excavation Intel 1 and the quest's chip flag set.
- Tested in game on the Epic build (1.005): every Grasslands Intel kind the mod touches (Lifesprings 1-6, towers
  2-6, Fiend Intel 3-5, Sanctuary 2, Excavation Intel 1 and 2) and, in Junon, a Fiend Intel, a tower and a Lifespring.
  No banner, Results card or call; Cloud moved at the first press (after Excavation Intel, 13-14 s after the last dig,
  the game's own dig and reward sequence); data points, EXP and completion flags kept, including the thresholds that
  open Region Intel, a Craft unlock and the all-towers flag. The release zip itself: "Install - with Junon Colosseum"
  with our other mods, "Install" with nothing else, and "Without UE4SS" (panel and banner back, control after the
  game's hold of about 15 s), each on Grasslands' Fiend Intel 5; "Install" on the Steam build (1.005), same result.
  Not tested: Proton, Divine Intel sanctuaries 1 and 3, Chadley's story spots on a first visit, regions after Junon.

## 1.0.4 - 2026-11-26

- Fixed: Junon's chocobo side quest stopped after Belle was caught: the yellow chocobos stayed and Wainwright could
  not be woken (reported on Nexus with 1.0.0; we did not test whether 1.0.3 also stopped it). The quest's "catch Belle" step waits for the capture to finish and then for the
  chocobo tutorial that the game shows after the "World Intel Complete" notice, which the mod hid. The chocobo captures
  in Junon, Cosmo Canyon and Nibelheim now keep the game's own world intel panel and completion banner (Grasslands'
  capture never had them), so they finish as in the game without the mod. The same report said a capture could not
  be resumed after the lookouts spotted you; with the panel back the game's own retry applies. We did not replay a
  capture in testing (our harness cannot catch chocobos): this fix was checked in the game's tables and by reading the
  running game's memory, where the new setting for these captures is loaded.
- New: saves already stuck at "catch Belle" are repaired on load (UE4SS part, `repair = 1`). Checked in game on a save
  edited into that state: about a minute after loading, the step cleared and the quest moved on to "Head to the
  Wainwright's Hut". We did not walk to Wainwright and talk to him.
- Changed: every repair now waits about a minute of play after a load before it acts, so a reward the game is still
  handing out is never given twice, and it runs again when a save is loaded again in the same session. About two
  minutes after a load, once there is nothing left to give back, it stops checking until the next load, and it writes
  to repair-log.txt only when it repairs something. Rechecked in
  game with the wait: a sanctuary cleared with 1.0.2 got its crystal (one trigger, about a minute after loading), and
  a save missing Gilgamesh's tutorial flag and the Nibelheim chocobo Manual entry got both back. Protorelic scenes are
  still not replayed. With the released build, the stuck save and the sanctuary save were each repaired once and
  the repair then went quiet; a save with nothing missing wrote nothing in three minutes.

## 1.0.3 - 2026-11-25

- Fixed: Divine Intel sanctuaries gave no crystal, so summon materia never levelled up (issue #4). The game hands out
  the crystal in an action it runs only after the "World Intel Complete" notice, and the mod turns that notice off, so
  the action never ran. The same was true of the actions after each Protorelic (Gilgamesh's scene) and after three
  Chocobo Intel reports (their tutorials, and in Cosmo Canyon a step of the side quest with the chocobo). They now run
  before the notice, which stays hidden. In our test a Titan sanctuary took Titan Materia from ★1 to ★2 again, with
  the crystal and the same flags as the game without the mod.
- New: saves played with 1.0.0-1.0.2 get back what they missed (the UE4SS part, `repair = 1` in settings.txt): the
  summon crystals for every sanctuary already cleared, Cosmo Canyon's side-quest step, and the tutorials' Manual
  entries. It reads the save first and does nothing on a save that is not missing anything. Chadley's call after each
  sanctuary and Gilgamesh's Protorelic scenes are not replayed. The "Without UE4SS" builds have no repair. Checked in
  game on a save that cleared a sanctuary with 1.0.2 (crystal back, Titan ★2) and on a save that was not affected
  (nothing done). The side-quest step and tutorial entries were checked against saves, not in game.

## 1.0.2 - 2026-11-25

- Fixed: finishing the second combat assignment of a pair, which opens a new VR course in Chadley's combat simulator,
  could leave the game in a cutscene-like state after the fight: the field prompts gone, the menu and map not
  working (issue #2). The course's notice plays MAI and Chadley's call inside the assignment's completion, and since
  1.0.1 (which gave combat assignments their panel back) that call ran as an unskippable earpiece call that held
  Cloud. In our test it held him for about 80 seconds after the region's last assignment.
  Now that call is removed: the course still opens and the game's "Combat Simulator Updated" notice still shows, but
  nobody speaks and control comes straight back. We played all six Grasslands assignments on 1.0.1 to find the hold,
  then checked the fix in game on the one that held (a first clear and a Retry) and on a region boss's Hold start.
- Chadley's calls that become earpiece calls: 60 now (the 22 calls these notices use are left out of that and handled
  as above).

## 1.0.1 - 2026-11-24

- Fixed: Classified Intel (each region's boss fight, e.g. Jabberwock in Cosmo Canyon) could not be started (issue #1).
  The game starts it from the world intel panel ("Engage Enemy"), which the mod hid along with the banner. A new UE4SS
  part shows the game's own "Hold" icon over Cloud in the boss's area: hold Y or the right mouse button and the boss
  comes out, for the first fight and for rematches. The panel and the banner stay hidden. Checked on all six bosses,
  with a controller and with keyboard and mouse.
- Fixed: a finished combat assignment (Fiend Intel) could not be retried, for the same reason. Fiend Intel keeps the
  game's panel now: its checklist and Retry are back, and so is its completion banner.
- New: the UE4SS part needs RE-UE4SS FF7R. Without UE4SS, the "Without UE4SS" builds give the region bosses the game's
  panel back instead (and their banner with it).
- The pak now also replaces the `Hub` table. Players with Junon Colosseum still use the JunonCompat build, which is
  built on Junon Colosseum 1.2.1's tables.

## 1.0.0 - 2026-11-15

First public release. The mod removes the world intel completion banner and the Results panel with it, turns 82 of
Chadley's video calls into earpiece calls, removes the calls inside completion sequences, and stops the map opening
by itself. Verified in game on four kinds of world intel - a combat assignment, a lifespring, a tower and a Titan
sanctuary - each read back from its own completion flag.

Known trade-off: combat assignments lose their in-fight objective checklist, which the same switch hides.

Earlier, unreleased:

- 0.3: Chadley's calls inside completion sequences are removed (25 calls, flags and triggers kept); the map that opens
  by itself after new intel unlocks is removed. Experimental, off by default: silencing 119 first-time tutorial tips.
- 0.2: 82 of Chadley's video calls play as earpiece calls (same lines, no camera cut). The call after the first
  Lifespring is removed, because the game holds Cloud until it ends. Region Intel entries open through flag-only
  actions (the banner itself still shows). A Junon Colosseum-compatible build.
- 0.1: removes the "World Intel — Completed" banner (`HubConfig.DisableWorldReportNotify` on the 13 world intel
  configs). Tested on a Grasslands Lifespring.
