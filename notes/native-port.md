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
2. Skeleton DLL: load, resolve RVAs/signatures, hook the game thread and `Present`,
   singleplayer gate, ImGui hello window.
3. Port the menu engine (nodes, render, navigation, prompt, notify).
4. Port tabs one at a time, most-used commands first.

## History

- A first attempt (DeepSeek-generated `src/native`, an external overlay window with
  guessed offsets for a non-existent `arma3client.dll`) was discarded on 2026-11-08
  without being committed.
- `hamon_engine_boot.sqf` in the Hamon PBO is an earlier, non-working draft of the same
  idea (SQF can't write raw memory; `CBA_fnc_writeValue` doesn't exist).
