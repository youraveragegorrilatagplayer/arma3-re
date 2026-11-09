# SQF handler ABI (build 2.22.154089)

How native code calls any SQF command handler from `sqf-commands-2.22.154089.csv`.
Implemented in [`native/include/sqf_abi.hpp`](../native/include/sqf_abi.hpp). All addresses are RVAs.
Everything here was read from Ghidra decompiles on 2026-11-08 (`Peek.java d:<rva>`), not tested
in a running game yet.

## Handler signatures

| Kind | Signature | Evidence |
|---|---|---|
| nular | `GameValue* h(GameValue* ret, GameState* gs)` | `diag_tickTime` `0x887f00`, `player` `0x892060`, `isMultiplayer` `0x8905d0` |
| unary | `GameValue* h(GameValue* ret, GameState* gs, const GameValue* right)` | `isNull OBJECT` `0x518ff0`, `toUpper` `0x2e4a60`, `systemChat` `0x197600` |
| binary | `GameValue* h(GameValue* ret, GameState* gs, const GameValue* left, const GameValue* right)` | `vectorAdd` `0x8d5e30`, `+` `0x2e3ed0`, `hideObject` `0x49e240` |

Handlers write `ret->vtbl` and `ret->data` directly (no release of old contents) and return
`ret`. NOTHING results are `{GameValue::vftable, nullptr}`. Type errors are reported through
`gs` (`0x2e8800(gs, expectedType, gotType, 0)`), so pass a real GameState.

## Globals

- `0x208c080` **GameState** (static object, not a pointer). The server-command registrar
  `0x16a6f0` looks commands up in it by name (`0x2cb0d0` nular, `0x2cb050` unary,
  `0x2cb1c0` binary) to copy `allusers`, `missionnamespace`, `callextension`... into a
  restricted secondary state. Command tables start around `gs + 0x4fc0`.
- `0x22116a8` **World\*** (`GWorld`). `isMultiplayer` = `*(int*)(GWorld + 0x1be8) == 0`.
  `player` in singleplayer: `*(GWorld + 0x2d80) + 8` (when the network global `0x2088a00`
  is null).
- `0x20880c8` **allocator object\***: `vtbl[1](this, size)` allocates, `vtbl[3](this, ptr)` frees.
  Used for RString buffers and other engine heap blocks.

## GameValue

16 bytes: `{ void** vtbl = 0x1a901d8 (GameValue::vftable, base SerializeClass), GameData* data }`.
Destructor `0x147db0` releases `data`.

## GameData (value payloads)

| Offset | Field |
|---|---|
| `+0x00` | vtable (`BaseRefCount<1>` derived) |
| `+0x08` | int32 refcount |
| `+0x10` | second vtable (`IDebugValue`) |
| `+0x18` | payload |

Vtable slots (from `GameDataScalar::vftable` `0x1a938d0` and the handlers that call them):

| Slot | Offset | Meaning | Seen in |
|---|---|---|---|
| 0 | `+0x00` | deleting destructor `(this, flags)` | `0x17e140` |
| 1 | `+0x08` | release-when-unused, calls slot 0 with flag 1 | `0x137dd0` |
| 3 | `+0x18` | `GameType*` of the value | `isNull`, `vectorAdd` |
| 4 | `+0x20` | get bool | `hideObject` |
| 5 | `+0x28` | get number (float) | `0x2c2570` |
| 6 | `+0x30` | get string, returns `RStringBuf**` | `systemChat`, `toUpper` |

Release rule (seen everywhere): `if (InterlockedDecrement(&data->ref) == 0) data->vtbl[1](data)`.

Concrete payloads:
- **Scalar**: float at `+0x18`, 0x20 bytes, pool `0x2166850`. Ctor `0x2c0500(out, float)`
  (float in XMM1).
- **Bool**: static singletons (`true` `0x208c378`, `false` `0x208c398`), refcounted anyway.
  Ctor `0x2c0780(out, bool)`.
- **String**: `RStringBuf*` at `+0x18`, pool `0x21669a0`. Ctor `0x2c0470(out, RStringBuf**)`
  takes its own reference.
- **Array**: element pointer at `+0x18` (16-byte GameValues), int32 count at `+0x20`.
  Created via the type's create function: `0x2c9100(gs, out, &ARRAY)`.
- **Object**: 0x28 bytes, pool `0x216fcc0`, object link at `+0x18` (`*(link) + 8` is the
  entity). Ctor `0x186a70(out, entity, 0)`.

## RString buffer

`{ int32 ref; int32 pad; uint64 size_incl_nul; char text[] }`, allocated with the global
allocator (`strlen + 0x18` bytes). `0x127440(const char*)` builds one with ref 0; holders
`AddRef`, and the last release frees it through the allocator.

## Array construction

Build an ARRAY GameValue (`sqf::MakeArray`):
- `0x2c9100 createArray(gs, out, &ARRAY_type)` makes an empty array into `out`.
- The array's AutoArray lives at `out.data + 0x18`: `{ GameValue* buffer (+0x18), int32 count
  (+0x20), int32 capacity (+0x28) }`, elements 16 bytes each.
- `0x17c4f0 arrayResize(AutoArray*, n)` grows the buffer and fills new slots with nil
  `{GameValue::vftable, 0}`; `0x165ba0` is its realloc helper.
- Then set each element's `data` pointer directly and `AddRef` it.

ARRAY type global: `0x2165f20` (pass its address, not its value).

## Not known yet

- Which thread is safe to call handlers from, and the hook point for it (simulation tick).
- Hashmap and code values; reading non-scalar array elements generically.
- Whether calling handlers outside script execution trips any assertion (needs a live test).
