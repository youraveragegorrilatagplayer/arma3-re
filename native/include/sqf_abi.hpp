// SQF command ABI for arma3_x64.exe 2.22.154089 (2026-10-03).
// Evidence and decompile references: notes/sqf-abi.md. Handler RVAs: notes/sqf-commands-2.22.154089.csv.
//
// Every SQF command handler has one of three signatures (MSVC x64):
//   nular   GameValue* h(GameValue* ret, GameState* gs)
//   unary   GameValue* h(GameValue* ret, GameState* gs, const GameValue* right)
//   binary  GameValue* h(GameValue* ret, GameState* gs, const GameValue* left, const GameValue* right)
// The handler writes `ret` (vtable + data) without releasing what was there, so always pass
// an empty GameValue. Call handlers only from the engine's simulation thread.
#pragma once

#include <cstdint>
#include <initializer_list>
#include <intrin.h>
#include <vector>
#include <windows.h>

#include "sqf_cmds_gen.hpp"   // sqf::cmd::<command> handler RVAs for every overload

namespace sqf {

namespace rva {
    // Globals
    constexpr uintptr_t GameState       = 0x208c080;  // static GameState object (pass its address as gs)
    constexpr uintptr_t GWorldPtr       = 0x22116a8;  // World* global
    constexpr uintptr_t AllocatorPtr    = 0x20880c8;  // global allocator object*: vtbl[1] alloc(size), vtbl[3] free(ptr)
    constexpr uintptr_t GameValueVtbl   = 0x1a901d8;  // GameValue::vftable
    // Value constructors
    constexpr uintptr_t MakeScalar      = 0x2c0500;   // GameValue* (GameValue* out, float)
    constexpr uintptr_t MakeBool        = 0x2c0780;   // GameValue* (GameValue* out, bool)
    constexpr uintptr_t MakeString      = 0x2c0470;   // GameValue* (GameValue* out, RStringBuf** str)
    constexpr uintptr_t RStringFromCStr = 0x127440;   // RStringBuf* (const char*), refcount starts at 0
    // A few handlers (full list in the CSV)
    constexpr uintptr_t n_isMultiplayer = 0x8905d0;
    constexpr uintptr_t n_diag_tickTime = 0x887f00;
    constexpr uintptr_t n_player        = 0x892060;
    constexpr uintptr_t n_time          = 0x888070;
    constexpr uintptr_t u_systemChat    = 0x197600;
    constexpr uintptr_t u_toUpper       = 0x2e4a60;
    constexpr uintptr_t u_typeOf        = 0x516800;   // typeOf OBJECT -> STRING
    constexpr uintptr_t u_alive         = 0x507c40;   // alive OBJECT -> BOOL
    constexpr uintptr_t u_damage        = 0x50e340;   // damage OBJECT -> SCALAR
    constexpr uintptr_t b_allowDamage   = 0x508130;   // OBJECT allowDamage BOOL
    constexpr uintptr_t b_setDamage     = 0x51e9e0;   // OBJECT setDamage SCALAR|ARRAY
    constexpr uintptr_t b_setCaptive    = 0x51e700;   // OBJECT setCaptive BOOL|SCALAR
    constexpr uintptr_t b_hideObject    = 0x49e240;   // OBJECT hideObject BOOL
    constexpr uintptr_t b_setFatigue    = 0x51f1a0;   // OBJECT setFatigue SCALAR
    constexpr uintptr_t b_enableStamina = 0x877620;   // OBJECT enableStamina BOOL
    constexpr uintptr_t b_setAnimSpeedCoef = 0x877cb0; // OBJECT setAnimSpeedCoef SCALAR
    constexpr uintptr_t b_setUnitRecoilCoef = 0x53af80; // OBJECT setUnitRecoilCoefficient SCALAR
    constexpr uintptr_t b_setCustomAimCoef = 0x877db0; // OBJECT setCustomAimCoef SCALAR
    constexpr uintptr_t u_currentMuzzle = 0x46ac40;    // currentMuzzle OBJECT -> STRING
    constexpr uintptr_t b_setAmmo       = 0x535840;    // OBJECT setAmmo ARRAY [muzzle, count]
    constexpr uintptr_t u_posCameraToWorld = 0x7ea9b0; // positionCameraToWorld ARRAY -> ARRAY (AGL)
    constexpr uintptr_t u_createVehicle = 0x54aa60;    // createVehicle ARRAY -> OBJECT
    constexpr uintptr_t b_setVelocity   = 0x523fd0;    // OBJECT setVelocity ARRAY
    constexpr uintptr_t b_setVectorDirAndUp = 0x523970; // OBJECT setVectorDirAndUp ARRAY
    constexpr uintptr_t u_isNull        = 0x518ff0;    // isNull OBJECT -> BOOL
    constexpr uintptr_t u_getCameraViewDirection = 0x50e440; // OBJECT -> ARRAY
    constexpr uintptr_t u_inputAction   = 0x4870f0;    // inputAction STRING -> SCALAR
    constexpr uintptr_t u_objectParent  = 0x4904d0;    // objectParent OBJECT -> OBJECT
    constexpr uintptr_t u_getTerrainHeightASL = 0x497940; // ARRAY -> SCALAR
    constexpr uintptr_t b_setPosASL     = 0x5216e0;    // OBJECT setPosASL ARRAY
    constexpr uintptr_t n_diag_deltaTime = 0x887e00;   // diag_deltaTime -> SCALAR
    constexpr uintptr_t u_position      = 0x5121f0;    // position OBJECT -> ARRAY (AGL)
    constexpr uintptr_t u_velocity      = 0x516ea0;    // velocity OBJECT -> ARRAY
    // Array construction helpers and the ARRAY GameType global.
    constexpr uintptr_t fn_createArray  = 0x2c9100;    // (GameState*, GameValue* out, GameType** ARRAY)
    constexpr uintptr_t fn_arrayResize  = 0x17c4f0;    // (AutoArray*, int newSize)
    constexpr uintptr_t g_ArrayType     = 0x2165f20;
    constexpr uintptr_t n_allUnits      = 0x889380;   // allUnits -> ARRAY
    constexpr uintptr_t u_getPosASL     = 0x512410;   // getPosASL OBJECT -> ARRAY
    // Engine helper (not a command): unwrap an OBJECT GameValue to its raw entity pointer.
    constexpr uintptr_t fn_entityFromValue = 0x8df6f0;
}

inline uintptr_t ModuleBase() {
    static const uintptr_t b = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    return b;
}
template <class T> inline T At(uintptr_t r) { return reinterpret_cast<T>(ModuleBase() + r); }

struct GameState;   // opaque
struct World;       // opaque
struct GameType;    // opaque (see notes: type info / GameType globals)

// Engine allocator used for RString buffers.
struct Allocator {
    void** vtbl;
    void* Alloc(size_t n) { return reinterpret_cast<void* (*)(Allocator*, size_t)>(vtbl[1])(this, n); }
    void  Free(void* p)   { reinterpret_cast<void (*)(Allocator*, void*)>(vtbl[3])(this, p); }
    static Allocator* Get() { return *At<Allocator**>(rva::AllocatorPtr); }
};

// Refcounted string buffer behind RString: { int32 ref; pad; uint64 size incl. NUL; char[] }.
struct RStringBuf {
    volatile long ref;
    int32_t       pad;
    uint64_t      size;
    char          text[1];
    void AddRef()  { _InterlockedIncrement(&ref); }
    void Release() { if (_InterlockedDecrement(&ref) == 0) Allocator::Get()->Free(this); }
};

// Base of every value payload (BaseRefCount<1> + IDebugValue). Payload starts at +0x18.
struct GameData {
    void**        vtbl;       // +0x00
    volatile long ref;        // +0x08
    int32_t       pad;
    void**        debugVtbl;  // +0x10 IDebugValue
    // vtable slots: [1] release-when-unused, [3] type, [4] bool, [5] number, [6] string
    void AddRef()  { _InterlockedIncrement(&ref); }
    void Release() { if (_InterlockedDecrement(&ref) == 0) reinterpret_cast<void (*)(GameData*)>(vtbl[1])(this); }
    const GameType* Type()  { return reinterpret_cast<const GameType* (*)(GameData*)>(vtbl[3])(this); }
    bool   Bool()           { return reinterpret_cast<bool (*)(GameData*)>(vtbl[4])(this); }
    float  Number()         { return reinterpret_cast<float (*)(GameData*)>(vtbl[5])(this); }
    RStringBuf** String()   { return reinterpret_cast<RStringBuf** (*)(GameData*)>(vtbl[6])(this); }
};
static_assert(sizeof(GameData) == 0x18, "payload must start at +0x18");

// 16 bytes: { GameValue::vftable, GameData* }. nil when data == nullptr.
struct GameValue {
    void**    vtbl = At<void**>(rva::GameValueVtbl);
    GameData* data = nullptr;

