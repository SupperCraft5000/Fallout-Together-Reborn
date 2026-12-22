# Changes

## v0.3.2 (2026-12-22)
Pre-release, not tested in the game yet, see [STATUS.md](STATUS.md).

### Fixed
- Wounded actors got too high a maximum for the other players (since v0.3.0), modifiers counted twice.
- Settlement sync: using a built chair, container or terminal no longer acts on the other player's character.
- Starter: passwords with quotes or a trailing backslash, locked clipboard.
- Server: someone leaving before loading no longer makes another player's character disappear.
- Server: hits changed endurance instead of health. Several possible crashes, permission check and minutes of `SetTime`.
- After a server restart: wrong containers and a frozen game clock fixed.
- Several possible crashes in the game with actors that are no longer loaded.
- Faction changes of other players and of actors spawned by the server arrive.
- Server scripts: `Kick` and `addEventHandler` inside an event no longer crash the server, `SetTime` works without a time scale.
- Carried items are no longer put on by mistake for other players.
- A crash no longer deletes other files with "crash" in their path.
- Several possible crashes with animations, locks, the loading screen and subtitles.
- Server scripts: `glm.dot`, `glm.normalize`, `glm.inverse` and `glm.transpose` work with all bound types.
- Steam tunnel: possible stall, and one lost connection ending the whole tunnel.

## v0.3.1 (2026-12-19)
Pre-release, not tested in the game yet, see [STATUS.md](STATUS.md).

### New
- Remote players and NPCs no longer compute their own movement, they only follow the owner (1.11.240 only).

### Fixed
- Server: mimalloc and Sentry error messages on every start.

## v0.3.0 (2026-12-19)
Pre-release. Most changes are not tested in the game yet, see [STATUS.md](STATUS.md).

### New
- Settlement sync: power wires are sent and connected to the power grid, also for late joiners. Switches on built objects work for everyone.
- NPCs change owner cleanly: the server grants ownership with a version number, stale data from former owners is dropped.
- Remote players and NPCs move more smoothly: adaptive playback instead of a fixed delay, animations are replayed.
- Server: `--generate-config` writes an `STServer.ini` with default values.
- Remote players visibly aim up and down.
- Remote players' drawn weapons are visible (1.11.240 only).
- Inventory changes of characters and players are sent: trading, looting, picking up, dropping, console and rewards (characters 1.11.240 only).
- Attached weapon and armor mods are synced (attaching 1.11.240 only). New protocol: client and server must match.
- Dropped items are visible to all players and only one can pick them up (1.11.240 only). Server setting `Gameplay:bEnableItemDrops` is on by default for Fallout 4.
- Faction changes and actor value maximums are sent correctly (upstream fixes #794, #734).
- F4SE starts before the game, plugins find their dependencies. Server: `ModPolicy:bAllowF4SE`.
- Other players visibly look where their player looks (1.11.240 only).
- Server: `Gameplay:bAllowConsoleCommands` and `ToggleConsoleCommands` turn off typed console commands except `tfc`, `tm`, `coc` (block only on 1.11.240).
- VATS runs at normal speed and without kill cams in multiplayer.

### Fixed
- Female characters showed up male to others.
- Memory leaks and unchecked indices in animation data from the network.
- Crash when spawning an actor that is still loading.
- NPCs stuttered for seconds after combat.
- Settlement sync: a switch could swallow the next local activation after a remote one.
- Several clients on one PC write separate logs.
- VATS: time stood still while targeting in multiplayer, and the wrong slow motion came back after disconnecting.
- Detect Life showed the marked targets to the other players too.
- Achievements, tutorials, survival needs and companion affinity were synced between players.
- Possible game freeze from a wrongly locked extra data list.
- Players could enter flee mode, and the engine answered dialogue for remote players (1.11.240 only).

## v0.2.0 (2026-10-31)
English documentation.

## v0.1.0 (2026-10-30)
First release.