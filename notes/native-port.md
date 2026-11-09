# Native port of Hamon

Goal: rebuild the Hamon SQF menu (the user's own mod) as a native DLL, keeping the same
features but running them as C++ calls into the engine instead of SQF.

## Scope (decided 2026-11-08)

- **Singleplayer only**, like the current Hamon build: the DLL checks `isMultiplayer`
  natively and stays inert in any multiplayer session. Co-op with the host's agreement
  stays on the SQF mod and its original consent gate; the native port adds nothing there.
- Nothing that bypasses BattlEye, signature checks or Steam DRM (see README).
- Stand OSS is a reference for architecture only (signature scanning, detours, game-thread
  job queue, Present/wndproc hooks, native invoker). Its GTA Online parts (anti-anticheat,
  spoofing, network/protection hooks, stream-proof overlay, auth) are out of scope.

## Plan

1. ~~Handler ABI~~: done statically, see [`sqf-abi.md`](sqf-abi.md) and
   `native/include/sqf_abi.hpp` (compiles; not yet run in game).
2. Skeleton DLL: **done and verified in game 2026-11-08** (see below). Still to add:
   nothing; a simulation-thread hook turned out unnecessary (see result).
3. Menu engine: **in progress.** `hamon/overlay.cpp` draws a Stand-style menu (see "Menu" below);
   the Hamon node tree, prompts and notifications are not ported yet.
3. Port the menu engine (nodes, render, navigation, prompt, notify).
4. Port tabs one at a time, most-used commands first.

## Skeleton (native/)

| File | What it does |
|---|---|
| `include/sqf_abi.hpp` | value types and `sqf::Call` invoker (see `sqf-abi.md`) |
| `hamon/build_check.hpp` | PE timestamp/size plus the first 16 bytes of every called function must match 2.22.154089 |
| `hamon/present_hook.cpp` | patches `IDXGISwapChain::Present` (vtable slot 8, shared by all DXGI swapchains) |
| `hamon/dllmain.cpp` | gates, once-a-second singleplayer check, `systemChat` greeting, Left Ctrl+End unload |
| `hamon/overlay.cpp` | ImGui (1.91.5, `thirdparty/imgui`) menu drawn in the game's swapchain, Stand look and keys |
| `injector/inject.cpp` | `LoadLibraryW` into `arma3_x64.exe`; refuses if BattlEye is running or the DLL is loaded |

Gates, in order: host is `arma3_x64.exe`; BEClient not loaded; build check; Present hook;
Present runs on the game window's thread; a world exists and `isMultiplayer` is false. All
engine calls go through SEH wrappers, so a wrong assumption disables the layer and logs it.

Build: `powershell -File native\build.ps1` (VS 2022 Build Tools; outputs in `native\build\`).
The DLL logs to `native\build\hamon.log` (next to itself; the game process has no
`LOCALAPPDATA` in its environment, so the path must not depend on env vars).

### Verified in game 2026-11-08 (build 2.22.154089, singleplayer, BattlEye off)

First live run succeeded end to end. From the log:
- Present hook: DXGI vtable slot 8 **is** the game's real swapchain (1920x1080) — the dummy
  device shares its vtable, no "dummy vtable" problem.
- **Present runs on the game window's own thread.** Engine handlers are therefore safe to call
  directly from the Present hook; no separate simulation-thread hook is needed.
- Invoker works: `toUpper "hamon"` returned `"HAMON"`, `diag_tickTime` and `time` returned
  correct values. This validates the whole ABI (GameValue construction/refcounting, `Call()`,
  GameState/World globals, RString buffers).
- `systemChat` greeting sent with no fault.

Benign note: the loader thread's "no Present calls in 10 s" warning can fire while the mission
is still loading; the hook fires on the first drawn frame right after. (TODO: quiet this.)

Live test:
1. Start Arma 3 from the launcher with BattlEye **disabled**, load any singleplayer mission
   (e.g. Editor, a unit on Altis, Play Scenario).
2. Run `native\build\HamonInject.exe`.
3. Expect a system chat line "[Hamon] native layer loaded (singleplayer)...".
4. Read `%LOCALAPPDATA%\HamonNative\hamon.log`. The lines that matter: "first Present ...
   same thread", "ABI self-test: toUpper "hamon" = "HAMON", diag_tickTime = ..., time = ...".
5. Left Ctrl+End unloads; the log ends with "Present restored, freeing the DLL". Unloading
   frees the DLL file, so a rebuild can link without quitting the game; then inject again.

## Menu

Modelled on Stand's renderer defaults (Stand OSS source, used for its design only):
- Layout on a 1920x1080 HUD (pillar/letterboxed to 16:9): top-left at `MenuGrid::default_origin`
  (1323, 560); 24px magenta address bar, 3px spacer, then 112px tab column + 3px + 450px list;
  32px rows, up to 14 visible, 6px scrollbar.
- Colours: accent `#FF00FF` (selected tab/row, address bar), panels black ~40%, white text.
- Text ~24px rows / ~18px address bar (Stand: `15 * 0.021875 * 2` sprite scale). Stand's font is
  Be Vietnam Pro (only shipped as a DirectXTK spritefont); Segoe UI stands in.
- Keys (Stand `input.hpp` defaults), polled with hold-to-repeat:

| Action | Keys |
|---|---|
| Open / close | F4, Numpad + |
| Previous / next tab | Numpad 7 / Numpad 1 (Right Shift / Right Ctrl) |
| Up / down | Numpad 8 / Numpad 2 (arrows) |
| Adjust value | Numpad 4 / Numpad 6 (arrows) |
| Select | Numpad 5, Enter |
| Back | Numpad 0, Backspace (no submenus yet) |

While open, the menu swallows keyboard and mouse messages so the game doesn't also act on them.
Known gap: Arma still reacts to the numpad (head look) while the menu is open, so it must read
the keyboard through raw input / DirectInput rather than window key messages. Not fixed yet.

## Features (`hamon/features.cpp`)

Self tab, from Hamon's `fn_tabself.sqf`, using vanilla commands where Hamon used CBA status
effects (CBA isn't required by the native layer):

| Hamon item | Native implementation |
|---|---|
| Immortality | `player allowDamage false` (off: `true`) |
| Auto Heal | every second: if `damage player > 0` then `setDamage 0` (no ACE medical yet) |
| Refill Health | `setDamage 0` |
| Infinite Stamina | `enableStamina false` + `setFatigue 0` every second (off: `enableStamina true`) |
| Ignored By Enemies | `setCaptive true` (off: `false`) |
| Invisibility | `hideObject true` (off: `false`) |
| Super Run | `setAnimSpeedCoef` 1..3 (back to 1 when set to 1) |
| Suicide | `setDamage 1` |

### ESP radar (World > Unit Radar)

Direct-memory demo, drawn every frame (menu open or not). `SafeEspPoints` calls `allUnits`,
walks the returned array directly in memory (`sqf::ArrElems`/`ArrCount`/`ArrF` read element
pointer at `data+0x18`, count at `+0x20`, scalar float at `+0x18`), reads each unit's position
via the `getPosASL` handler, and returns each one's [east, north] offset from the player. The
overlay plots them north-up on a top-down radar. Positions come through a handler (the position
offset is behind a virtual call returning the transform matrix; the velocity-style flat read
didn't apply); enumeration and the array reads are direct. On-screen boxes need world-to-screen
(the `worldToScreen` handler or the view-projection matrix) and are not done yet.

### Command table header (`native/include/sqf_cmds_gen.hpp`)

Generated by `scripts/gen_cmds.py` from the committed command CSV (handler RVAs only, no game
bytes). Every overload has a typed name (`b_setVariable__OBJECT__ARRAY`) and single-overload
commands also get a short alias (`b_allowDamage`). Any of the 3,171 commands is callable as
`sqf::Call(sqf::cmd::X, ...)`. These are covered by the PE timestamp/size fingerprint in
`build_check.hpp`; only the hand-listed functions there also get per-function byte checks.
Regenerate after a game update along with the CSV.

### Self, the rest (`hamon/self_more.cpp`)

Ported from `fn_tabself.sqf`, `fn_selfsquad/team/loot/stealth/nightvision.sqf`, `fn_loot.sqf`:
Fill All Ammo, No G-Force Effects, Stealth (Quiet Shots, Spotted Alert), Night Vision (Hamon
NVGs, NV Colour, Perfect Image), Bodyguards, Squad (recruit, dismiss, spawn by role, squad
immortality/ammo, heal, bring, control an AI), Team (ping, clear pings, revive & heal), Loot &
Loadout (loot into backpack/vehicle/crate, 5 presets in `profileNamespace` shared with SQF
Hamon, keep loadout on respawn, death marker, supply crates). Hamon's notifications are an
overlay toast (`Notify`).

Gaps and differences:
- Quiet Shots detects your shots by the current muzzle's ammo dropping (no Fired event).
- Healing is `setDamage 0`; with ACE medical loaded, wounds need ACE's own full heal (an SQF
  function, so backstop territory).
- Looted backpacks keep their class (Hamon strips presets with `BIS_fnc_basicBackpack`).
- Arsenal (added 2026-11-09): Self > Arsenal / Appearance > Open Arsenal (`ace_arsenal_fnc_openBox`,
  else `["Open", [true]] spawn BIS_fnc_arsenal`), Self > Faction Arsenal (`JN_fnc_arsenal_handleAction`),
  the Arsenal Crate option (`ace_arsenal_fnc_initBox`, else BIS "AmmoboxInit"), and Loot & Loadout >
  Loot Into Arsenal (`A3A_fnc_empty`). All through `eu::CallModFn` / `eu::SpawnModFn`.
- Not ported: Team's map-click items and Give Loadout Preset (map click handler; other players), Loot Into Arsenal
  (Antistasi), ACE cargo sizing of crates, ACE `refreshGoggleType` (the original NV tint is
  restored from saved values instead).
- Hamon NVGs' extra thermal palettes come from Hamon's config patch, so they need the Hamon
  PBO loaded; otherwise it's a normal ENVG-II.

### Vehicle (`hamon/vehicle.cpp`)

Ported from `fn_tabvehicle.sqf`, `fn_spawnvehicle.sqf`, `fn_vehiclecatalog.sqf` and
`fn_vehicleextras.sqf`. The catalog walks `configFile >> "CfgVehicles"` natively (`count` /
`select` on the config, no `configClasses` condition string) the first time a spawner list is
opened, then is cached. Spawner (by type then mod, by faction then type, the six spawn settings,
spawned-vehicle list with teleport/bring/delete, map markers, delete all), Paint & Parts, Air
Brake, Never Flip, and the whole Current Vehicle / Saved Vehicle / Other sections.

The overlay gained dynamic lists (rebuilt on entry), actions with an argument, and dividers.

Gaps and differences:
- Auto Countermeasures polls `getSensorThreats` every 250 ms instead of the IncomingMissile
  event. Flares fire through the turret unit's `forceWeaponFire` (falls back to `fire`).
- Missiles Always Miss: missiles are taken from the threat list and from `nearestObjects
  ["MissileBase"]` within 4 km; a missile whose `missileTarget` is your vehicle gets
  `setMissileTarget objNull`. Untested whether the threat list holds the missile itself.
- Lock-On Warning beeps and notifies; the on-screen marker at the attacker is not drawn.
- Indestructible / Invisibility use `allowDamage` / `hideObjectGlobal` (Hamon: CBA status effects).
- Instant Reload sets `setWeaponReloadingTime 0` every frame for your seat's weapons.
- Not ported: Search (needs a text prompt), Vehicle Mouse Aim, Paradrop All Cargo (ACE and
  Antistasi SQF functions), Antistasi vehicle registration on spawn.

### Shot features (`hamon/weapons.cpp`)

Explosive Hits, Rapid Fire, Flat Ballistics, One-Hit Kill, Ammo Swap and Teleport Gun from
`fn_tabself.sqf`. Hamon hangs these on FiredMan; natively a shot is your current muzzle's ammo
dropping (on foot), and the projectile is found with `nearestObjects [player, [ammo class], 60]`
filtered by `getShotParents` (how scripts found shots before Fired passed the projectile).
Tracked shots are followed every frame; when one disappears, `lineIntersectsSurfaces` along its
last 0.15 s of travel gives the hit point and object. If no projectile is found (logged once),
Explosive Hits / One-Hit Kill / Teleport Gun fall back to a raycast along your aim, landing after
the estimated flight time; Flat Ballistics and Ammo Swap need the projectile.

Differences: on-foot shots only (Hamon's FiredMan also covered vehicle weapons for the hit
effects); Ammo Swap sets `setShotParents` so kills count as yours; Silent Aim's re-aiming is not
part of this port. Rapid Fire sets the reload time to 0 every frame instead of after each shot.

### ACE hooks for Self (2026-11-09)

Reported: Immortality off for 15 minutes, vehicle exploded, no damage taken. Damage has two
switches with ACE medical: the engine's `allowDamage` and ACE's `ace_medical_allowDamage` unit
variable (ACE drops every hit while it's false; CBA/ACE `blockDamage`, which SQF Hamon's
Immortality uses, sets it). The native code only reset the engine one. Now:
- Immortality (and Levitation, Protect My Body, bodyguard/squad immortality) set both switches
  (`eu::SetDamageAllowed`), re-asserted every frame once used.
- Turning it off, and every new player unit, calls CBA's own `CBA_fnc_setStatusEffect` to clear
  SQF Hamon's `hamon_god` / `hamon_lev` / `hamon_possess` damage blocks.
- Refill Health, Auto Heal (once a second; hurt = damage, ACE blood < 6, pain or unconscious),
  squad heal and revive call ACE's `ace_medical_treatment_fnc_fullHealLocal`.
- Infinite Stamina holds ACE Advanced Fatigue's reserves full (Hamon's five variables).
- Mod functions are called through the engine's `call` handler with the function's CODE value
  from missionNamespace (`eu::CallModFn`): the mod's own code, no script text of ours.
- Debug > Damage shows both switches, native blockers, hidden/captive, and can dump every
  damage/medical/status variable on your unit to hamon.log.
- Vehicle tick moves you out of a destroyed vehicle you're still alive in.

Unconfirmed: that the reported case was the ACE switch. The Debug > Damage page settles it.

### Infinite Ammo in vehicles, staying in line, Enemy ESP (2026-11-09)

- Infinite Ammo only ever refilled `currentMuzzle player` (your infantry weapon), so vehicle and
  static guns ran dry. On foot it now tops the magazine up to its config `count` (Hamon's logic);
  in any vehicle it runs `setVehicleAmmo 1` every 250 ms.
- Vehicle Invisibility re-asserts every second; spawned-indestructible vehicles every 2 s.
- A fault in any engine call stops all native features (unchanged), but now says so: a toast,
  "[FEATURES STOPPED]" in the menu header, and Debug > Restart Native Features.
- World > Enemy ESP (`hamon/esp.cpp`): every 500 ms, `allUnits` filtered to hostile units in
  range (alive, not captive, `getFriend` < 0.6 from your side); every frame each one's `eyePos` ->
  `worldToScreen`, mapped through the safe zone to the full view, drawn as a red dot with distance.

### Self features

Applied immediately on a menu change and re-applied once a second (so they survive respawn).
Switching a feature off sends the reverse command once, which overrides anything the mission set
(e.g. a mission's own `allowDamage false`). Toggle state persists across missions in a session.
Hamon's submenu structure (Movement, Appearance, ...) is flattened until submenus are ported.

## History

- A first attempt (DeepSeek-generated `src/native`, an external overlay window with
  guessed offsets for a non-existent `arma3client.dll`) was discarded on 2026-11-08
  without being committed.
- `hamon_engine_boot.sqf` in the Hamon PBO is an earlier, non-working draft of the same
  idea (SQF can't write raw memory; `CBA_fnc_writeValue` doesn't exist).
