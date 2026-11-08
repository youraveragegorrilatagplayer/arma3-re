# Build 2.22.154089 (2026-10-03)

`arma3_x64.exe`, 37.4 MB, image base `0x140000000`, ASLR on, CFG off.
Internal PDB name: `O:\Arma3\Arma3Retail_DX11_x64.pdb` (symbols not public).

## Sections

| Section | RVA | Size | Entropy | Notes |
|---|---|---|---|---|
| `.text` | `0x1000` | `0x1a86e68` | 6.46 | Plain code, analyzable as is |
| `.rdata` | `0x1a88000` | `0x5ff9ea` | 5.75 | Strings, vtables, RTTI |
| `.data` | `0x2088000` | `0x1e6ec8` | 5.22 | |
| `.pdata` | `0x226f000` | `0x13cd10` | 6.88 | ~108k RUNTIME_FUNCTION entries = function boundaries |
| `.bind` | `0x263b000` | `0x39248` | 7.96 | Steam DRM stub; entry point (`0x263b310`) is here |

- 2 TLS callbacks (likely the DRM stub). Attach x64dbg to a running process.
- ~3,289 RTTI type descriptors (`.?AV...`) to name classes and vtables.

## Interesting imports

- Rendering: `d3d11` (`D3D11CreateDevice`, `D3D11CreateDeviceAndSwapChain`), `dxgi`
  (`CreateDXGIFactory`), `d3dx11_43`, `D3DCOMPILER_43`.
- Delay-loaded (seen in Ghidra, not in the normal import table):
  `PHYSX_64`, `PHYSXCOOKING_64`, `PHYSXFOUNDATION_64`, `OPENAL32`, `STEAM_API64`,
  `GFSDK_SSAO_D3D11.WIN64` (NVIDIA HBAO+), `TOBII.EYEX.CLIENT`.

## Leads

- **HBAO+ call site**: the engine passes the depth buffer and projection matrix to
  `GFSDK_SSAO_*` each frame. Good anchor for graphics mods.
- **Tobii head tracking**: external head pose already feeds the camera. Where it enters
  the camera code is a candidate hook for VR head pose.
- ~~**SQF command registration table**~~: found, see below.

## SQF command table

Full table: [`sqf-commands-2.22.154089.csv`](sqf-commands-2.22.154089.csv), made by
`scripts/ghidra/CommandTable.java`. 3,171 registrations (311 nular, 1,457 unary,
1,403 binary), 2,649 unique names, every one with its handler RVA, return/argument
types, binary priority and category.

There is **no static table**. 18 registration functions (e.g. `0x4a0b80`, the big
"General" one with a ~0x50000-byte stack frame; `0x2d2a70` core language; `0x8011f0`
hashmaps; `0x16a6f0` server) build descriptors on the stack with three constructors,
then hand them to the game state. Each constructor ends by allocating a
`NularOperator` / `UnaryOperator` / `BinaryOperator` (RTTI names) holding the handler.

| Constructor | RVA | Args (x64: RCX, RDX, R8, R9, then [rsp+0x20]...) |
|---|---|---|
| nular | `0x2bf790` | this, ret type, name, handler, strings... |
| unary | `0x2bf0f0` | this, ret type, name, handler, arg type, argName, desc, example, ..., category |
| binary | `0x2bfc30` | this, ret type, name, priority (`int`), handler, left type, right type, leftName, rightName, desc, ..., category |

Priority is 4 for normal binary commands, 6 for `+`.

### Types

- `0x2c0280 typeInfo(info*, name, createFn, "@STR_EVAL_TYPE...", displayName, desc, "Default", javaType, javaSig)`
  registers one of 35 base types (`ARRAY`, `BOOL`, `SCALAR`, `NaN`, `OBJECT`, `HASHMAP`...).
  Each gets the next bit (`1 << n`); `ANY` gets all bits.
- `0x2c0250 single(GameType* out, info*)` and `0x2c2e70 union(GameType* a, GameType* out, GameType* b)`
  (returns `out`) build the 66 `GameType` globals that commands reference, all from CRT static
  initializers around `0x18000` and `0x27000`.
- Handy globals: `ARRAY 0x2165f20`, `BOOL 0x21660a0`, `ANY 0x2166100`, `SCALAR 0x2166240`.

### Gaps

10 rows show `?` in a type: `hashValue`, `waitUntil`, the 4 `setJointDrive*`, and the
hashmap `get` / `in` / `deleteAt` / `merge`. Their type sets (e.g. "hashable", stored at
`0x21a37d8` / `0x21a37f8`) are built by a dynamic initializer the script doesn't follow.
Members it did resolve are right; `?` means "plus something unresolved".

### Names in the Ghidra project

Applied 2026-11-08 with `scripts/ghidra/ApplyCommandNames.java` (writable run):
3,106 distinct handlers (14 of them weren't functions yet and were created), plus the
18 registration functions (`sqf_register_<category>_<rva>`) and the constructors
(`sqf_ctor_*`, `sqf_type_*`). Scheme: `sqf_n_player`, `sqf_u_isNull__OBJECT`,
`sqf_b_isKindOf__STRING__STRING`; operators spelled out (`sqf_b_plus__NaN_SCALAR__NaN_SCALAR`);
one handler for several overloads drops the types; each handler's plate comment lists every
signature it serves. Reruns only touch `FUN_*` and `sqf_*` names, so hand-made names survive.
Pre-rename backup: `ghidra-project-backup-2026-11-08/` (not in git).

### After a game update

Constructor RVAs are script defaults. If counts drop, re-find them: `XrefDump.java` on
any command name's string RVA lands on `LEA R8,[name]` a few instructions before the
constructor `CALL`. Then pass e.g. `unary=0x2bf0f0` as extra args to `CommandTable.java`.
