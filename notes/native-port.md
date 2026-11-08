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
   an ImGui window. A simulation-thread hook turned out unnecessary (see result).
3. Port the menu engine (nodes, render, navigation, prompt, notify).
4. Port tabs one at a time, most-used commands first.

## Skeleton (native/)

| File | What it does |
|---|---|
| `include/sqf_abi.hpp` | value types and `sqf::Call` invoker (see `sqf-abi.md`) |
| `hamon/build_check.hpp` | PE timestamp/size plus the first 16 bytes of every called function must match 2.22.154089 |
| `hamon/present_hook.cpp` | patches `IDXGISwapChain::Present` (vtable slot 8, shared by all DXGI swapchains) |
| `hamon/dllmain.cpp` | gates, once-a-second singleplayer check, ABI self-test, `systemChat` greeting, Ctrl+End unload |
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
5. Ctrl+End unloads; the log ends with "Present restored, freeing the DLL".

## History

- A first attempt (DeepSeek-generated `src/native`, an external overlay window with
  guessed offsets for a non-existent `arma3client.dll`) was discarded on 2026-11-08
  without being committed.
- `hamon_engine_boot.sqf` in the Hamon PBO is an earlier, non-working draft of the same
  idea (SQF can't write raw memory; `CBA_fnc_writeValue` doesn't exist).
