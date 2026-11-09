#include "vehicle.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>

#include "engine_util.hpp"
#include "features.hpp"
#include "overlay.hpp"   // Notify, OverlayBackRefresh
#include "log.hpp"

namespace hamon {

const char* const kVehCatNames[kVehCats] = {"Cars", "Tanks", "Helicopters", "Planes", "Boats", "Drones", "Static Weapons"};

namespace {

using namespace eu;

// ---- state (heap, never freed: no engine calls from static destructors at unload) ----

struct Threat { GameValue src; bool missile; };

struct V {
    std::vector<VehEntry> catalog;
    bool catalogBuilt = false;

    std::vector<GameValue> spawned, godVehicles, hiddenVehicles, spawnedGod;
    GameValue lastSpawned, lastVehicle, saved;
    std::vector<std::string> markers;

    GameValue listVeh;                       // the vehicle Paint/Parts were listed for
    std::vector<std::vector<std::string>> paintTextures;
    std::vector<std::string> partSources;
    const char* listNote = "";

    std::vector<Threat> threats;             // last getSensorThreats result (locked / missile)
    GameValue cmVeh;
    int cmBursts = 0;
    ULONGLONG cmNext = 0, cmBusyUntil = 0, spoofAt = 0;

    bool prevGod = false, prevHidden = false, prevMarkers = false;
    ULONGLONG godNext = 0, fuelNext = 0, repairNext = 0, ammoNext = 0, flipNext = 0, markerNext = 0, threatNext = 0, trackNext = 0, wreckNext = 0, hideNext = 0, spawnGodNext = 0;
};
V& Vx() { static V* v = new V(); return *v; }

int g_arg = 0;                                // argument for the FeaturesRun(void()) wrappers
std::vector<std::string> g_labels;            // output of the list builders

GameValue RelPos(float d, float dir) { return Call(c::b_getRelPos__OBJECT__ARRAY, Player(), MakeArray({N(d), N(dir)})); }
GameValue CfgVehicles() { return Cfg(ConfigFile(), "CfgVehicles"); }

void Prune(std::vector<GameValue>& v) {
    v.erase(std::remove_if(v.begin(), v.end(), [](const GameValue& o) { return IsNullObj(o); }), v.end());
}
void RemoveObj(std::vector<GameValue>& v, const GameValue& o) {
    v.erase(std::remove_if(v.begin(), v.end(), [&](const GameValue& x) { return SameObj(x, o); }), v.end());
}
bool HasCrew(const GameValue& v) { return ArrCount(Call(c::u_crew__OBJECT, v)) > 0; }
void DeleteVeh(const GameValue& v) {
    if (PlayerIn(v)) Call(c::u_moveOut__OBJECT, Player());
    Call(c::u_deleteVehicle__OBJECT, v);
}

// HMN_fnc_myVehicle: the one you're in, your last one, or the one you're looking at.
GameValue MyVehicle(bool quiet = false) {
    V& s = Vx();
    GameValue p = Player();
    GameValue v = Parent(p);
    if (!IsNullObj(v)) { s.lastVehicle = v; return v; }
    if (Alive(s.lastVehicle)) return s.lastVehicle;
    GameValue look = Call(c::n_cursorObject);
    if (IsKind(look, "AllVehicles") && !IsKind(look, "Man") && Dist(p, look) < 50.0f) return look;
    if (!quiet) Notify("No vehicle: get in one, or look at one.");
    return GameValue();
}

// ---- catalog (fn_vehiclecatalog.sqf), walked natively instead of configClasses ----

void BuildCatalogUnsafe() {
    V& s = Vx();
    s.catalog.clear();
    GameValue root = CfgVehicles();
    GameValue factions = Cfg(ConfigFile(), "CfgFactionClasses");
    std::map<std::string, std::string> modNames, factionNames;
    int n = static_cast<int>(Call(c::u_count__CONFIG, root).AsNumber());
    for (int i = 0; i < n; ++i) {
        GameValue e = Call(c::b_select__CONFIG__SCALAR, root, N(static_cast<float>(i)));
        if (!Call(c::u_isClass__CONFIG, e).AsBool() || CfgNum(e, "scope") != 2.0f) continue;
        std::string dn = CfgText(e, "displayName");
        if (dn.empty()) continue;
        GameValue cls = Call(c::u_configName__CONFIG, e);
        if (!ClassIsKind(cls, "AllVehicles") || ClassIsKind(cls, "Man") || ClassIsKind(cls, "ParachuteBase")) continue;
        int cat = -1;
        if (CfgNum(e, "isUav") == 1.0f)                cat = kDrones;
        else if (ClassIsKind(cls, "StaticWeapon"))     cat = kStatic;
        else if (ClassIsKind(cls, "Helicopter"))       cat = kHelicopters;
        else if (ClassIsKind(cls, "Plane"))            cat = kPlanes;
        else if (ClassIsKind(cls, "Ship"))             cat = kBoats;
        else if (ClassIsKind(cls, "Tank"))             cat = kTanks;
        else if (ClassIsKind(cls, "Car"))              cat = kCars;
        if (cat < 0) continue;

        std::string src = Call(c::u_configSourceMod__CONFIG, e).AsString();
        auto m = modNames.find(src);
        if (m == modNames.end()) {
            std::string name;
            if (!src.empty()) {
                GameValue r = Call(c::u_modParams__ARRAY, MakeArray({S(src.c_str()), MakeArray({S("name")})}));
                name = ArrAt(r, 0).AsString();
            }
            m = modNames.emplace(src, name.empty() ? "Arma 3" : name).first;
        }
        std::string fc = CfgText(e, "faction");
        auto f = factionNames.find(fc);
        if (f == factionNames.end()) {
            std::string name = fc.empty() ? "" : CfgText(Cfg(factions, fc.c_str()), "displayName");
            f = factionNames.emplace(fc, name.empty() ? "Other" : name).first;
        }
        s.catalog.push_back({dn, cls.AsString(), m->second, f->second, cat});
    }
    std::sort(s.catalog.begin(), s.catalog.end(), [](const VehEntry& a, const VehEntry& b) {
        int k = _stricmp(a.name.c_str(), b.name.c_str());
        return k != 0 ? k < 0 : a.cls < b.cls;
    });
    Log("vehicle catalog: %d vehicles from %d config classes, %d mods", static_cast<int>(s.catalog.size()), n,
        static_cast<int>(modNames.size()));
}

// ---- spawning (fn_spawnvehicle.sqf) ----

void SpawnUnsafe() {
    V& s = Vx();
    if (g_arg < 0 || g_arg >= static_cast<int>(s.catalog.size())) return;
    const VehEntry& ent = s.catalog[g_arg];
    GameValue cls = S(ent.cls.c_str());
    bool isAir = ClassIsKind(cls, "Air");
    bool isUav = ent.cat == kDrones;
    GameValue p = Player();
    GameValue old = Parent(p);
    bool hasOld = !IsNullObj(old);
    float oldVel[3] = {0, 0, 0}, oldPos[3];
    if (hasOld) ToF3(Call(c::u_velocity__OBJECT, old), oldVel);
    ToF3(Call(c::u_getPosATL__OBJECT, hasOld ? old : p), oldPos);
    float oldDir = Call(c::u_getDir__OBJECT, hasOld ? old : p).AsNumber();
    float myDir = Call(c::u_getDir__OBJECT, p).AsNumber();

    if (g_feat.spDeletePrev && !IsNullObj(s.lastSpawned)) {
        RemoveObj(s.spawned, s.lastSpawned);
        DeleteVeh(s.lastSpawned);
    }

    float spd = std::sqrt(oldVel[0] * oldVel[0] + oldVel[1] * oldVel[1] + oldVel[2] * oldVel[2]);
    bool keepVel = g_feat.spKeepVel && spd > 1.0f;
    float pos[3] = {oldPos[0], oldPos[1], oldPos[2]};
    if (g_feat.spFront && !keepVel) ToF3(RelPos(10.0f, 0.0f), pos);
    if (keepVel && Alive(old))   // old vehicle still there: spawn clear of it along the direction of travel
        for (int i = 0; i < 3; ++i) pos[i] = oldPos[i] + oldVel[i] / spd * 15.0f;
    if (isAir && g_feat.spAirInAir && !keepVel) pos[2] = 300.0f;
    bool flying = isAir && (g_feat.spAirInAir || (keepVel && pos[2] > 5.0f));

    GameValue veh = Call(c::u_createVehicle__ARRAY,
                         MakeArray({cls, Vec3(pos[0], pos[1], pos[2]), MakeArray({}), N(0.0f), S(flying ? "FLY" : "NONE")}));
    if (IsNullObj(veh)) { Notify("Couldn't spawn %s.", ent.name.c_str()); return; }
    Call(c::b_setDir__OBJECT__SCALAR, veh, N(keepVel ? oldDir : myDir));
    if (keepVel) Call(c::b_setPosATL__OBJECT__ARRAY, veh, Vec3(pos[0], pos[1], pos[2]));

    Call(c::b_setVariable__OBJECT__ARRAY, veh, MakeArray({S("HMN_spawned"), B(true), B(true)}));
    s.lastSpawned = veh;
    s.lastVehicle = veh;
    s.spawned.push_back(veh);

    if (g_feat.spIndestructible) { Call(c::b_allowDamage, veh, B(false)); s.spawnedGod.push_back(veh); }
    if (isUav) Call(c::u_createVehicleCrew__OBJECT, veh);
    bool isStatic = ent.cat == kStatic;
    if (g_feat.spInside && !isUav &&
        (!isStatic || Call(c::b_emptyPositions__OBJECT__ARRAY_STRING, veh, S("gunner")).AsNumber() > 0.0f))
        GetIn(veh);

    if (keepVel) {
        Call(c::b_engineOn, veh, B(true));
        Call(c::b_setVelocity__OBJECT__ARRAY, veh, Vec3(oldVel[0], oldVel[1], oldVel[2]));
    } else if (isAir && g_feat.spAirInAir) {
        Call(c::b_engineOn, veh, B(true));
        Call(c::b_setVelocityModelSpace, veh, Vec3(0.0f, ClassIsKind(cls, "Helicopter") ? 25.0f : 60.0f, 0.0f));
    }
    Notify("Spawned %s.", ent.name.c_str());
}

// ---- spawned vehicles list ----

void SpawnedLabelsUnsafe() {
    V& s = Vx();
    Prune(s.spawned);
    GameValue p = Player();
    for (const GameValue& v : s.spawned) {
        char b[160];
        snprintf(b, sizeof b, "%s (%d m)", DisplayName(v).c_str(), static_cast<int>(std::lround(Dist(p, v))));
        g_labels.push_back(b);
    }
}
GameValue SpawnedAt(int i) {
    V& s = Vx();
    if (i < 0 || i >= static_cast<int>(s.spawned.size()) || IsNullObj(s.spawned[i])) { Notify("That vehicle is gone."); return GameValue(); }
    return s.spawned[i];
}
void SpawnedIntoUnsafe() { GameValue v = SpawnedAt(g_arg); if (!v.IsNil()) GetIn(v); }
void SpawnedBringUnsafe() {
    GameValue v = SpawnedAt(g_arg);
    if (v.IsNil()) return;
    if (HasCrew(v)) { Notify("Someone is in it."); return; }
    Call(c::b_setPosASL, v, Call(c::u_AGLToASL, RelPos(8.0f, 0.0f)));
}
void SpawnedDeleteUnsafe() {
    GameValue v = SpawnedAt(g_arg);
    if (v.IsNil()) return;
    RemoveObj(Vx().spawned, v);
    DeleteVeh(v);
    OverlayBackRefresh();
}
void DeleteAllSpawnedUnsafe() {
    V& s = Vx();
    for (const GameValue& v : s.spawned) if (!IsNullObj(v)) DeleteVeh(v);
    s.spawned.clear();
    Notify("Spawned vehicles deleted.");
}

// ---- Paint & Parts (fn_vehicleextras.sqf "customise") ----

void PaintListUnsafe() {
    V& s = Vx();
    s.paintTextures.clear();
    s.listVeh = MyVehicle(true);
    if (IsNullObj(s.listVeh)) { s.listNote = "Get in or look at a vehicle"; return; }
    GameValue srcs = Cfg(Call(c::u_configOf__OBJECT, s.listVeh), "TextureSources");
    int n = static_cast<int>(Call(c::u_count__CONFIG, srcs).AsNumber());
    for (int i = 0; i < n; ++i) {
        GameValue e = Call(c::b_select__CONFIG__SCALAR, srcs, N(static_cast<float>(i)));
        if (!Call(c::u_isClass__CONFIG, e).AsBool()) continue;
        std::string name = CfgText(e, "displayName");
        if (name.empty()) name = Call(c::u_configName__CONFIG, e).AsString();
        GameValue tex = Call(c::u_getArray__CONFIG, Cfg(e, "textures"));
        std::vector<std::string> t;
        for (int k = 0, m = ArrCount(tex); k < m; ++k) t.push_back(ArrAt(tex, k).AsString());
        s.paintTextures.push_back(std::move(t));
        g_labels.push_back(name);
    }
    s.listNote = "No paint options for this vehicle";
}
void PaintUnsafe() {
    V& s = Vx();
    if (IsNullObj(s.listVeh) || g_arg < 0 || g_arg >= static_cast<int>(s.paintTextures.size())) return;
    const auto& t = s.paintTextures[g_arg];
    for (size_t k = 0; k < t.size(); ++k)
        Call(c::b_setObjectTextureGlobal, s.listVeh, MakeArray({N(static_cast<float>(k)), S(t[k].c_str())}));
}
void PartListUnsafe() {
    V& s = Vx();
    s.partSources.clear();
    s.listVeh = MyVehicle(true);
    if (IsNullObj(s.listVeh)) { s.listNote = "Get in or look at a vehicle"; return; }
    GameValue srcs = Cfg(Call(c::u_configOf__OBJECT, s.listVeh), "AnimationSources");
    int n = static_cast<int>(Call(c::u_count__CONFIG, srcs).AsNumber());
    for (int i = 0; i < n; ++i) {
        GameValue e = Call(c::b_select__CONFIG__SCALAR, srcs, N(static_cast<float>(i)));
        if (!Call(c::u_isClass__CONFIG, e).AsBool()) continue;
        std::string name = CfgText(e, "displayName");
        if (name.empty() || _stricmp(CfgText(e, "source").c_str(), "user") != 0) continue;
        s.partSources.push_back(Call(c::u_configName__CONFIG, e).AsString());
        g_labels.push_back(name);
    }
    s.listNote = "No optional parts for this vehicle";
}
void PartUnsafe() {
    V& s = Vx();
    if (IsNullObj(s.listVeh) || g_arg < 0 || g_arg >= static_cast<int>(s.partSources.size())) return;
    GameValue src = S(s.partSources[g_arg].c_str());
    float phase = Call(c::b_animationSourcePhase, s.listVeh, src).AsNumber();
    Call(c::b_animateSource, s.listVeh, MakeArray({src, N(1.0f - std::round(phase)), B(true)}));
}

// ---- Current vehicle ----

void FixUnsafe() {
    GameValue v = MyVehicle();
    if (IsNullObj(v)) return;
    Call(c::b_setDamage, v, N(0.0f));
    Call(c::b_setFuel, v, N(1.0f));
    Call(c::b_setVehicleAmmo, v, N(1.0f));
    Notify("Vehicle fixed.");
}
void BoostUnsafe() {
    GameValue v = MyVehicle();
    if (IsNullObj(v)) return;
    float m[3];
    ToF3(Call(c::u_velocityModelSpace, v), m);
    Call(c::b_setVelocityModelSpace, v, Vec3(m[0], m[1] + 30.0f, m[2]));
}
void UprightUnsafe() {
    GameValue v = MyVehicle();
    if (IsNullObj(v)) return;
    GameValue pos = Call(c::u_getPosATL__OBJECT, v);
    Call(c::b_setVectorUp, v, Call(c::u_surfaceNormal, pos));
    Call(c::b_setPosATL, v, Vec3(ArrF(pos, 0), ArrF(pos, 1), ArrF(pos, 2) + 1.0f));
}
void EngineUnsafe() {
    GameValue v = MyVehicle();
    if (IsNullObj(v)) return;
    Call(c::b_engineOn, v, B(!Call(c::u_isEngineOn, v).AsBool()));
}
void LockToggleUnsafe() {
    GameValue v = MyVehicle();
    if (IsNullObj(v)) return;
    bool lock = Call(c::u_locked, v).AsNumber() != 2.0f;
    Call(c::b_lock__OBJECT__SCALAR, v, N(lock ? 2.0f : 0.0f));
    Notify(lock ? "Doors locked." : "Doors unlocked.");
}
void UnlimitedCargoUnsafe() {
    GameValue v = MyVehicle();
    if (IsNullObj(v)) return;
    Call(c::b_setMaxLoad, v, N(1e7f));
    Notify("Cargo space unlimited.");
}
void EmptyCargoUnsafe() {
    GameValue v = MyVehicle();
    if (IsNullObj(v)) return;
    Call(c::u_clearItemCargoGlobal, v);
    Call(c::u_clearMagazineCargoGlobal, v);
    Call(c::u_clearWeaponCargoGlobal, v);
    Call(c::u_clearBackpackCargoGlobal, v);
    Notify("Cargo emptied.");
}
void UnlockLookingUnsafe() {
    GameValue v = Call(c::n_cursorObject);
    if (!(IsKind(v, "AllVehicles") && !IsKind(v, "CAManBase"))) { Notify("Look at a vehicle."); return; }
    Call(c::b_lock__OBJECT__SCALAR, v, N(0.0f));
    Notify("Unlocked %s.", DisplayName(v).c_str());
}
void AirBrakeUnsafe() {
    GameValue v = Call(c::u_vehicle__OBJECT, Player());
    if (!(IsKind(v, "Helicopter") || IsKind(v, "VTOL_Base_F"))) { Notify("Only in a helicopter or VTOL."); return; }
    Call(c::b_setVelocity__OBJECT__ARRAY, v, Vec3(0, 0, 0));
}

// ---- Saved vehicle / other ----

void SaveUnsafe() {
    GameValue v = MyVehicle();
    if (IsNullObj(v)) return;
    Vx().saved = v;
    Notify("Saved %s.", DisplayName(v).c_str());
}
void BringSavedUnsafe() {
    GameValue v = Vx().saved;
    if (!Alive(v)) { Notify("No saved vehicle (or it was destroyed)."); return; }
    if (HasCrew(v)) { Notify("Someone is in it."); return; }
    Call(c::b_setVelocity__OBJECT__ARRAY, v, Vec3(0, 0, 0));
    Call(c::b_setPosASL, v, Call(c::u_AGLToASL, RelPos(8.0f, 0.0f)));
}
void IntoSavedUnsafe() {
    GameValue v = Vx().saved;
    if (!Alive(v)) { Notify("No saved vehicle (or it was destroyed)."); return; }
    GetIn(v);
}
void EnterNearestUnsafe() {
    GameValue p = Player();
    GameValue nearby = Call(c::u_nearestObjects,
                            MakeArray({p, MakeArray({S("LandVehicle"), S("Air"), S("Ship")}), N(50.0f)}));
    for (int i = 0, n = ArrCount(nearby); i < n; ++i) {
        const GameValue& v = ArrAt(nearby, i);
        if (!Alive(v)) continue;
        GameValue seats = Call(c::u_fullCrew__ARRAY, MakeArray({v, S(""), B(true)}));
        bool free = false;
        for (int k = 0, m = ArrCount(seats); k < m && !free; ++k) free = IsNullObj(ArrAt(ArrAt(seats, k), 0));
        if (!free) continue;
        GetIn(v);
        Vx().lastVehicle = v;
        return;
    }
    Notify("No free vehicle within 50 m.");
}
void IntoLastUnsafe() {
    GameValue v = Vx().lastVehicle;
    if (!Alive(v)) { Notify("No last vehicle."); return; }
    GetIn(v);
}
void DestroyUnsafe() { GameValue v = MyVehicle(); if (!IsNullObj(v)) Call(c::b_setDamage, v, N(1.0f)); }
void DeleteUnsafe() {
    GameValue v = MyVehicle();
    if (IsNullObj(v)) return;
    RemoveObj(Vx().spawned, v);
    DeleteVeh(v);
}

// ---- countermeasures and threats ----

struct Launcher { std::string weapon; GameValue turret; };

std::vector<Launcher> Launchers(const GameValue& veh) {
    std::vector<Launcher> out;
    std::vector<GameValue> turrets{MakeArray({N(-1.0f)})};
    for (const GameValue& t : ToVec(Call(c::u_allTurrets__ARRAY, MakeArray({veh, B(false)})))) turrets.push_back(t);
    GameValue weapons = Cfg(ConfigFile(), "CfgWeapons");
    for (const GameValue& t : turrets) {
        GameValue ws = Call(c::b_weaponsTurret, veh, t);
        for (int i = 0, n = ArrCount(ws); i < n; ++i) {
            const GameValue& w = ArrAt(ws, i);
            if (_stricmp(CfgText(Cfg(weapons, w), "simulation").c_str(), "cmlauncher") == 0) out.push_back({w.AsString(), t});
        }
    }
    return out;
}

void FireLaunchers(const GameValue& veh) {
    for (const Launcher& l : Launchers(veh)) {
        GameValue w = S(l.weapon.c_str());
        bool driverTurret = ArrCount(l.turret) == 1 && ArrF(l.turret, 0) == -1.0f;
        GameValue unit = driverTurret ? Call(c::u_driver, veh) : Call(c::b_turretUnit, veh, l.turret);
        if (Alive(unit)) {
            GameValue st = Call(c::u_weaponState__ARRAY, MakeArray({veh, l.turret, w}));
            GameValue muzzle = ArrAt(st, 1), mode = ArrAt(st, 2);
            if (NonEmpty(muzzle) && NonEmpty(mode)) { Call(c::b_forceWeaponFire, unit, MakeArray({muzzle, mode})); continue; }
        }
        Call(c::b_fire__OBJECT__STRING, veh, w);
    }
}

// Breaks the lock of every missile guiding onto the vehicle (Missiles Always Miss).
int SpoofMissiles(const GameValue& veh) {
    int n = 0;
    std::vector<GameValue> cands;
    for (const Threat& t : Vx().threats) if (t.missile && !IsNullObj(t.src)) cands.push_back(t.src);
    for (const GameValue& m : ToVec(Call(c::u_nearestObjects, MakeArray({veh, MakeArray({S("MissileBase")}), N(4000.0f)}))))
        if (!InList(cands, m)) cands.push_back(m);
    GameValue null = ObjNull();
    for (const GameValue& m : cands) {
        if (!SameObj(Call(c::u_missileTarget, m), veh)) continue;
        Call(c::b_setMissileTarget, m, null);
        ++n;
    }
    return n;
}

void ThreatTick(const GameValue& veh, ULONGLONG now) {
    V& s = Vx();
    if (!g_feat.autoCM && !g_feat.lockWarn) { s.threats.clear(); return; }
    if (now < s.threatNext) return;
    s.threatNext = now + 250;
    if (IsNullObj(veh)) { s.threats.clear(); return; }

    std::vector<Threat> cur;
    GameValue found = Call(c::u_getSensorThreats, veh);   // [[source, "locked"|"marked"|"missile", sensors], ...]
    for (int i = 0, n = ArrCount(found); i < n; ++i) {
        const GameValue& e = ArrAt(found, i);
        std::string type = ArrAt(e, 1).AsString();
        if (type == "locked" || type == "missile") cur.push_back({ArrAt(e, 0), type == "missile"});
    }
    bool freshLock = false, freshMissile = false;
    for (const Threat& t : cur) {
        bool known = false;
        for (const Threat& o : s.threats) if (o.missile == t.missile && SameObj(o.src, t.src)) { known = true; break; }
        if (!known) (t.missile ? freshMissile : freshLock) = true;
    }
    s.threats = cur;

    if (g_feat.lockWarn && (freshLock || freshMissile)) {
        const char* snd = freshMissile ? "\\A3\\Sounds_F\\vehicles\\air\\noises\\alarm_locked_by_missile_4.wss"
                                       : "\\A3\\Sounds_F\\vehicles\\air\\noises\\alarm_locked_by_missile_1.wss";
        Call(c::u_playSoundUI, MakeArray({S(snd), N(1.0f), N(1.0f), B(true)}));
        Notify(freshMissile ? "MISSILE LAUNCHED at you." : "Locked on by an enemy.");
    }
    if (g_feat.autoCM && freshMissile && now >= s.cmBusyUntil) {
        s.cmBusyUntil = now + 1500;
        s.cmVeh = veh;
        s.cmBursts = 4;
        s.cmNext = now;
        if (g_feat.cmSpoof) s.spoofAt = now + 300;   // just after the flares go out
        Notify("Missile inbound: countermeasures out.");
    }
}

void CmTick(ULONGLONG now) {
    V& s = Vx();
    if (s.cmBursts > 0 && now >= s.cmNext) {
        if (Alive(s.cmVeh)) FireLaunchers(s.cmVeh);
        s.cmNext = now + 350;
        if (--s.cmBursts == 0) s.cmVeh = GameValue();
    }
    if (s.spoofAt && now >= s.spoofAt) {
        s.spoofAt = 0;
        GameValue veh = Parent(Player());
        if (!IsNullObj(veh)) SpoofMissiles(veh);
    }
}

// ---- per frame ----

void MarkerTick(ULONGLONG now) {
    V& s = Vx();
    if (!g_feat.vehMarkers) {
        if (s.prevMarkers) { for (const std::string& m : s.markers) Call(c::u_deleteMarkerLocal, S(m.c_str())); s.markers.clear(); }
        s.prevMarkers = false;
        return;
    }
    if (s.prevMarkers && now < s.markerNext) return;
    s.prevMarkers = true;
    s.markerNext = now + 2000;
    for (const std::string& m : s.markers) Call(c::u_deleteMarkerLocal, S(m.c_str()));
    s.markers.clear();
    for (size_t i = 0; i < s.spawned.size(); ++i) {
        const GameValue& v = s.spawned[i];
        if (!Alive(v)) continue;
        char name[32];
        snprintf(name, sizeof name, "HMN_veh_%d", static_cast<int>(i));
        GameValue m = Call(c::u_createMarkerLocal, MakeArray({S(name), Call(c::u_getPosATL__OBJECT, v)}));
        Call(c::b_setMarkerTypeLocal, m, S("mil_triangle"));
        Call(c::b_setMarkerColorLocal, m, S("ColorPink"));
        Call(c::b_setMarkerDirLocal, m, Call(c::u_getDir__OBJECT, v));
        Call(c::b_setMarkerTextLocal, m, S(DisplayName(v).c_str()));
        s.markers.push_back(name);
    }
}

void TickUnsafe() {
    V& s = Vx();
    GameValue p = Player();
    if (p.IsNil()) return;
    ULONGLONG now = Now();
    GameValue veh = Parent(p);
    bool inVeh = !IsNullObj(veh);
    if (inVeh && now >= s.trackNext) { s.trackNext = now + 1000; s.lastVehicle = veh; }

    // Alive inside a destroyed vehicle (damage was blocked when it blew up, or a mod spared
    // the crew): get out instead of sitting in the wreck.
    if (inVeh && !Alive(veh) && Alive(p) && now >= s.wreckNext) {
        s.wreckNext = now + 500;
        Call(c::u_moveOut__OBJECT, p);
        Notify("Your vehicle was destroyed: you're out.");
    }

    // Indestructible: the vehicle you're in, re-asserted every second (mods can reset it).
    if (g_feat.vehGod) {
        if (inVeh && (now >= s.godNext || !InList(s.godVehicles, veh))) {
            s.godNext = now + 1000;
            Call(c::b_allowDamage, veh, B(false));
            if (!InList(s.godVehicles, veh)) s.godVehicles.push_back(veh);
        }
    } else if (s.prevGod) {
        for (const GameValue& v : s.godVehicles) if (!IsNullObj(v)) Call(c::b_allowDamage, v, B(true));
        s.godVehicles.clear();
    }
    s.prevGod = g_feat.vehGod;

    // Invisibility (Hamon: CBA setHidden).
    if (g_feat.vehInvisible) {
        if (inVeh && (now >= s.hideNext || !InList(s.hiddenVehicles, veh))) {   // re-asserted every second
            s.hideNext = now + 1000;
            if (!Call(c::u_isObjectHidden__OBJECT, veh).AsBool()) Call(c::b_hideObjectGlobal, veh, B(true));
            if (!InList(s.hiddenVehicles, veh)) s.hiddenVehicles.push_back(veh);
        }
    } else if (s.prevHidden) {
        for (const GameValue& v : s.hiddenVehicles) if (!IsNullObj(v)) Call(c::b_hideObjectGlobal, v, B(false));
        s.hiddenVehicles.clear();
    }
    s.prevHidden = g_feat.vehInvisible;

    // Spawned-indestructible vehicles stay that way (other mods can reset allowDamage).
    if (now >= s.spawnGodNext) {
        s.spawnGodNext = now + 2000;
        Prune(s.spawnedGod);
        for (const GameValue& v : s.spawnedGod) if (Alive(v)) Call(c::b_allowDamage, v, B(false));
    }

    if (inVeh) {
        if (g_feat.vehFuel && now >= s.fuelNext) {
            s.fuelNext = now + 2000;
            if (Call(c::u_fuel, veh).AsNumber() < 0.99f) Call(c::b_setFuel, veh, N(1.0f));
        }
        if (g_feat.autoRepair && now >= s.repairNext) {
            s.repairNext = now + 1000;
            bool hurt = Call(c::u_damage__OBJECT, veh).AsNumber() > 0.0f;
            if (!hurt) {
                GameValue hp = ArrAt(Call(c::u_getAllHitPointsDamage, veh), 2);
                for (int i = 0, n = ArrCount(hp); i < n && !hurt; ++i) hurt = ArrF(hp, i) > 0.0f;
            }
            if (hurt) Call(c::b_setDamage, veh, N(0.0f));
        }
        if (g_feat.ammoRegen && now >= s.ammoNext) {
            s.ammoNext = now + 3000;
            Call(c::b_setVehicleAmmo, veh, N(1.0f));
        }
        // Super Drive: hold forward to accelerate past the top speed (land vehicles you drive).
        if (g_feat.superDrive && SameObj(Call(c::u_driver, veh), p) && IsKind(veh, "LandVehicle") &&
            (Call(c::u_inputAction, S("CarForward")).AsNumber() > 0.0f ||
             Call(c::u_inputAction, S("CarFastForward")).AsNumber() > 0.0f)) {
            float m[3];
            ToF3(Call(c::u_velocityModelSpace, veh), m);
            float dt = Call(c::n_diag_deltaTime).AsNumber();
            Call(c::b_setVelocityModelSpace, veh, Vec3(m[0], m[1] + g_feat.superDriveAccel * dt, m[2]));
        }
        // Instant Reload: every weapon on your seat's turret has no delay between shots.
        if (g_feat.instantReload) {
            GameValue turret = Call(c::b_unitTurret, veh, p);
            GameValue ws = Call(c::b_weaponsTurret, veh, turret);
            for (int i = 0, n = ArrCount(ws); i < n; ++i)
                Call(c::b_setWeaponReloadingTime, veh, MakeArray({p, ArrAt(ws, i), N(0.0f)}));
        }
        // Never Flip: slow land vehicle on its side or roof -> back on its wheels.
        if (g_feat.neverFlip && now >= s.flipNext) {
            s.flipNext = now + 500;
            if (IsKind(veh, "LandVehicle") && ArrF(Call(c::u_vectorUp, veh), 2) <= 0.35f &&
                Call(c::u_speed, veh).AsNumber() <= 15.0f) {
                GameValue pos = Call(c::u_getPosATL__OBJECT, veh);
                Call(c::b_setPosATL, veh, Vec3(ArrF(pos, 0), ArrF(pos, 1), ArrF(pos, 2) + 0.6f));
                Call(c::b_setVectorUp, veh, Call(c::u_surfaceNormal, Call(c::u_getPos__OBJECT, veh)));
            }
        }
    }

    ThreatTick(veh, now);
    CmTick(now);
    MarkerTick(now);
}

void Run(void (*fn)(), const char* what, int arg = 0) { g_arg = arg; FeaturesRun(fn, what); }

std::vector<std::string> Labels(void (*fn)(), const char* what) {
    g_labels.clear();
    FeaturesRun(fn, what);
    std::vector<std::string> out;
    out.swap(g_labels);
    return out;
}

}  // namespace

const std::vector<VehEntry>& VehCatalog() {
    V& s = Vx();
    if (!s.catalogBuilt) {
        s.catalogBuilt = FeaturesRun(BuildCatalogUnsafe, "Vehicle catalog");
        if (!s.catalogBuilt) s.catalog.clear();
    }
    return s.catalog;
}
void VehSpawn(int i) { Run(SpawnUnsafe, "Spawn vehicle", i); }

std::vector<std::string> VehSpawnedLabels() { return Labels(SpawnedLabelsUnsafe, "Spawned vehicles"); }
void VehSpawnedInto(int i)   { Run(SpawnedIntoUnsafe, "Spawned: Teleport Into", i); }
void VehSpawnedBring(int i)  { Run(SpawnedBringUnsafe, "Spawned: Bring", i); }
void VehSpawnedDelete(int i) { Run(SpawnedDeleteUnsafe, "Spawned: Delete", i); }
void VehDeleteAllSpawned()   { Run(DeleteAllSpawnedUnsafe, "Delete All Spawned"); }

std::vector<std::string> VehPaintOptions() { return Labels(PaintListUnsafe, "Paint list"); }
void VehPaint(int i) { Run(PaintUnsafe, "Paint", i); }
std::vector<std::string> VehPartOptions() { return Labels(PartListUnsafe, "Parts list"); }
void VehPart(int i) { Run(PartUnsafe, "Part", i); }
const char* VehListNote() { return Vx().listNote; }

void VehFix()            { Run(FixUnsafe, "Fix Vehicle"); }
void VehBoost()          { Run(BoostUnsafe, "Boost"); }
void VehUpright()        { Run(UprightUnsafe, "Turn Upright"); }
void VehEngine()         { Run(EngineUnsafe, "Engine"); }
void VehLockToggle()     { Run(LockToggleUnsafe, "Lock/Unlock"); }
void VehUnlimitedCargo() { Run(UnlimitedCargoUnsafe, "Unlimited Cargo"); }
void VehEmptyCargo()     { Run(EmptyCargoUnsafe, "Empty Cargo"); }
void VehUnlockLooking()  { Run(UnlockLookingUnsafe, "Unlock Looking At"); }
void VehAirBrake()       { Run(AirBrakeUnsafe, "Air Brake"); }
void VehSave()           { Run(SaveUnsafe, "Save Vehicle"); }
void VehBringSaved()     { Run(BringSavedUnsafe, "Bring Saved"); }
void VehIntoSaved()      { Run(IntoSavedUnsafe, "Into Saved"); }
void VehEnterNearest()   { Run(EnterNearestUnsafe, "Enter Nearest"); }
void VehIntoLast()       { Run(IntoLastUnsafe, "Into Last"); }
void VehDestroy()        { Run(DestroyUnsafe, "Destroy"); }
void VehDelete()         { Run(DeleteUnsafe, "Delete Vehicle"); }

void VehicleTick() { FeaturesRun(TickUnsafe, "Vehicle tick"); }

}  // namespace hamon
