// Small engine helpers shared by the feature modules (vehicle.cpp, weapons.cpp).
// Every function calls command handlers, so call them only from inside FeaturesRun (SEH,
// singleplayer world). Never pass a nil GameValue to a handler: these helpers check first.
#pragma once

#include <windows.h>
#include <cstdlib>
#include <string>
#include <vector>

#include "sqf_abi.hpp"

namespace hamon::eu {

using sqf::GameValue;
using sqf::Call;
using sqf::MakeArray;
using sqf::MakeArrayV;
using sqf::ArrAt;
using sqf::ArrCount;
using sqf::ArrF;
using sqf::S;
using sqf::N;
using sqf::B;
namespace c = sqf::cmd;

inline ULONGLONG Now() { return GetTickCount64(); }
inline float Rand(float m) { return static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX) * m; }

inline GameValue Player() { return Call(c::n_player); }
inline GameValue ObjNull() { return Call(c::n_objNull); }
inline bool IsNullObj(const GameValue& o) { return !o.data || Call(c::u_isNull__OBJECT, o).AsBool(); }
inline bool Alive(const GameValue& u) { return u.data && Call(c::u_alive__OBJECT, u).AsBool(); }
inline bool SameObj(const GameValue& a, const GameValue& b) { void* x = sqf::Entity(a); return x && x == sqf::Entity(b); }
inline bool IsKind(const GameValue& o, const char* k) { return o.data && Call(c::b_isKindOf__OBJECT__STRING, o, S(k)).AsBool(); }
inline bool ClassIsKind(const GameValue& cls, const char* k) { return Call(c::b_isKindOf__STRING__STRING, cls, S(k)).AsBool(); }
inline bool IsPlayerUnit(const GameValue& u) { return u.data && Call(c::u_isPlayer__OBJECT, u).AsBool(); }
inline bool NonEmpty(const GameValue& s) { return s.AsString()[0] != 0; }
inline float Dist(const GameValue& a, const GameValue& b) { return Call(c::b_distance__ARRAY_OBJECT__ARRAY_OBJECT, a, b).AsNumber(); }
inline GameValue Parent(const GameValue& u) { return Call(c::u_objectParent__OBJECT, u); }

inline GameValue Vec3(float x, float y, float z) { return MakeArray({N(x), N(y), N(z)}); }
inline void ToF3(const GameValue& a, float out[3]) { for (int i = 0; i < 3; ++i) out[i] = ArrF(a, i); }

inline std::vector<GameValue> ToVec(const GameValue& a) {
    std::vector<GameValue> v;
    for (int i = 0, n = ArrCount(a); i < n; ++i) v.push_back(ArrAt(a, i));
    return v;
}
inline bool InList(const std::vector<GameValue>& v, const GameValue& o) {
    for (const GameValue& x : v) if (SameObj(x, o)) return true;
    return false;
}

// Config access: Cfg(Cfg(ConfigFile(), "CfgVehicles"), cls) is configFile >> "CfgVehicles" >> cls.
inline GameValue ConfigFile() { return Call(c::n_configFile); }
inline GameValue Cfg(const GameValue& base, const char* name) { return Call(c::b_gtgt__CONFIG__STRING, base, S(name)); }
inline GameValue Cfg(const GameValue& base, const GameValue& name) { return Call(c::b_gtgt__CONFIG__STRING, base, name); }
inline std::string CfgText(const GameValue& base, const char* name) { return Call(c::u_getText__CONFIG, Cfg(base, name)).AsString(); }
inline float CfgNum(const GameValue& base, const char* name) { return Call(c::u_getNumber__CONFIG, Cfg(base, name)).AsNumber(); }
inline std::string DisplayName(const GameValue& obj) {
    return Call(c::u_getText__CONFIG, Cfg(Call(c::u_configOf__OBJECT, obj), "displayName")).AsString();
}

// ---- variables and mod (ACE / CBA) hooks ----

