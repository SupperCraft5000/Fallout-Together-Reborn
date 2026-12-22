# Status (2026-12-13)

Playable over two PCs on Fallout 4 1.11.240 with real saves. Patch numbers below refer to the commit history, commits carry the same order, see [HISTORY.md](HISTORY.md).

## Works (verified)
| What | Evidence |
|---|---|
| Build of all Fallout targets (launcher, client, server, runner, bot) | xmake releasedbg, MSVC 14.44 |
| Server starts, listens (default port 10578) | smoke test |
| `FalloutBot`: headless client signs in | `scripts/test-server-bots.ps1`: wrong password refused, 2 and 3 bots accepted and see each other |
| Real Address Library IDs, same behaviour on 1.10.163 | all 159 uses recalculated: identical addresses |
| Address port 1.10.163 → 1.11.240 | 138 of 139 code IDs (Ghidra, see `data/ghidra-report-1-11-240-0.md`), `ctor` rebuilt in the client, RTTI complete except 2 removed types and 3,233 of 3,235 RTTI IDs; two independent paths agree on all 82 shared ones |
| Precision of the port | cross-validation against 1.11.191 (Address Library + CommonLibF4): functions 0 errors at gap size 4 |

## Milestone 2026-10-30: first game test passed (1.10.163)
`scripts/test-ingame.ps1`: the client starts in the real game with F4SE 0.6.23, connects by auto-connect, the
server creates the cell's objects, the bot sees the player as another player. The script then ends the game.
Open from this run: empty player name, log messages `activated object has no parent` and
`Form id not found for magic add target`, game with two real clients, longer session (`-Hold`).

## Milestone 2026-10-30: first game test on 1.11.240 (one client)
The client starts, reaches Red Rocket, connects to the server and sends quests and actors. Exiting ran cleanly (log "skipping engine teardown"), without a crash and without a dump.
The log had no errors limited to 1.11.240 apart from seven warnings "neither a local or remote component" (actor without a server ID yet, it arrived a few milliseconds later; rated as a timing window, not checked).

## Milestone 2026-10-30: two clients on 1.11.240
Two instances on one PC, both connected. According to the game test it runs, remote characters and quest updates arrive in the log, no crash. With two clients each instance loads for about 80 seconds, and the window appears frozen during that time.
New in the log: `MagicService::OnNotifyAddTarget: Failed to retrieve effect by id` (twice), not investigated. The test copy contains Creation Club `.esl` files, the clients report 19 instead of 8 mods.
Not checked: combat, saves, two PCs over a network, longer session.

## Status 2026-10-30 evening: single exe and real save
`FalloutTogetherReborn.exe` ran with the built-in server and a real save (level 57): loading, connecting, no crash. Only one client, on the test copy.
**Open:** The game ended at 17:04:09 without the player doing anything according to the player, 52 s after connecting and 6 s after a location change (`HC_ChangeLocationRainingHandler`). Exit code 0, no dump, no disconnect, no `Exitsave`, so a departure from the main loop and not a crash. `Game is shutting down` appears at every end and does not prove an intentional exit. Since patch 0020 the log shows whether the window was closed (`Window message`, `Window close command`). If the line is missing, the end came from the game itself.
Open log messages from this run:
- `OnEquipmentChangeEvent: failed to find server id` (about 130 times) and `neither a local or remote component`, clustered at cell changes. Such equipment events are lost until the actor has its server ID. Whether the equipment is right afterwards is unchecked.
- `Object not found for form id 1` (11 times) right after connecting, cause open.
- `Never found requested cookie` (8 times): actors were removed before the response came, probably harmless.

## Milestone 2026-10-30: two PCs on LAN (build ec824cad)
Host with built-in server, the other player visible in the host's log from 19:00:56 (`New entity remotely managed`, equipment is created). No crash until 19:03. Only the host's log is evaluated, the run was still active during evaluation.
- `Form id not found for magic add target, form id: 0` (1365 times, almost all 19:01:51–19:02:08, about 70 per second): local event without a target, queued under key 0 and overwritten, so log flood without memory growth. Should be throttled, or dropped without an entry for target 0.
- `Failed to retrieve object to activate` (twice, 19:01:17): the other player's activation did not find its object. Visible consequence unchecked.
- `OnNotifyAddTarget: Failed to retrieve effect by id 4B24F` (once).
- `Health change event form id component not found` (16 times), new compared to the one-client run.