    GameValue() = default;
    GameValue(const GameValue& o) : vtbl(o.vtbl), data(o.data) { if (data) data->AddRef(); }
    GameValue& operator=(const GameValue& o) {
        if (o.data) o.data->AddRef();
        if (data) data->Release();
        data = o.data;
        return *this;
    }
    GameValue(GameValue&& o) noexcept : vtbl(o.vtbl), data(o.data) { o.data = nullptr; }
    ~GameValue() { if (data) data->Release(); }

    bool  IsNil() const  { return data == nullptr; }
    bool  AsBool() const { return data && data->Bool(); }
    float AsNumber() const { return data ? data->Number() : 0.0f; }
    const char* AsString() const {   // valid while this value lives
        if (!data) return "";
        RStringBuf* b = *data->String();
        return b ? b->text : "";
    }

    static GameValue Number(float f) {
        GameValue v; v.data = nullptr;
        reinterpret_cast<GameValue* (*)(GameValue*, float)>(ModuleBase() + rva::MakeScalar)(&v, f);
        return v;
    }
    static GameValue Bool(bool b) {
        GameValue v;
        reinterpret_cast<GameValue* (*)(GameValue*, bool)>(ModuleBase() + rva::MakeBool)(&v, b);
        return v;
    }
    static GameValue String(const char* s) {
        RStringBuf* b = reinterpret_cast<RStringBuf* (*)(const char*)>(ModuleBase() + rva::RStringFromCStr)(s);
        if (b) b->AddRef();
        GameValue v;
        reinterpret_cast<GameValue* (*)(GameValue*, RStringBuf**)>(ModuleBase() + rva::MakeString)(&v, &b);
        if (b) b->Release();   // MakeString took its own reference
        return v;
    }
};
static_assert(sizeof(GameValue) == 0x10, "GameValue is two pointers");

using NularFn  = GameValue* (*)(GameValue* ret, GameState* gs);
using UnaryFn  = GameValue* (*)(GameValue* ret, GameState* gs, const GameValue* right);
using BinaryFn = GameValue* (*)(GameValue* ret, GameState* gs, const GameValue* left, const GameValue* right);

// ARRAY payload (direct reads): element pointer at data+0x18, int32 count at data+0x20,
// each element a 16-byte GameValue.
inline int ArrCount(const GameValue& a) { return a.data ? *reinterpret_cast<int*>(reinterpret_cast<char*>(a.data) + 0x20) : 0; }
inline const GameValue* ArrElems(const GameValue& a) {
    return a.data ? *reinterpret_cast<const GameValue**>(reinterpret_cast<char*>(a.data) + 0x18) : nullptr;
}
inline float ArrF(const GameValue& a, int i) {   // element i as a scalar float
    const GameValue* e = ArrElems(a);
    if (!e || i < 0 || i >= ArrCount(a) || !e[i].data) return 0.0f;
    return *reinterpret_cast<float*>(reinterpret_cast<char*>(e[i].data) + 0x18);
}

inline GameState* State() { return At<GameState*>(rva::GameState); }
inline World* GWorld() { return *At<World**>(rva::GWorldPtr); }

// Build an ARRAY GameValue from elements. createArray -> empty array; its AutoArray lives at
// data+0x18 ({buffer, count, capacity}); resize grows it and nils the slots; then set each
// element's data pointer directly with a refcount bump. Nil elements stay nil.
inline GameValue MakeArrayN(const GameValue* items, int n) {
    GameValue arr;
    reinterpret_cast<GameValue* (*)(GameState*, GameValue*, void*)>(ModuleBase() + rva::fn_createArray)(
        State(), &arr, At<void*>(rva::g_ArrayType));
    if (!arr.data || n <= 0) return arr;
    void* autoArr = reinterpret_cast<char*>(arr.data) + 0x18;
    reinterpret_cast<void (*)(void*, int)>(ModuleBase() + rva::fn_arrayResize)(autoArr, n);
    GameValue* buf = *reinterpret_cast<GameValue**>(reinterpret_cast<char*>(arr.data) + 0x18);
    if (!buf) return arr;
    for (int i = 0; i < n; ++i) {
        if (items[i].data) { buf[i].data = items[i].data; items[i].data->AddRef(); }
    }
    return arr;
}
inline GameValue MakeArray(std::initializer_list<GameValue> items) {
    return MakeArrayN(items.begin(), static_cast<int>(items.size()));
}
inline GameValue MakeArrayV(const std::vector<GameValue>& items) {
    return MakeArrayN(items.data(), static_cast<int>(items.size()));
}

inline GameValue Call(uintptr_t handlerRva) {
    GameValue r; At<NularFn>(handlerRva)(&r, State()); return r;
}
inline GameValue Call(uintptr_t handlerRva, const GameValue& right) {
    GameValue r; At<UnaryFn>(handlerRva)(&r, State(), &right); return r;
}
inline GameValue Call(uintptr_t handlerRva, const GameValue& left, const GameValue& right) {
    GameValue r; At<BinaryFn>(handlerRva)(&r, State(), &left, &right); return r;
}

// Short constructors, so native code reads close to the SQF it ports.
inline GameValue S(const char* s) { return GameValue::String(s); }
inline GameValue N(float f) { return GameValue::Number(f); }
inline GameValue B(bool b) { return GameValue::Bool(b); }

// Element i of an ARRAY (a nil value when out of range). Valid while the array lives.
inline const GameValue& ArrAt(const GameValue& a, int i) {
    static const GameValue nil;
    const GameValue* e = ArrElems(a);
    return (e && i >= 0 && i < ArrCount(a)) ? e[i] : nil;
}

// Raw entity behind an OBJECT value (nullptr for objNull); compares object identity.
inline void* Entity(const GameValue& obj) {
    if (!obj.data) return nullptr;
    return reinterpret_cast<void* (*)(const GameValue*)>(ModuleBase() + rva::fn_entityFromValue)(&obj);
}

// Singleplayer gate: false whenever there is no world yet or the session is multiplayer.
inline bool IsSingleplayer() {
    if (!GWorld()) return false;
    return !Call(rva::n_isMultiplayer).AsBool();
}

}  // namespace sqf
