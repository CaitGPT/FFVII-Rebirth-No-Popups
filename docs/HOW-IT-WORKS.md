# How it works

## The world intel banner

Each world intel activity on the map (Lifesprings, Remnawave Towers, Combat Assignments and others) is a row of the
`Hub` table. Its `ConfigID` names a row of `HubConfig`, which holds a set of switches for how that hub behaves. One of
them is `DisableWorldReportNotify`.

The game already sets it to 1 on the configs used by hubs that never announce world intel (chocobo stops, treasure
spots, level hubs, `HubConfig_World_DisableNotification`). It is 0 on the configs world intel uses:
`HubConfig_WorldNormal` and the `HubConfig_WorldReport_*` rows, plus their `_Demo` and `_Media` variants.

The mod sets it to 1 on those 13 rows (`data/no-popups.json`).

## What we observed

Tested on 2026-11-12 on Grasslands Lifespring 1 (Cragshade Lifespring, hub `Area_1200_Hub_1_2`), from one save made
in front of it, once without the mod and once with it. Our harness played the Lifespring's minigame, then tried to move
Cloud every second.

| | Without the mod | With the mod |
| --- | --- | --- |
| "World Intel — Expedition Intel 1: Cragshade Lifespring — Completed" banner | shown, about 6 s | not shown |
| `stfArea1200_Hub1_02_Clear`, `stfWorldReport_Finish_GRASA_003` | set | set |
| "Received 10 data points for the grasslands", "5 party EXP gained" | listed | listed |
| "Intel has been relayed to Chadley." | listed | not listed |
| Time before Cloud could be moved | about 26 s | about 20 s |

In both runs the rest of the wait is the Lifespring's own sequence: the Region Intel banner and Chadley's call
("Confirmed—data received."), which this version doesn't touch. Only a Lifespring has been tested; the other world
intel types use the same configs, so they should behave the same, but that hasn't been seen yet.

## Chadley's video calls

A Chadley call is an `Action` row (type 1) naming a chain of `PlannerEvent` steps: each step is one voiced line or a
few commands, linked by `NextPE`. Two kinds exist, and the voiced lines are the same in both (talker `ComChadley`):

| | Video call | Earpiece call |
| --- | --- | --- |
| Action exclusion | `eclTypePlanEvent` | `eclTypePlanLiveWin` (e.g. `actCmn_Chadley_PV0510`) |
| Opening step | command 55 (camera `oblCmn_Camera_ChadoryCall`) + 15 (communicator with a lip-sync asset, the movie screen `FA2200_01_MovieDisplay` and the talker) | command 15 alone: `["", "TEMP_Communicator_Actor", "Ch02"]`, integers `0,0,5000,0,0,0,1,1` |
| Closing step | 63 + 14 | 14 |
| Lines | skippable | not skippable |

Command arguments come in blocks of 32 strings and 16 integers per command. Some calls also swap the face on the screen
(64) or fire a game trigger (25, e.g. `trg1200_COL30_GRASA_01_Free_vr`, which unlocks a VR course).

`tools/make_spec.py` finds every action whose chain opens a video call and rewrites it as an earpiece call: exclusion
`eclTypePlanLiveWin`, the earpiece opening, 63 and 64 dropped (the commands around them kept), lines unskippable. It
only touches chains that do nothing but talk, branch (29, 38) and fire triggers (25), where only Chadley, the VR
announcer and Cloud speak, and none of whose steps another chain uses. That is 82 chains (95 actions, 522 steps);
29 that move characters, fade or play effects are left alone and listed in the generator's report.

Tested on the first Lifespring's call (`PV_COMON_9510`): the lines played as subtitles over normal play, with no camera
cut and no communicator screen.

## Why one call is removed

A Lifespring runs an action group: photo mode off, Cloud's analysis pose (`PV_LSCMN_0015`, an event), the minigame,
the reward list and the hub clear (type 200). Cloud's pose is released by `actCmn_LifeSpot_Analysis_MotionOff`, which
the region's `HubGroup` row runs after its notification, in `acgCmn_LifeSpot_Clear_1st_Chadlie` together with
Chadley's call, or in `acgCmn_LifeSpot_Analysis_Motionoff_PhotoModeRelease` without it. The game gives control back
only when that group ends. As an earpiece call, the first Lifespring's call still held Cloud for its 16 seconds. So
`actHub_LifeSpot_Clear_1st_Chadlie` becomes a type-12 action (the game's own flag-only type, used by 284 actions) that
sets the call's end flag `stfWorldMap_FirstClear_LifeSpot_Chadlie`, as if it had played. No other hub group has a
Chadley call in it.

## The Region Intel banner (not removed yet)

"New region intel is now available." appears when a region's Lifespring hub group reaches a new state (1, 3 and 5
Lifesprings in the Grasslands). The group then runs `actHub_AreaReport_*_open` (type 205, which opens an `AreaReport`
entry). We turned those into type-12 actions that set the entry's open and unread flags directly; the entry still
opens, but the banner still showed, so the engine draws it from the group's state change itself. The hub group has no
switch for it, and removing its states would leave Cloud held for good. Hiding it needs a runtime script. The type-12
change is kept: it's harmless and shows the flags the 205 action sets.