inline GameValue MissionNs() { return Call(c::n_missionNamespace); }
inline GameValue NsVar(const char* n) { return Call(c::b_getVariable__NAMESPACE__STRING, MissionNs(), S(n)); }
inline void SetNsVar(const char* n, const GameValue& v) {
    Call(c::b_setVariable__NAMESPACE__ARRAY, MissionNs(), MakeArray({S(n), v}));
}
inline GameValue ObjVar(const GameValue& o, const char* n, const GameValue& def) {
    return Call(c::b_getVariable__OBJECT__ARRAY, o, MakeArray({S(n), def}));
}
inline void SetObjVar(const GameValue& o, const char* n, const GameValue& v) {
    Call(c::b_setVariable__OBJECT__ARRAY, o, MakeArray({S(n), v}));
}

// Call a mod's own function (its compiled CODE value from missionNamespace) with args, through
// the engine's `call` handler: ACE/CBA run their own logic, no script text of ours is compiled.
// False when the mod isn't loaded.
inline bool CallModFn(const char* fn, const GameValue& args) {
    GameValue code = NsVar(fn);
    if (code.IsNil()) return false;
    Call(c::b_call__ANY__CODE, args, code);
    return true;
}
// Same, scheduled (`args spawn fn`), for mod functions that wait or sleep (BIS_fnc_arsenal).
// spawn has two binary ANY/CODE handlers in the table: 0x52e800 (category General, registered
// with the other script commands) is the normal one; 0x16e700 is a Server-category variant.
inline bool SpawnModFn(const char* fn, const GameValue& args) {
    GameValue code = NsVar(fn);
    if (code.IsNil()) return false;
    Call(c::b_spawn__ANY__CODE_2, args, code);
    return true;
}
inline bool HasModFn(const char* fn) { return !NsVar(fn).IsNil(); }
inline bool HasAceMedical() { return !NsVar("ace_medical_treatment_fnc_fullHealLocal").IsNil(); }
inline bool HasAceFatigue() { return !NsVar("ace_advanced_fatigue_anReserve").IsNil(); }

// Damage on/off for a unit, both switches: the engine's allowDamage and ACE medical's
// ace_medical_allowDamage (what CBA/ACE "blockDamage" sets; ACE ignores all hits while it's false).
inline void SetDamageAllowed(const GameValue& u, bool allow) {
    if (!u.data) return;
    Call(c::b_allowDamage, u, B(allow));
    if (ObjVar(u, "ace_medical_allowDamage", B(true)).AsBool() != allow) SetObjVar(u, "ace_medical_allowDamage", B(allow));
}

// Full heal: vanilla damage, plus ACE's own full heal (wounds, blood, pain, unconsciousness).
inline void HealUnit(const GameValue& u) {
    if (!u.data) return;
    Call(c::b_setDamage, u, N(0.0f));
    CallModFn("ace_medical_treatment_fnc_fullHealLocal", MakeArray({u}));
}
// Hurt by vanilla or ACE standards (Hamon's auto-heal test).
inline bool IsHurt(const GameValue& u) {
    if (Call(c::u_damage__OBJECT, u).AsNumber() > 0.0f) return true;
    if (!HasAceMedical()) return false;
    return ObjVar(u, "ace_medical_bloodVolume", N(6.0f)).AsNumber() < 6.0f ||
           ObjVar(u, "ace_medical_pain", N(0.0f)).AsNumber() > 0.0f ||
           ObjVar(u, "ACE_isUnconscious", B(false)).AsBool();
}

// Put the player in the driver's seat if it's free, otherwise any free seat.
inline void GetIn(const GameValue& v) {
    GameValue p = Player();
    if (Call(c::b_emptyPositions__OBJECT__ARRAY_STRING, v, S("driver")).AsNumber() > 0.0f) Call(c::b_moveInDriver, p, v);
    else Call(c::b_moveInAny, p, v);
}
inline bool PlayerIn(const GameValue& v) { return SameObj(Parent(Player()), v); }

}  // namespace hamon::eu