## Status 2026-10-30: host save and own character (not tested in the game)
- **Stage 1:** The host's starter shares a save over TCP 10578 (`SaveShare` in `Starter.cs`), the player's starter stores it under the host's file name with the current time and deletes it when the game ends. The first test with the name `FTRHost_<time>.fos` ended with separate spawn points and two clicks on "Continue", probably because the game evaluates the naming scheme (client log missing, cause unproven). Loading goes through "Continue" in the main menu, so without game addresses. Transfer tested locally (identical file, wrong password refused, no leftovers). Not tested: two PCs, firewall, whether "Continue" really takes this file, Steam Cloud (the file can be uploaded during play).
- **Stage 2 (part):** `TP_FIGURE_MODE=save` writes inventory and SPECIAL to `figure.bin` every 60 s when playing with your own save, `apply` applies them in the host's world 10 s after connecting (`UpdateFigure` in `DebugService.cpp`, patch 0021). Compiled, never run. The file contains server mod IDs and therefore only fits with the same mod list. `SetActorInventory` removes the inventory of the host copy. Still missing: appearance (`TESNPC`), level, perks, quest items of the copy.
- **Automatic loading:** `BGSSaveLoadGame::LoadGame` is OG `0xCDE9F0`, NG `0xBEE760` (same strings). The NG path goes through `0xBF98D0` (manager, name, -1, 0, 1, 0). `BFD8E0` loads from manager `+0x60`/`+0x68` when flag `0x4` is set in `+0x40`. The setter has not been found yet and the structure differs in 1.10.163, so this is not used.

## Status 2026-10-30 evening: autostart, appearance, host exit (patch 0022, not tested in the game)
- LAN test with host save: both at the same place (`New entity remotely managed` 19:59:02), no dump.
- **Autostart:** IAT hook on `GetPrivateProfileStringA` (two callers in 1.11.240, `0x17F0905`, `0x17F097B`) returns the command `LoadGame "<name>"` for `sStartingConsoleCommand` when `TP_AUTOLOAD` is set. `LoadGame`/`load` is in the command table entry at file offset `0x2EFA1C0`. Log: `Loading save on start`. If it fails, the game stays in the main menu. Whether the command loads at this point is open.
- **Appearance and name:** `figure.bin` also contains `TESNPC::Serialize` (with `MarkChanged(0x2000800)`) and the name. `ApplyFigure` loads this onto the player's base form and calls `QueueUpdate`. Then `Close` and a reconnect, because the appearance is only transferred with the spawn request. Old characters without appearance stay readable but must be rewritten. Risk: `Load` changes the base form of the running player.
- **Host exit:** On connection loss in starter sessions (`TP_AUTOCONNECT`) the client shows a message and closes the window (`UpdateHostLost`). The loss is only detected after the connection timeout.

## Status 2026-10-30 evening: character automatically from your own save (patch 0023, not tested in the game)
With the host save and "bring your own character", the starter starts the game twice. First start: `TP_FIGURE_MODE=capture`, `TP_AUTOLOAD` on your own save, the client connects, writes `figure.bin` and closes the window. `figure.bin.source` remembers the save, and if the character is newer than it, this start is skipped. Second start: host save with `apply`. Two starts instead of loading twice in one run, because loading at runtime would only work through untested engine addresses. Character IDs of taken-over host saves are in `hosts.txt`, `SaveShare.Newest` skips them. If the first start hangs in the menu because automatic loading fails, the player must load there manually.