## Measured control

Same save, Lifespring 1. Times from the minigame's end are read off the OBS recording (one frame a second); times from
the Region Intel tutorial pause come from the harness's telemetry file, sampled every 0.2 s.

| Build | Minigame end to control | Tutorial pause to control |
| --- | --- | --- |
| Unmodded | about 31 s (Completed banner, Region Intel banner, tutorial, Chadley video call) | |
| Banner removed, call as earpiece | | about 30 s (the call held Cloud to its last line) |
| 0.2: the first-Lifespring call removed | about 16 s (Region Intel banner, tutorial, the end of Cloud's pose) | about 10 s |

## Completion sequences (0.3)

A completion sequence gives control back only when every action it runs has ended. Besides the first Lifespring's
call, these run Chadley calls: all four action lists of `HubGroup` rows, the four notify fields of `WorldReport` rows,
and every action group that contains `actCmn_LifeSpot_Analysis_MotionOff` (for example
`acg1200_LifeSpot_Analysis_Motionoff_PhotoModeRelease_Craft_1`, which runs `actCmn_Chadley_PV0502` after the second
Grasslands Lifespring). `tools/make_spec.py` makes every converted call found there a type-12 action that keeps its
end flags and triggers (25 calls). Calls whose chains fire a trigger (command 25) keep playing, as earpiece calls.

The map that opens by itself to show new intel is `actHub_ShowNaviMap` / `actCmn_ShowNaviMap_<area>` (type 43). They
become type 12 too.

Tested on Grasslands Lifespring 4, same save, telemetry sampled every 0.2 s: from the Check press to control, 50 s
with 0.2 (Chadley's "transmuter chip" call, the "Excavation Intel 1" banner, the map) and 25.6 s with 0.3, of which
about 15 s is the minigame. What remains after the minigame: the reward list, a ~3 s "new intel" banner, the end of
Cloud's pose.

### Tried and reverted

- **`Hub.NotifyOnActivated = 0`** on the 55 hubs that announce their activation. The "new intel" banner went, and
  Cloud stayed frozen in the Lifespring pose for good: the hub group runs its after-notification actions, which
  release him, only once that notice has shown.
- **`HubGroup.Usage` 1 → 0** on the Lifespring groups (they are the only Usage-1 groups): the Region Intel banner
  still showed.
- **First-time tutorial tips** (`tools/tips_spec.py`, 119 tips: their Type-37 actions become Type 12 that set the
  tips' view flags and fire their close trigger; WorldCondition tip steps become close-trigger steps). With it, a
  Lifespring's minigame never started once and its completion sequence stalled once. Built with `-WithTips` only.
- **A UE4SS hook on `EndUserWidget:AddToViewportEx`** to name the Region Intel banner's widget: it loads (with an empty
  pre-callback, Junon Colosseum's pattern), but none of these widgets go through it.

## Side effects (audit, 0.3)

What each change reaches beyond what it was meant for, from the game's tables (2026-11-13). "Seen" means observed in
play; the rest is from the data and still needs a test.

**The notify switch (`DisableWorldReportNotify`).** The 13 configs cover every kind of world intel: towers (type 0),
Chocobo Intel (1), Fiend Intel (3), Lifesprings (4), Phenomenon Intel (5), Divine Intel shrines (6), Excavations (7),
Classified Intel (10) and Moogle Intel (11). Besides the completion banner it also removes:

- the combat assignment checklist at the top left (`EventProgress_Mission_Cell`). Seen by the owner: with no
  checklist, they missed one of three objectives without knowing until afterwards;
- the "Intel has been relayed to Chadley." message log line. Seen;
- possibly the same progress display in the other activities that have one (Moogle Intel, Excavations, Chocobo Intel,
  Phenomenon and Classified Intel). Not tested.

The owner wants the tick-box results popup at the end of a combat assignment (`MissionResult`) to stay gone, and the
checklist back.

**The 25 silenced calls (type 12).** These lines never play now, not even over the earpiece. What the player no longer
hears:

- after a region's Lifesprings (`..._Craft_1/2` groups): Chadley announcing new Transmuter chips. The recipes still
  unlock;
- after a region's combat assignments (`HubGroup_Area_*_ExSubjugation`): Chadley's call about the region's last
  challenge;
- the region-completion reports (`WorldReport_GRASA_31`, `JUNOA_26`, `CORLA_31`, `GONGA_26`, `CSMOA_31`,
  `NIBLA_25`);
- Chadley's tower calls in Junon, Gongaga and Cosmo Canyon (`HubGroup_Area_*_Tower`);
- the first Lifespring's call.

Flags and triggers are kept, so the unlocks still happen, but the player isn't told about them.

**The 82 earpiece calls.** Their lines can no longer be skipped. They now play during free movement, so a fight,
another conversation or a cutscene can start mid-call. Some of these calls unlock a VR course with a trigger at the
end (command 25). Whether that trigger still fires when a call is cut short hasn't been tested.

**The map pop-ups (type 43 to 12).** `actHub_ShowNaviMap` runs from 99 places: tower start-ups, Region Intel tiers and
others. Six `actCmn_ShowNaviMap_<area>` run when a place is discovered. The map no longer shows where the new intel
is; the icons are still on the map.

**Region Intel (type 205 to 12).** The entry opens and Classified Intel unlocks (seen in Junon and the Grasslands).
Anything else the 205 action does on top of the two flags would be missing. Nothing has been noticed so far.

**Not changed:** first-time tutorial panels still pause the game, and the "new intel" banner when a hub activates
still shows (it can't be removed by table without freezing Cloud).

**Compatibility.** The pak replaces whole tables: `Action`, `PlannerEvent`, `HubConfig` and (since 1.0.1) `Hub`. Another mod that changes
any of them conflicts, and whichever pak loads last wins outright. The JunonCompat build carries Junon Colosseum's
version of those tables as it was at build time. After a Junon Colosseum update, the compat build must be rebuilt, or
it will undo that update's changes to those tables.

## Classified Intel could not be started (issue #1, 1.0.1)

A player reported that the start prompt for a region's boss fight was missing (Jabberwock, "Classified Intel: The
Wyvern Awoken"). Classified Intel is a different kind of hub from the Fiend Intel combat assignments: `Hub.Type` 10,
one per region (`Area_1200_Hub_7_0`, `Area_1300_Hub_7_0`, `Area_2200_Hub_7_1`, `Area_2400_Hub_7_0`,
`Area_2500_Hub_7_0`, `Area_2600_Hub_5_0`, plus a `_Demo` and a `_Media` row). They use `HubConfig_WorldReport_SysOpen`,
which 1.0.0 sets `DisableWorldReportNotify` on.

When the hub is active, the game shows its objective in the world intel panel at the top left: "World Intel /
Defeat the Jabberwock / Engage Enemy", with the button to press. That panel is the display the switch hides (the
same one that carries a combat assignment's checklist), so with 1.0.0 the "Engage Enemy" prompt never appears.

Seen in the game on 2026-11-23 (Epic 1.005, Junon Colosseum 1.2.1 installed, harness on master eadf5ba5). There was
no save with a Classified Intel open and not yet fought, so the test used a save where Jabberwock had been beaten
(library save `0567706bd4ac`) and set its flags back in memory through a development Lua console
(`stfWorldReport_Visit/Start/Finish/Chadlie_CSMOA_031` and `stfArea2500_HubEx_00_Clear` cleared, then Visit set):

| Build | At the Wyvern's arena |
| --- | --- |
| No mod | panel shown: "Defeat the Jabberwock", "Engage Enemy" ([shot](issue-1/without-mod.jpg)) |
| 1.0.0 (`NoPopups_JunonCompat_9999_P`) | the hub is active (Destination marker on the compass) but no panel and no prompt ([shot](issue-1/with-1.0.0.jpg)) |
| 1.0.1 (same pak, fixed) | panel and "Engage Enemy" shown ([shot](issue-1/with-fix.jpg)) |

**The first fix (d725ed0, now only in the "Pak only" builds, called "Without UE4SS" up to 1.1.0).** The Classified Intel hubs get their own copies of their config (`HubConfig_NoPopups_Classified`,
`_Demo`, `_Media`, cloned from `HubConfig_WorldReport_SysOpen` and its twins with the switch left off), and the 8
`Hub` rows point at them. Towers, Phenomenon and Excavation Intel, which share `SysOpen`, keep the switch.
`Hub` becomes a fourth table the pak replaces; the JunonCompat build starts from Junon Colosseum 1.2.1's `Hub`, which
differs from the game's. The cost: Classified Intel keeps its panel, and with it its completion banner, as in the
unmodded game. That is six fights in the whole game.

**The fight starting, seen on 2026-11-23.** The game's own tutorial ("Classified Foes") says it: "Upon arrival, hold
Y to lure out your foe" ([shot](issue-1/tutorial-hold-y.jpg)). No library save had a Classified Intel open and not
fought, so one was made by editing a copy of a Chapter 2 save (`908407128fdf`, before Midgardsormr, party level 17):
three story flag bits set offline, `stfHubGroup_GRASA_ExSubjugation_Open`, `stfHubGroup_GRASA_ExBattle_Open` (what
the region's opening leaves behind) and `stfWorldReport_Visit_GRASA_031`. It is in the save library as
`01168da42a25`, marked as edited. Each run: a fresh game, that save, a walk to Quetzalcoatl's arena in the
Grasslands ("Classified Intel: Winged Lacertilian of Yore"), MAI's warning, then Y held for 5 s.

| Build | World Intel panel | Y held 5 s |
| --- | --- | --- |
| No mod | "Defeat the Quetzalcoatl / Engage Enemy" ([shot](issue-1/q-without-mod-panel.jpg)) | Quetzalcoatl comes out, fight starts ([shot](issue-1/q-without-mod-fight.jpg)) |
| 1.0.0 (`NoPopups_JunonCompat_9999_P`) | none; Destination marker only ([shot](issue-1/q-1.0.0-no-panel.jpg)) | nothing, twice |
| 1.0.1 `NoPopups_JunonCompat_9999_P`, Junon Colosseum 1.2.1 installed | shown ([shot](issue-1/q-fix-compat-panel.jpg)) | fight starts ([shot](issue-1/q-fix-compat-fight.jpg)) |
| 1.0.1 `NoPopups_P`, Junon Colosseum's pak out | shown ([shot](issue-1/q-fix-standard-panel.jpg)) | fight starts ([shot](issue-1/q-fix-standard-fight.jpg)) |

So the hidden panel is what blocked the fight: the "hold Y" input belongs to it. Only Quetzalcoatl was run; the
other five Classified Intel use the same hub type and config, so they had the same fault and get the same fix.
The fights were not played out (the party is level 17), so the completion banner and rewards after one were not
seen.

### Starting the fights without the panel (tried 2026-11-23, not in a build)

The owner asked whether these fights could be started some other way, from our own prompt, the map icon or the World
Intel page, instead of giving the panel back. What "Engage Enemy" and "Retry" call is native: the panel
(`UEndEventProgressDisplay`) and its handler have no reflected functions, and the game has no other way to start them.
The Hub table names a state trigger for each hub, and UE4SS Lua can send one with `UEndFieldAPI.SendStateTrigger`.
All runs used Epic 1.005 and harness master eadf5ba5, with the trigger sent from the development Lua console.

**Classified Intel: this works.** The trigger is `trg1200_Hub_Open_7_0`, the hub's `ActivatedStringArguments[1]`. In the
level's `StateChange` table it switches the arena on, whether it was off or finished.

| Save, build | Where it was sent | Result |
| --- | --- | --- |
| `01168da42a25` (not yet fought), 1.0.0, no panel | at the arena | Quetzalcoatl comes out, fight starts ([shot](issue-1/trigger-starts-quetzalcoatl.jpg)) |
| same, after the boss is set to 1 % HP and hit | | normal results (1,200 EXP, 6 AP, 221 gil, [shot](issue-1/trigger-quetzalcoatl-results.jpg)); `stfArea1200_HubEx_00_Clear` and `stfWorldReport_Finish_GRASA_031` go from false to true |
| `01168da42a25` again, 1.0.0 | where the save loads, about 350 m from the arena | the party is moved to the arena and the fight starts ([shot](issue-1/trigger-from-afar-quetzalcoatl.jpg)) |
| `0567706bd4ac` (Quetzalcoatl beaten), no mod | at Bearer of Grudges, about 1.6 km away | rematch: the party is moved and the fight starts ([shot](issue-1/trigger-rematch-quetzalcoatl.jpg)); after it, "Quetzalcoatl defeated", flags still set. The camera ended up inside a rock after this long move |
| `0567706bd4ac`, 1.0.0 | in Cosmo Canyon (another region) | nothing |

So a small Lua part could give Classified Intel its own start while the panel stays hidden. It could be a prompt in
the arena, or a button on the World Intel page or the map for the region the player is in. Keyboard and pad make no
difference to the trigger itself, since no key is involved. Our own prompt was not built or tried. The plan for it is
the game's Triangle/Hold field icon through `UEndMenuAPI.ShowFieldTargetIcon`, with Lua reading the key.

**Fiend Intel retries: this does not work.** A completed combat assignment (Hub.Type 3, e.g. `Area_1200_Hub_2_3`,
"Fiend Intel 2: Bearer of Grudges") is retried from the same panel, and 1.0.0 hides it too: at the spot there is no
panel and no Retry ([shot](issue-1/fiend-retry-1.0.0-no-panel.jpg)). Without the mod, the panel shows the checklist
and "Retry" ([shot](issue-1/fiend-retry-vanilla-panel.jpg)). Holding Retry brings the fiends back into the field, and
the fight starts when you reach them ([shot](issue-1/fiend-retry-vanilla-after-hold.jpg)).

The hub's `trg1200_Hub_Restart_2_3` did nothing at the retry point, sent with each of the three send functions. In the
level's `StateChange` table it only resets MAI's radio line for `Grassland_mob_12`. Bringing the fiends back is the
job of the enemy territory `Grassland_mob_12`, and no reflected function brings back a cleared territory:

- `InvalidateTerritoryEncount` only switches encounters on or off. It was not tried.
- `StartReinforcementsWave` would spawn enemies outside the assignment, without its checklist or completion.

A retry without the panel would need native code: find the panel's retry in the game's code and call it from a DLL.

### What 1.0.1 ships (owner's choice, 2026-11-24)

The owner chose: bosses started by our Lua, Fiend Intel given its panel back.

**Classified Intel: `boss_start.lua`.** For each of the six bosses it knows the hub's trigger,
its arena (the location volumes named in `DetectorStringArg[1]`) and the flag that opens it (`ActivateStoryFlagID`).
Twice a second it checks four things:

- the boss is open, and `stfWorldMap_Hub_Prohibition` (the hubs' story switch-off) is not set;
- Cloud stands in the arena;
- no fight is on, the game is not paused, and the field controls are free;
- the start has not just been used: after a start, nothing more until the fight has come and gone.

While those hold, it shows the game's own field icon (`UEndMenuAPI.ShowFieldTargetIcon`, state Hold, Triangle) over
Cloud. The icon draws the right glyph by itself: Y on a pad, the mouse on keyboard. Its ring fills while Y or the
right mouse button is held, for the game's own hold time (`UEndPlayerCharacterConfig.SecretEnemy_IconInputTimeMax`,
2.5 s). Then the script sends the trigger with `UEndFieldAPI.SendStateTrigger`. Only a press that starts in the arena
counts. After the fight the icon comes back, as the game's panel offers a rematch.

Two things learnt on the way:

- The arena volumes are split into several actors (e.g. `LocationVolume_Hub_A_7_1a` and `_1b`), all with the hub's
  name as their `LocationId`.
- `IsOverlappingActor` reads false for them even with Cloud inside, so the test is by position: within a volume's
  radius (their bounds are round) and height.

**Fiend Intel: back to the game's panel.** The 42 `Hub.Type` 3 rows point at copies of their config
(`HubConfig_NoPopups_FiendIntel`, `_Demo`, `_Media`, cloned from `HubConfig_WorldNormal` and its twins) with the
switch left off. Lifesprings and the other intel that share `WorldNormal` keep the switch. The Classified Intel
whitelist moved to `data/classified-panel.json`, built only with `-ClassifiedPanel` for the "Without UE4SS" paks.
`tools/check_build.py` checks a built pak's rows offline:

- the 13 switched configs;
- the copies, equal to their sources except the switch;
- every Type 3 row on its matching copy, and the Type 10 rows untouched (or on the Classified copies);
- no other `Hub` row changed.

It passes on all four builds and fails when a build is checked against the wrong layout.

**Seen in game, 2026-11-24** (Epic 1.005, harness master eadf5ba5; every start logged by the script's `boss_log`):

| Boss (hub) | Save | Controller | Keyboard and mouse |
| --- | --- | --- | --- |
| Quetzalcoatl (`Area_1200_Hub_7_0`) | `01168da42a25`, not yet fought | first fight: started, normal results ([shot](issue-1/boss-start-results-quetzalcoatl.jpg)), `stfArea1200_HubEx_00_Clear` and `stfWorldReport_Finish_GRASA_031` false to true | rematch: started ([shot](issue-1/boss-start-fight-keyboard.jpg)), Clear set |
| Jabberwock (`Area_2500_Hub_7_0`) | `0567706bd4ac`, all beaten | started, Clear set | started, Clear set |
| Great Malboro (`Area_2400_Hub_7_0`) | same | started, Clear set | started, Clear set |
| Tonberry King (`Area_2200_Hub_7_1`) | same | started, Clear set | started, Clear set |
| Zuu King (`Area_2600_Hub_5_0`) | same | started, Clear set | started, Clear set |
| Mindflayer (`Area_1300_Hub_7_0`) | same | started, Clear set | started, Clear set |

How the rows were checked:

- On the beaten save, each run cleared `stfArea<area>_HubEx_00_Clear` in memory first. The fight set it again.
- `stfWorldReport_Finish_*` was left set. It is written once, when the hub first completes. A first run that cleared
  it too (Jabberwock) left it false after the fight, because the saved hub state is already complete. Only
  Quetzalcoatl's first fight shows it being written.
- Each fight was ended by setting the boss to 1 % HP through the development console and hitting it once.
- The icon looks like this: [pad](issue-1/boss-start-icon-pad.jpg), [keyboard](issue-1/boss-start-icon-keyboard.jpg).
  It hides while the main menu is open ([shot](issue-1/boss-start-menu-hides-icon.jpg)); Y is Save there.

The completion banner did not show after any of these fights.

Fiend Intel, on the beaten save at "Bearer of Grudges":

- The 1.0.1 compat build shows the panel and Retry ([shot](issue-1/fiend-retry-1.0.1-panel.jpg)).
- Holding Retry brings the two Elfadunks back ([shot](issue-1/fiend-retry-1.0.1-after-hold.jpg)).
- The fight runs with its checklist and time limit ([shot](issue-1/fiend-retry-1.0.1-fight.jpg)). It was left to
  the party's AI and was over 72 s later; whether by a win or by the time limit was not seen.
- After it the panel offers Retry again ([shot](issue-1/fiend-retry-1.0.1-after-fight.jpg)), and holding it brought
  the fiends back a second time (0 fiends before, 2 after).

A run seen to fail, or one abandoned part-way, was not tried.

**Bare setup.** The standard build alone, with everything else set aside:

- the other paks, the `End/Mods` plugin loader (FF7RML, FF7RModMenu) and every other UE4SS mod, including our UE4SS
  1.005 fix;
- only the harness's telemetry reader stayed, because the harness cannot see the game without it.

Results:

- Quetzalcoatl on `01168da42a25` started from the pad ([icon](issue-1/bare-standard-icon.jpg),
  [fight](issue-1/bare-standard-fight.jpg)).
- On `0567706bd4ac` the keyboard rematch was played out by hand to "Quetzalcoatl defeated"
  ([icon](issue-1/bare-kb-icon.jpg), [end](issue-1/bare-kb-results.jpg)).
- Bearer of Grudges' Retry brought the fiends back.

**The "Without UE4SS" paks (owner's choice (b), 2026-11-24).** These are for players without UE4SS: the bosses keep
the game's panel. Both were run on `01168da42a25`, with Quetzalcoatl not yet fought:

- **Compat pak** (ucas 5D10A415, with Junon Colosseum and no boss script installed): the panel shows "Defeat the
  Quetzalcoatl / Engage Enemy" ([shot](issue-1/dataonly-panel.jpg)). Holding Y started the fight. The results came
  as usual, with "Intel has been relayed to Chadley" and 10 data points
  ([shot](issue-1/dataonly-results.jpg)). `stfArea1200_HubEx_00_Clear` and `stfWorldReport_Finish_GRASA_031` went from
  false to true, and afterwards the panel offers the rematch. The completion banner itself was not caught on screen:
  a press during the fight's intro opened photo mode over that moment.
- **Standard pak** (ucas CCD497E8, Junon Colosseum's pak out): the panel was shown
  ([shot](issue-1/dataonly-standard-panel.jpg)). The first hold went to the "Classified Foes" tutorial, which opens
  there, as it does without the mod. The second hold started the fight ([shot](issue-1/dataonly-standard-fight.jpg)),
  and both flags were set after it.

**Not run in game:** the Steam build.

## Combat assignments held Cloud after the VR course call (issue #2, 1.0.2)

A player reported after 1.0.1 that combat assignments "never end": after the last enemy the game stayed in a cutscene
state, the menu button offered only "continue or go back to the title screen", and the map button did nothing.

**What the game does.** Each region's combat assignments come in pairs (`HubGroup_Area_<area>_VRCource_<n>`, two hubs
each). The second assignment of a pair opens one of Chadley's VR courses. The course's `Colosseum` row runs
`PreNotifyActionOrActionGroupID` (`acg<area>_VRCourse_<n>`: a UI flag and `actCmn_Chadley_PV<n>500`) inside the
assignment's completion sequence. That call (`PV_COMON_0550`, `3500`, ...) branches (command 29) on how many of the
region's assignments are done, to one call per course (`PV_COMON_0505`, `3100`, ...). Partway through its lines, that
call fires the course's trigger (`trg<area>_COL30_<region>_0<n>_Free_vr`, command 25), which moves a world state to
`..._ShowUI` and shows "Combat Simulator Updated / <course> / The combat simulator has been updated".

**What 1.0.1 changed.** 1.0.0 hid the completion display of combat assignments, and with it this notice chain. 1.0.1
gave them the display back (for Retry), so the chain ran again. Its calls were among the 82 the mod plays as earpiece
calls. An earpiece call can't be skipped, and inside a completion sequence the game holds Cloud until the call ends.

**Seen in game, 2026-11-25** (Epic 1.005, 1.0.1 "Install - with Junon Colosseum", slot 13 with no Grasslands
assignment done, all six Grasslands assignments in turn, the party fighting without input):

| Assignment | What its win completes | 1.0.1 |
| --- | --- | --- |
| Fiend Intel 1 (Venorat) | nothing | control back |
| Fiend Intel 2 (Enmidunk) | VR course 1 | control back, menu opens ([shot](issue-2/1.0.1-vr-course-1-menu-opens.jpg)); course open, the call's end flag set |
| Fiend Intel 2, Retry | (already done) | control back, Retry offered again |
| Fiend Intel 3 (Mi) | nothing | control back |
| Fiend Intel 5 (Aggrevrikon) | VR course 3 | control back |
| Fiend Intel 6 (Thunderclaw) | nothing | control back |
| Fiend Intel 4 (Mandrake), the region's last | VR course 2 and all six | **held**: after the Results ([shot](issue-2/1.0.1-last-assignment-results.jpg)), MAI and Chadley spoke over the earpiece ([MAI](issue-2/1.0.1-held-mai-line.jpg), [Chadley](issue-2/1.0.1-held-chadley-line.jpg)) with the field prompts gone; 48 s after the fight Cloud could not move (0.00 m) and the menu did not open. Released after about 80 s ([shot](issue-2/1.0.1-released-after-call.jpg)) |

The hold we saw ended. We could not make it last for good, but it is the state the report describes, and nothing else
in the completion of a combat assignment changed between 1.0.0 and 1.0.1. The other paths match the game's own data
apart from the cloned `HubConfig` row: we walked every field of the 42 hubs, their hub groups, world intel rows and
action groups, and none of the 40 actions they reach is changed by the pak.

**What 1.0.2 does** (`tools/make_spec.py`):

- The 22 calls the VR course notices reach (the 6 notice calls and the 16 course calls they branch to) are no longer
  turned into earpiece calls. Their actions keep the game's exclusion (`eclTypePlanEvent`).
- Each course call's first step, the one that opens the call (call camera and communicator, no line), now fires that
  call's course trigger and ends the call. The branch, the trigger, the actions and their end flags
  (`stfChadleyCall_<region>_AnyVRCource_Open`) stay the game's. Nothing is said, and nothing waits on a line.
- `--vr-calls video` leaves the game's own video call instead, as a fallback.
- The rule that keeps a shared call step as it is now also covers a call's first step. This keeps the 16 course calls
  out of the earpiece conversion and changes nothing else: 60 calls (73 actions) are converted now, against 82 (95).

`tools/check_build.py` checks the 22 actions (unchanged) and all 197 steps of their calls (unchanged, except the 16
first steps, which must carry exactly their call's trigger and end). It passes on all four builds and fails when a
silent build is checked as a video one.

**Seen in game with the 1.0.2 build** (JunonCompat, ucas `94CCEE61`), from a library save with five Grasslands
assignments done:

- **Fiend Intel 4, first clear:** the course notice showed ([shot](issue-2/1.0.2-course-notice-no-call.jpg)). No MAI
  or Chadley line played, and the field prompts stayed. 48 s after the fight Cloud moved 2.7 m, and the menu opened
  and closed ([shot](issue-2/1.0.2-control-back.jpg)). `Hub4_01_Clear`, `Finish_GRASA_017`, `Subjugation_6_Clear`,
  `VRCource_2_Open` and the call's end flag were all set.
- **Fiend Intel 4, Retry played to a win:** control back, Retry offered again.
- **Quetzalcoatl** (library `01168da42a25`, not fought): the Hold icon appeared ([shot](issue-2/1.0.2-boss-hold-icon.jpg)),
  and holding the right mouse button 2.5 s started the fight ([shot](issue-2/1.0.2-boss-fight-started.jpg)).

Not run in game: the "Without UE4SS" paks and the plain "Install" pak. Their only change from 1.0.1 is the same
Action/PlannerEvent rows, checked offline. Chadley's VR course list was not opened; the course's open flag and its
notice were checked instead.

**Performance.** 1.0.1's boss start runs on the game thread twice a second: about a dozen reads, and nothing more
while no region boss is open. When a boss is open and its arena isn't loaded, it looks for the arena's volumes
(`FindAllOf("EndLocationVolume")`) every 5 s; that cost has not been measured. The heavy lag during these tests came
from elsewhere: the UE4SS log showed another mod's runtime stalling the game thread for about 11 s at a time.

## Junon Colosseum

Junon Colosseum also replaces `Action`, `PlannerEvent` and `Hub`, and pak `JunonColosseum_999_P` loads after `NoPopups_P`
(a pak's number before `_P` sets its order). `-Variant JunonCompat` applies the same changes to Junon Colosseum's
tables and names the pak `NoPopups_JunonCompat_9999_P` so it loads last. The two mods change no rows in common. Tested
with Junon Colosseum enabled: the Lifespring behaved as with the standard pak. Junon Colosseum's own content was not
played in that test.

## Packaging

DataBuilder writes the changed tables; UnrealReZen packs them into `NoPopups_P.pak/.ucas/.utoc`. The build then writes the
10 bytes every Rebirth `.ucas` starts with over the start of UnrealReZen's `.ucas`, as Training Dummy does. In
UnrealReZen's output the first compressed block is its 44-byte container header chunk, and the table is the second
block, so this spoils only the header chunk. The build script checks that before writing.

UnrealReZen gives each build a new container ID, so two builds of the same tables aren't byte-identical. The table
inside is.

## Verified on four kinds of world intel

The banner is drawn by one shared display, so removing it once removes it everywhere. We checked that in the game
rather than assuming it, on 2026-11-15, with the mod installed and nothing else driving the result. Each completion
is read back from the game's own story flag, not from the screen:

| Activity | Where | Flag read back |
| --- | --- | --- |
| Fiend Intel (combat assignment) | Junon Fiend Intel 2: Zemze Breaks | `stfWorldReport_Finish_JUNOA_013` |
| Expedition Intel (lifespring) | Cragshade Lifespring, Grasslands | `stfWorldReport_Finish_GRASA_003` |
| Activation Intel (tower) | Eastern Seaboard Tower, Grasslands | `stfWorldReport_Finish_GRASA_006` |
| Divine Intel (Titan sanctuary) | Sanctuary 1, Grasslands | `stfWorldReport_Finish_GRASA_007` |

In all four the banner and the Results panel never appear, the side notices and rewards arrive as usual, and the
field prompts stay live. On the combat assignment, measured from the end of the fight: about 12.7 seconds before the
player could move without the mod, about 2.4 seconds with it.

The ordinary end-of-battle Results screen is untouched, and still appears. It is a different display from the world
intel banner, which is the one that carries the activity's name and its objective checklist.

### Both builds checked in game

The release ships two builds of the same change set (see the README). Both have now suppressed a banner in
play on the Epic build:

| Build | What it was checked on | Result |
| --- | --- | --- |
| `NoPopups_JunonCompat_9999_P` | the four activities above, 2026-11-15 | no banner; movement back 2.4-3.3 s |
| `NoPopups_P` (the default) | Cragshade Lifespring, 2026-11-15, a second time on a clean save | no banner; movement back 3.3 s, `stfWorldReport_Finish_GRASA_003` False to True |

The two builds share an identical `HubConfig` base table and apply the same 13-row change, so the table that
removes the banner is the same in both; the separate run confirms it rather than inferring it.

## The objective checklist: tried, and given up

Combat assignments show a checklist of their objectives in the top left while you fight. `DisableWorldReportNotify`
hides that too, because it is part of the same display. We spent a day trying to keep it:

1. **A separate config for combat assignments.** `HubConfig` has no switch that separates the checklist from the
   completion banner, and combat assignments (`Hub.Type` 3, 42 rows) share `HubConfig_WorldNormal` with lifesprings
   (type 4) and sanctuaries (type 6). So we added `HubConfig_NoPopups_Mission` and its `_Demo`/`_Media` twins with
   the switch off, and pointed the 42 combat assignment hubs at them, which made `Hub` a fourth table the pak
   replaces. It worked: the checklist came back. So did the banner, the Results panel and the Chadley line. They are
   one display, and there is no switch between them.
2. **Drawing our own checklist.** Every objective has its own `CompleteStoryFlag` and a `ViewString` text key, so a
   UE4SS Lua panel can read the flags and draw the list itself. We built that, including identifying which assignment
   you are in from the enemy on screen (the `ResearchTarget` table joins an enemy's book ID to its world report, 42
   of 42, with no clashes), and watching the flags so the boxes tick during the fight as they do in the base game.

   It works, and it is in this repository's tag `v1.1.0` under `ue4ss/`, switched off in `settings.txt`. We did not ship it on,
   because it means asking players to install UE4SS for a panel the game already knows how to draw, and because a
   redrawn checklist is a copy of the game's, not the game's.

The release removes the popups and loses the in-fight checklist. The objectives are still listed in the intel menu.

## How we found it

1. The game's source headers list `EEndMenuReportNotifyKind` (WorldReport, BattleMission, Colosseum, ChadleyReport,
   Hub) and a `ReportProgressWidget` (`Report_Content_Window`). That widget turned out to be the map journal's page,
   not the banner.
2. A search for the notify flag found `DisableWorldReportNotify` in the `HubConfig` row struct. The table's values
   (1 on hubs that never announce, 0 on world intel) suggested it was the switch, so we built that first.
3. We tested it in the game before writing anything else.

## Dead ends

- **Container with Rebirth's 16-byte prefix.** Prepending the prefix to UnrealReZen's `.ucas` and shifting its block
  offsets (the step Junon Colosseum uses for its own containers) crashed the game at start-up, three times, with an
  access violation at `ff7rebirth_+0x884281`. The table block read back byte-identical, so the crash comes from the
  container header UnrealReZen writes, which retoc can't parse either.
- **A Lua script logging every widget the game shows.** `RegisterHook` on `/Script/UMG.UserWidget:AddToViewport` and
  `/Script/EndGame.EndUserWidget:AddToViewportEx` / `AddToPlayerScreenEx` at mod load registered fine, then crashed
  the game at start-up on every launch (seven launches). With the hooks off it loaded normally. The table change made
  the script unnecessary, so the mod has no Lua.

## Without UE4SS (1.2.0)

Up to 1.1.0 the part beside the pak was two UE4SS mods: a native one with the code edits, and Lua scripts. 1.2.0 is one DLL on our Rebirth
mod base:

- `native/src/patches.hpp` has the same edits at the same places. The places are looked for in the EXE file on disk, and an edit is only
  written where the running code still equals the file, so another mod's change there is left alone.
- The victory pose check needs the number of the name `btsc_World_MAI_Talk`. 1.1.0 looked for it once a second until the game had made it;
  1.2.0 asks the game to make it, which gives the same number.
- `boss_start.lua` and `repair.lua` are unchanged. The mod base's Lua host runs them on the game's thread, once per frame, so the gate that
  held back their first call to the game is gone; they start 15 seconds after the first frame.

`tests/patch_test.cpp` makes the edits on a copy of an EXE in memory, checks the bytes, and runs the victory pose check with an Intel and an
ordinary territory and with either state of the processor flag it has to keep.
