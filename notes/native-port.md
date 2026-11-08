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
2. Skeleton DLL: **written, builds, not yet tested in game** (see below). Still to add:
   ImGui window and a simulation-thread hook if Present turns out to run elsewhere.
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
Checked so far: clean build at `/W4 /WX`; injector reports a missing game; loading the DLL in
a non-Arma process logs the refusal and unloads.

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
