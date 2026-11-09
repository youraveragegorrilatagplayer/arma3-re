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

// Put the player in the driver's seat if it's free, otherwise any free seat.
inline void GetIn(const GameValue& v) {
    GameValue p = Player();
    if (Call(c::b_emptyPositions__OBJECT__ARRAY_STRING, v, S("driver")).AsNumber() > 0.0f) Call(c::b_moveInDriver, p, v);
    else Call(c::b_moveInAny, p, v);
}
inline bool PlayerIn(const GameValue& v) { return SameObj(Parent(Player()), v); }

}  // namespace hamon::eu