## Status 2026-10-30 evening: version check and new starter (patch 0024)
LAN test confirms: host save, own character and autostart work according to the player.
- **Version check:** `BUILD_COMMIT` does not change across our builds. So the starter sets `TP_BUILD` (the package's build ID) for client and server, and `AuthenticationRequest.Version` and the check in `GameServer` use it. Before the game starts, `SaveShare.CheckHost` queries build and game version over TCP (`FTR2 HELLO`). Differences and an unreachable host stop the start. Tested locally: same, different build ID, different game version, no host. The refusal by the server and `ShowRefusal` (plain text for version, mods, password, full) are only compiled.
- **Starter:** terminal-style interface (`Pip`, `PipCheck`, `PipButton`, `StatusView`) with step list, spinner and bar. In-game progress comes from `logs\tp_client.log` (`ReadLog`). Deliberately without Bethesda's marks and characters.

## Bug 2026-10-30: fell through the world on respawn (patch 0027, untested)
`RespawnPlayer` teleported to the cell centre through `GetCOCPlacementInfo`, a leftover from Skyrim. Now the player gets up where they fell. Entirely without `MoveTo` they stayed tilted and could not jump, because the animation graph and character controller are only reset by the move. So `MoveTo` onto their own position, 16 units higher (patch 0028, animation confirmed). After that jumping and the AP and ammo display were still missing, because only the life state bit was cleared. Patch 0029 called `Actor::Resurrect` for this (vtable slot 0xCC, two `bool` parameters, the declaration had only one), but on the player that replaces `currentProcess` and broke the weapon and shooting. The right call is `PlayerCharacter::SetLifeState(0)` (slot 0x105, OG `0xE9C0C0`, NG `0xD57980`, patch 0030, confirmed by the user in the LAN test with build `6e3f0df8-7C197844`). The 10 seconds of invulnerability from `RunPostDeathUpdates` remain.

## Bug 2026-10-30: client dies and lands in the main menu (patch 0025 guard, patch 0026 cause)
Game test with patch 0026 passed: `Player is down` twice, respawn fine according to the user.
**Cause (patch 0026, game test pending):** The game recalculates bit 18 of `Actor+0x43C` (OG `0xD71E60`, ID 1085880, NG `0xC5B2B0`). A value stored on the reference takes precedence (`ExtraData`, lookup `0x292940`), then the base form flag (`+0x70`, bit 1), then aliases (extra `0x88`). Real saves probably carry "not essential" after the prologue, and that beats our flag. Fresh test characters do not have the value, which is why the respawn worked there. `HookUpdateEssential` sets the bit again after the calculation, as long as `g_keepPlayerEssential` applies. That the player really carries the value is derived from the code, not measured in memory. The first check in patch 0025 also queried the base form and therefore constantly reported "Respawn mode was lost"; the `essential: true` in the log was worthless, because it was read after setting.

Client log of the LAN test: character applied and reconnected, then a reload at 20:34:26 without a disconnect and without a respawn entry. So the character probably died normally instead of bleeding out through `RunRespawnUpdates`. The protection (`SetPlayerRespawnMode`) is only set with the server settings on connecting, and reloading and `TESNPC::Load` can reset it. `RunRespawnUpdates` now checks it every second and sets it again. Log lines: `Respawn mode was lost`, `Player is down`, `Player died outside of the respawn system`. Why the game went to the main menu instead of the last save is open.

## Status 2026-10-30 night: cleanup (build `cd748d95-2DAD111D` runs according to the user)
Removed: Skyrim targets and Skyrim client, `Code/skyrim_ui`, `Code/one_ui`, `Code/admin`, semantic-release, Docker, upstream issue templates and the Sentry upload task. The mouse cursors are now in `Code/client/assets`.
Open: `#if TP_SKYRIM` in about 50 files, Discord integration with the upstream application ID, conventions and names in the code such as `TP_`, `Tilted`.

## Status 2026-10-31: Steam network tested (`Tools/steamtest`)
Two PCs connected under app ID 377160 through `P2P SDR`, relay `fra`. Setup about 2 s, median 30 to 33 ms, no packet loss while both ran. That was 2 packets per second, not game traffic. Direct connections (ICE) are off, because `steamwebrtc64.dll` crashed in the test. Open: whether Valve allows this use.

The tunnel in the starter (`package/Tunnel.cs`) is included. Tested over an artificial line with 30 ms and 3 % loss: bots with a real server, two players, hard abort with immediate restart, wrong password, version check, 20 MB save. According to the user the connection then also worked over the real Steam network between two PCs in a game session.

## Status 2026-10-31: settlement sync stage 1
Placing, moving and scrapping run through `WorkshopService` and the messages `RequestWorkshopChange`/`NotifyWorkshopChange`. Changes wait on the receiving side until the workbench is loaded. Confirmed by the user on two PCs. Log lines: `Workshop event` on the builder's side, `Workshop sync: placed` on the receiver's.

## Status 2026-10-31: settlement sync stage 2 (receiving side tested in the game)
The server remembers the latest state per object and sends it to everyone joining, with `Replay`. This lives only in memory and ends with the server, buildings persist through the host's save. When replaying, the client first looks for an equal object at the current and original spot (`FindClosestReferenceOfType`), so nothing is built twice if the save already holds it or a client reconnects. Log line: `Workshop sync: ... is already here as ...`. `scripts/test-server-bots.ps1` checks forwarding and merging.

`scripts/test-workshop-ingame.ps1` starts the test copy in Red Rocket and has a bot send real parts, with `-Late` the player only joins afterwards. Both runs passed on 2026-10-31. Client log of a two-PC session confirms replay, live moving and recognition on reconnect. Not checked: recognising buildings in the host's save with two real players.

## Status 2026-10-31: settlement sync stage 3, wires and power
Power wires are transferred and built on the receiving side, also for late joiners. They are detected through `QueueRebuildBendableSpline` and removed through `DisconnectSpline`. Before a copy is deleted, its wires are disconnected. `scripts/test-workshop-ingame.ps1` and `-Late` pass on 1.11.240, the wire is created without a crash.

The receiving side also adds the wire to the workbench's power grid the way the game does and creates missing power data itself, see [FINDINGS.md](FINDINGS.md), section 23. In the test, generator and pylon report `powered true`. Removing wire and pylon works.

Not checked: detection on the builder's side with a real player, wires in a settlement from a real save, whether visible consumers such as lamps turn on. Not included: switches on built objects, settler jobs. Turrets are actors and are not transferred as parts.

## Status 2026-11-09: settlement sync stage 4, switches (unfinished, commit "WIP: workshop sync changes …")
Saved before a Windows reinstall. Built since 2026-12-04 and green in the bot test, not tested in the game; the `m_remoteActivations` bug is fixed (see below).
- **Switches:** `WorkshopChange::kActivated` carries the activation of built objects (`WorkshopService::OnActivate`). Only shared objects are forwarded (`m_localToKey`, `m_sharedObjects`). `m_remoteActivations` keeps a remote activation from being sent back. The server does not store `kActivated`, because an event is of no use to late joiners.
- **Wires:** `WireEvent` carries the workbench (`WorkshopId`). Wires now also arrive through `QueueWorkshopEvent`. `kBendableSplineFormType` changed from decimal `35` to `0x35`.
- **ObjectService:** Objects built during play (`IsTemporary`) no longer go through the normal activation, only through the WorkshopService.
- **Diagnostics:** For 60 s after each build, `Animation.cpp` logs the player's actions ("Player action …") to find what the others miss after building.
- **Test:** With `TP_WORKSHOP_SELFTEST` the bot also builds a switch (`0x14583D`) and flips it. `scripts/test-workshop-ingame.ps1` expects 5 pieces (4 with `-Late`) and checks `Workshop event wire:` and `Workshop sync: activated`.

## Status 2026-12-04: upstream ports, ownership transfer, adaptive playback (build `d7c21df7`, not tested in the game)
In `dev` since 2026-12-04, also in `main` since 2026-12-19 (v0.3.0). All targets build, `TPTests` green, bot test passed.
- **Female characters:** showed up male to others (`MarkChanged(0x3000800)`).
- **Stability:** animation graph managers no longer leak (RAII), animation variable indices from the network are checked, crash when spawning an actor that is still loading fixed, StringCache checks updates.
- **NPC ownership:** the server grants ownership with a version number (`OwnershipEpoch`) instead of the client taking it optimistically. Stale state from former owners is dropped, no more duplicate owners after an actor is removed.
- **Movement of remote characters:** adaptive playback (`PlaybackClock`) instead of a fixed 300 ms delay, animations are cached and replayed (fewer sliding NPCs). Sending without Nagle via `patches/TiltedConnect-nonagle.patch`.
- **Settlement sync, switches:** entries in `m_remoteActivations` expire after 1 s. Before, a leftover entry could swallow the next local activation of the same object, because `Activate()` bypasses the hook.
- **Server:** `--generate-config` writes `STServer.ini`; separate client logs for concurrent instances.
- To check in the game: female character, workshop and switches, NPC ownership transfer, equipment, animations, stutter of remote characters, long session.

## Status 2026-12-22: fifth review, game hooks and startup (untested in the game)
Read: `Code/client/Games` (actors, inventory, animation, saving, menus, scripts), `Systems`, `ModCompat`, startup, crash handling and renderer, on the server the bindings for World, ESLoader, GLM and the services.
- **Inventory:** whether an item is worn was read wrongly: any flag of the stack counted (e.g. "temporary"), plus two undefined bytes. Other players could put on items that were only being carried. Now only the three slot bits count (layout from CommonLibF4). The inventory is read under the game's read lock.
- **Crash handling:** before writing a new crash dump, every file in the program folder with "crash" in its path was deleted, other people's files included. If the folder itself had that name, this meant every file in it. Now only `crash_UTC_*.dmp`. A failure to create the dump is noticed, paths with special characters work.
- **Crashes:** first person animations missing or smaller than expected, an action without an actor, a lock without data, moving without a target cell (loading screen), an object without a base form, an effect without a target, a subtitle without text.
- **Voice lines:** the hook returned `bool` instead of `float`. When adding items, the engine was missing one parameter (the reason).
- **Behavior mods:** signatures with more than two variables were split wrongly and never matched.
- **Server scripts:** `glm.dot` and `glm.normalize` only worked with `vec4`, `glm.inverse` and `glm.transpose` not at all.
- **Open:** the topic id of a subtitle is never sent, so the other player's game only gets the text. Only a game test will show whether that matters.
- Built, `TPTests` and bot test green, the GLM functions ran in a Lua test script on a real server. The client parts need a game test.

## Status 2026-12-22: fourth review, characters, magic and server scripts (untested in the game)
Read: on the client `CharacterService`, `MagicService`, overlay, input and Discord, on the server `ScriptService` with the bindings for players, server and components. Not read: the bindings for World, ESLoader and GLM.
- **Client, factions:** changes only reached actors the client had registered itself. For actors spawned by the server, other players included, they were dropped. For actors still loading they are now kept until loading is done.
- **Client, after a disconnect:** animations of your own actors piled up in memory without limit while offline. Leftovers of deleted players and queued magic effects are now removed too.
- **Client, crashes:** an actor without a cell, an AI package for an actor that is not loaded, a wrong NPC template, a location without a name or with a very long one (Discord status), one character too many when reading keyboard input.
- **Server, scripts:** `Kick` from an event deleted the player while the server was still working with it. The player is now removed on the next update. `addEventHandler` inside an event could crash. A nested event undid a `cancelEvent`.
- **Server, scripts:** `SetTime` works without a time scale. Long chat messages from scripts can no longer take the server down.
- Built, `TPTests` and bot test green. The script paths ran with a Lua test script on a real server (kick on join, new handlers inside an event, `SetTime`, 60000 characters of chat), except the nested `cancelEvent`. The client parts need a game test.

## Status 2026-12-22: third review, server and client services (untested in the game)
Read: `GameServer.cpp`, the server's services except `ScriptService`, and on the client inventory, objects, quests, player, connection, cells, combat, weather, party, calendar and map. Not read: `CharacterService` and `MagicService` on the client, overlay, input, Discord.
- **Server, leaving before loading:** if a player had no character yet, the server removed the object with number 0, usually the first player's character.
- **Server, hits:** damage was booked under value 24 (endurance in Fallout 4) instead of 27 (health), with the wrong sign. This affected anyone who got an actor loaded later.
- **Server, crashes:** a second login over the same connection, chat before the character is loaded, very long chat messages, refusal by a script. References to players who left (invitations, declined owners) are removed.
- **Server, permissions:** `SetTime` checks the sender instead of the player id in the packet. A party leader can only manage their own party. Invitations really expire now.
- **Server, time of day:** `SetTime` converted minutes wrongly, 59 minutes ended up in the next hour.
- **Client, containers and doors:** links to the server survived a disconnect and leaving a cell. On a restarted server this could change the wrong container.
- **Client, clock:** after switching to a restarted server the game time stood still until that server had run as long as the old one.
- **Client, crashes:** actors that are no longer loaded in the weapon state and in shots, a missing cell, equipping something that is not an item.
- **Client, other:** leftovers of remote actors are cleared on disconnect. Your own difficulty is no longer lost when the server changes its settings.
- Built, `TPTests` and bot test green. The single failure cases have no test of their own.

## Status 2026-12-22: second review (untested in the game)
Checked: the paths that only became active through the latest fixes, all of `WorkshopService`, `package/Starter.cs` and `package/Tunnel.cs`. The review of 2026-12-19 had only read half of the settlement sync.
- **Maximum values (affects v0.3.0 and v0.3.1):** `ForceActorValue(PERMANENT)` measured against the current value, so a wounded actor gained its damage as extra maximum. Only active since maximum values are sent at all. Now the permanent value counts and the current one stays as it is.
- **Current values:** the engine's `SetActorValue` sets the base value. Existing modifiers (damage included) counted twice because of that, now they are taken out. Unknown value ids from the network are dropped.
- **Settlement sync:** the other side repeats an activation with its own player. Chairs, containers and terminals would have seated that player or opened a menu, so only activators and doors go over the network now. Removed objects also leave `m_sharedObjects` and `m_wires`, wires strung offline are no longer sent later.
- **Factions:** an actor that is not loaded no longer stops the processing of the others. Empty entries are skipped when reading.
- **Starter:** passwords with `"` or a trailing `\` broke the server's command line. A locked clipboard no longer raises an error. Receiving a save stops when more data arrives than announced.
- **Steam tunnel:** its output keeps being drained, otherwise the tunnel could stall on a full buffer. A connection that is already gone no longer ends the whole tunnel.
- Built, `TPTests` and bot test green. The client parts and the tunnel need a game test.

## Status 2026-12-19: server start messages fixed
- **`mi_free: pointer does not point to a valid heap space`** on every start: the runner exe and `FTServer.dll` each have their own mimalloc instance. `World::World` appended the admin sink to the sink list of the logger from the exe; when the list grew, the DLL freed the exe's memory. Found with a temporary `mi_register_error` handler printing a stack trace. Now the DLL builds its own default logger from the same sinks plus the admin sink. Messages of the runner exe itself no longer reach the admin sink. stderr stays empty, also on hard termination.
- **`Sentry init failed`:** without a DSN the crashpad backend does not start at all, so nothing was recorded. Sentry now only runs when `SENTRY_DSN` is set. The client still writes its own dumps (`client/CrashHandler.cpp`).
- The server list ping no longer exists, the entry under "Known issues" was outdated. `data/open-1-11-240-0.csv` only holds the ID that is really open.
- Bot test and `TPTests` green.

## Status 2026-12-19: remote actors without local movement (next-gen only, untested)
- After upstream dev-ft 0a5e80bf: `Actor::UpdateMovementPrimary` is skipped for remote actors, they only follow the owner's positions. The movement controller's step stays valid so `ForcePosition` can still move the controller along.
- New: `Havok/hkStepInfo.h`, `Havok/bhkCharacterController.h/.cpp` (`stepInfo` at 0x150, per CommonLibF4 and upstream), `AIProcess::GetCharController`.
- **Next-gen only:** synthetic IDs `0xF0000013` GetCharController (NG 2232351, RVA `0xD347C0`), `0xF0000014` UpdateMovementPrimary (NG 2229759, RVA `0xC66910`), `0xF0000015` bhkWorld::fStepTimeS (NG 2704758, RVA `0x3D87E8C`). Old-gen is unchanged. Next free ID: `0xF0000016`.
- Client builds, `TPTests` green. Not tested in the game. The test copy `E:\ftr\Fallout4-B` needs new offsets before the game test (`scripts/make-testcopy-ng.ps1`).

## Status 2026-12-19: review of dev against main
- Reviewed all code changes of `dev` against `main`; parts taken from upstream by comparing with `upstream/dev`.
- Fixed three old bugs from the upstream base (already fixed there): the server only sent faction changes for unchanged actors (inverted condition, upstream #794); changed actor value maximums went out as normal values (upstream #734); the animation replay cache is cleared on respawn.
- `scripts/test-server-bots.ps1` waits for "started on port" instead of a fixed 3 seconds; with a slow server start the test otherwise failed for no reason.
- No findings: ownership handover, adaptive playback, workshop sync, VATS, Papyrus names, server settings file, string cache.

## Status 2026-12-19: F4SE loader, server drops repaired (not tested in the game)
- F4SE now loads before the game starts (in `RunTiltedInit` after the hooks) instead of in `BeginMain`, so F4SE and its plugins start as with `f4se_loader`. The core DLL is looked up by runtime version (`f4se_1_10_163.dll`, `f4se_1_11_240.dll`), and dependencies next to the plugins in `Data\F4SE\Plugins` are found (after `dev-ft` 67fc5a36).
- The minimum version and the F4SE core check (`F4SECore_Version`) apply **only on next-gen** (0.7.9 and up). The old-gen (0.6.23) values could not be checked because no test copy with F4SE was available; there it is only checked when the core exports the version.
- Server: new setting `ModPolicy:bAllowF4SE` (on by default, `bAllowSKSE` must be on too); refusals and `ShowMOPOStats` name F4SE. The refusal message always listed MO2 as well, which is fixed. No protocol change.
- **Bug from inventory step 3 fixed:** the server defines `TP_FALLOUT`, not `TP_FALLOUT4`. The server's drop handling (tracking, sending on cell change, first pickup wins, `bEnableItemDrops` on by default) was therefore not compiled at all. It is active now.
- Not ported: the Windows DLL test cases (`Code/tests/windows`) from 67fc5a36.
- To check in the game, on old-gen and next-gen: does F4SE load, and does its log show the plugins?

## Status 2026-12-13: review of the untested ports
- Two bugs fixed: removing items over the network (`AddOrRemoveItem`) gave the engine a negative count, so nothing was removed; this affected other players' inventory changes and giving an item back after a denied pickup (as fixed in `dev-ft`). And placing other players' drops left `NEW_REFR_DATA::refrToPlace` unset, which could crash the engine.
- Open for the game test: whether Fallout freezes the look-at target in first person, menus and on furniture like Skyrim (711ca1b8 fixes that there through the camera).

## Status 2026-12-13: Fallout names for difficulty levels
- `Gameplay:uDifficulty` and `SetDifficulty` describe the levels with Fallout names (0 Very Easy to 5 Survival) instead of Skyrim names (from `dev-ft` 782be6da). The rest of the commit does not fit our code: the Fallout Discord id was already there, and we have no mod list check, mod page dialog or server list.

## Status 2026-12-13: look-at direction (not tested in the game)
- Other players' heads follow where their player looks. `Movement` carries `HasLookAt` and `LookOffset` (from the player to the look-at target). For remote players the local head control (`Actor::ProcessTracking`) is off; `AIProcess::SetLookAt` sets the target (after `dev-ft` d0c21cb8, 711ca1b8 and the Fallout part of c99b3483).
- **Protocol changed.** Protocol tests (with a look-at target) and bot smoke test passed.
- **Next-gen only:** both functions only have NG IDs (2231871, 2230488), synthetic `0xF0000011`/`0xF0000012` (RVA `0xD020F0`, `0xCAFE10`). The layout `MiddleProcess::lookAtLocation` (0x408) and `lookAt` (0x4AA) comes from CommonLibF4 and is only read on next-gen.
- Not ported from c99b3483: regen (would need the switch to a `ModActorValue` hook) and detection (already covered by `RunDetection`). The Skyrim camera fix from 711ca1b8 has no Fallout counterpart in dev-ft.
- To check in the game: head turning in third person, after switching to first person, in menus and on furniture.

## Status 2026-12-13: turning off console commands (not tested in the game)
- New server setting `Gameplay:bAllowConsoleCommands` (on by default) and server command `ToggleConsoleCommands`. When it is off, the client refuses typed console commands and prints a note in the console; `tfc`, `tm`, `coc` stay allowed, commands run by code still work (after `dev-ft` 0698f159, 8b93da1b).
- `ServerSettings` has one more field. **Protocol changed.** Protocol tests and bot smoke test passed.
- The block only works **on next-gen**: `Console::Call`, `ConsoleLog::PrintLine` and the ConsoleLog singleton have no verified old-gen mapping and use the synthetic IDs `0xF000000E` to `0xF0000010` (RVA `0x1036170`, `0x103C0C0`, `0x30F83B8`).
- To check in the game: a command with the setting off/on, `tfc` and `coc` while off, switching at runtime.

## Status 2026-12-13: dropped items, inventory step 3 (not tested in the game)
- What a player drops now lies in the same place for everyone. Each drop gets an id (`DropId` with the dropper's server id); whoever picks it up reports that and the others delete their copy. The server keeps up to 512 drops and sends them to players entering the cell. If two pick up at once, the first wins and the second gives the item back. After a server restart, pickups of unknown drops are accepted (after `dev-ft` 4e1b723b, e68be612, 6189fc2a).
- New messages `RequestDroppedItemPickup`, `NotifyDroppedItemPickup`, `NotifyDroppedItem`; `RequestInventoryChanges` has `DropId` and `DropPosition`. **Protocol changed.** `Gameplay:bEnableItemDrops` is now on by default for Fallout 4. Protocol tests and bot smoke test passed.
- Other players' drops are placed with our existing placement function (500304, old-gen ID) and not saved. The stack count is set by `ExtraDataList::SetCount`, which only has a NG ID (2190125, RVA `0x27B530`, synthetic `0xF000000D`). Because sending drops depends on the next-gen-only `RemoveItem` hook, the whole feature is **next-gen only**.
- Not ported: the dev autoconnect auto-reconnect from 6189fc2a.
- To check in the game: dropping and picking up with two players, simultaneous pickup, entering the cell later, stacks (caps, ammo), server restart.

## Status 2026-12-13: weapon and armor mods, inventory step 2 (not tested in the game)
- Attached mods (OMODs) are sent along: when equipping (`RequestEquipmentChanges`/`NotifyEquipmentChanges`) and in every inventory entry (`Inventory::Entry::Mods`). The receiver attaches the same mods before equipping and when adding an item (after `dev-ft` b50da583).
- **Protocol changed:** client and server must be built from the same state. Protocol tests and bot smoke test passed.
- Reading mods works on both versions; the layout (`BGSObjectInstanceExtra::values` at 0x18, `BSTDataBuffer` with the block table after the data, extra type 0x35) is from CommonLibF4. Attaching uses the Papyrus helper behind `AttachModToInventoryItem`, which only has a NG ID (2254249, RVA `0x1180DE0`, synthetic `0xF000000C`), so it is **next-gen only**. Like Papyrus it only mods single items.
- To check in the game: drawing and wearing a modded weapon and armor, other players' inventory after joining.

## Status 2026-12-13: sending inventory changes, step 1 (not tested in the game)
- Until now only the receiving side existed. Hooks now report when a character gains, gives away, drops or picks up items, and when the player gets something by console, script, reward or crafting (after `dev-ft` 06da006e, f36289ae, 365c369c). `InventoryService` resolves the owner on the main thread; looting or pickpocketing someone else's character goes to its owner (`IsPlayerTransfer`).
- `RemoveItem` caps the count at the stock, because the engine passes INT_MAX for "all". Picking up non-temporary objects is only reported to the server; the objects themselves disappear for the others through activation sync.
- **Next-gen only** (1.11.240): `Actor::AddObjectToContainer`, `Actor::RemoveItem`, `Actor::PickUpObject`, `PlayerCharacter::PickUpObject` have no 1.10.163 ID (NG IDs 2229960, 2230239, 2229956, 2233019; synthetic `0xF0000008`–`0xF000000B`). The player case uses the existing `AddInventoryItem` hook (78185) and also works on 1.10.163.
- To check in the game: trading, looting, pickpocketing, picking up, `player.additem`, companion exchange, dropping.

## Status 2026-12-13: other players' drawn weapons (not tested in the game)
- Other players now visibly hold their drawn weapon, and it disappears again after sheathing (after `dev-ft` 407c7424). The engine only shows or hides the weapon while the character is still mid draw; remote characters get that state from their owner and are usually past it.
- **Next-gen only** (1.11.240): the draw and sheathe handlers have no 1.10.163 ID (NG IDs 2229545/2229546, RVA `0xC56B50`/`0xC56D60`, synthetic `0xF0000006`/`0xF0000007`). `AIProcess::SetWeaponBonesCulled` has the real ID 397172 (1.10.163 `0xE7A7D0`, 1.11.240 `0xD3D0B0`, from CommonLibF4).
- The line numbers in `data/ids-1.10.163.csv` are up to date again.
- To check in the game: drawing and sheathing a weapon with two players.

## Status 2026-12-13: extra data locked through the engine (not tested in the game)
- `ExtraDataList` locked the engine's `BSReadWriteLock` with its own spin-lock code. Game readers still got in, their release could be lost, and the engine's next write lock then spun forever (game freezes). It now locks through the engine's functions (after `dev-ft` 25a0049a, which only fixed Skyrim).
- New IDs: 1573164 `LockForRead` (1.10.163 `0x1B10930`, 1.11.240 `0x1659400`) and 336186 `LockForWrite` (`0x1B109B0`, `0x1659480`), from CommonLibF4 and the all-in-one Address Library. The unlocks are rebuilt as in CommonLibF4.
- To check in the game: long session without freezing, factions, workshop.

## Status 2026-12-13: Detect Life and system quests from upstream `dev-ft` (not tested in the game)
- **Detect Life:** only the caster sees the marked targets. The effect is no longer synced, and a remote caster's copy no longer applies it locally (after `dev-ft` 5e7dbce8). `EffectSetting::eArchetype` is at 0xD0 in both our tree and upstream.
- **Per-player system quests:** achievements, tutorials, survival needs, perk managers and companion affinity are no longer synced (list from `dev-ft` 8647091c).
- Already present: activations of temporary objects are not relayed (`IsTemporary()` in `ObjectService::OnActivate`).
- Not ported: "a failed quest start ends the quest for everyone" (`dev-ft` d713b85c). Our `TESQuestStartStopEvent` only has the form ID; the `started`/`failed` fields would be an unchecked engine layout.
- Remote characters (`dev-ft` d71b5248, e31859ee): the engine moving/turning them and rerolling their loot was already blocked in our tree (same addresses). New and **next-gen only** (1.11.240): players don't flee (`Actor::IsFleeing`, RVA `0xC823E0`), and the engine no longer answers dialogue for remote players (`AIProcess::ProcessResponse`, RVA `0xD18A40`). Both addresses come from the all-in-one Address Library (NG IDs 2230011, 2232103); there is no 1.10.163 ID, hence the synthetic IDs `0xF0000004`/`0xF0000005`. On 1.10.163 the hooks stay off.
- Deferred: remote characters running local movement (`dev-ft` 0a5e80bf), needs an unverified `bhkCharacterController` layout.
- To check in the game: Detect Life with two players, survival mode, tutorials and companions.

## Status 2026-12-12: aim pitch and VATS from upstream `dev-ft` (not tested in the game)
Ported by hand, because the `dev-ft` commits do not apply directly. Launcher builds.
- **Aim pitch:** remote players now visibly aim up and down. `MiddleProcess::pitch` (0xB8) is set from the synced rotation, the body stays upright (after `dev-ft` 5bb22994).
- **VATS:** while connected, time runs at normal speed while targeting (`fVATSTimeMultTargetSelect` = 1) and kill cams are off (`fKillCamBaseOdds` = 0). The original values are saved and restored on disconnect (after `dev-ft` efdcbba3). Before, the code set 0 (time stood still) and restored 0.04 instead of 0.08.
- Checked in the binaries: 302826 is the value of `fVATSTimeMultTargetSelect` (1.11.240 RVA `0x2F226C0`, default 0.08), 175207 the value of `fKillCamBaseOdds` (1.10.163 `0x3729CD8`, 1.11.240 `0x2F1C920`, default 0.1). 175207 is new in `data/final-1-11-240-0.csv`.
- To check in the game: remote players aiming, VATS with two players, values after disconnecting.

## Not tested
- Regression test on 1.10.163 with the Next-Gen changes and the shutdown hook.

## Open tasks (by priority)
1. **Addresses for 1.11.240:** only `ctor` 994875 is still open (`data/open-1-11-240-0.csv`), and next-gen does not need it (own path in `SaveLoad.cpp`). Also 2 RTTI names without a hit (`data/rtti-1-11-240-0.missing.csv`). For new versions the ideas still apply:
   Ideas: similarity comparison (callers/callees/strings/constants), cross references from known functions,
   F4SE-NG sources (named addresses), manually in the disassembler. See [PORTING.md](PORTING.md).
2. **Check structure offsets and VTable indices** in the client for Next-Gen (class sizes and fields changed in
   places; reference: CommonLibF4-NG). Only visible in a game test.
3. **Real two-player test on 1.10.163** (`-Clients 2` or two PCs), longer session with `-Hold`.
4. **F4SE for 1.11.240** (0.7.9+) in the game folder; the client loads F4SE itself before the game starts, if present.
5. Upstream note: the off-by-one bug ([FINDINGS.md](FINDINGS.md)) only affects Fallout; Skyrim uses the other loader.

## Known problems and bugs
- Companions are not synced: the companion must be talked to separately in each client (tested with Dogmeat). Low priority, porting to the newest version comes first.
- The game freezes on exit (observed once at Red Rocket, exit code `0xCFFFFFFF`, Windows event 1002). It did not occur in the game itself, cause open. An earlier run ended cleanly with exit code 0.
- Launcher on 1.11.240 without complete offsets: stops on purpose with a message and writes
  `logs\missing-offsets-<version>.txt`. With `TP_ALLOW_MISSING_OFFSETS=1` it continues (crash expected).
- The launcher otherwise finds the game installation through the Bethesda registry, so always pass `--exePath` for test copies.
- If the Address Library is missing, `Code/client/main.cpp` shows an error dialog. One of its buttons opens the Nexus page (upstream behaviour).

## Versions
| | |
|---|---|
| Upstream base | TiltedEvolution `d6ce567b` (2024-11-03) |
| Game target | Fallout 4 1.11.240 (Steam build 24564252), SHA-256 `fdcef37a…72f8` |
| Game Old-Gen | 1.10.163, depot 377162 manifest `5847529232406005096` |
| Intermediate version for validation | 1.11.191, depot 377162 manifest `5433405173062582852` |
