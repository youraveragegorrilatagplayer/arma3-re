#include "self_more.hpp"

#include <windows.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "sqf_abi.hpp"
#include "engine_util.hpp"
#include "features.hpp"
#include "overlay.hpp"   // Notify, OverlayClose
#include "log.hpp"

namespace hamon {
namespace {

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
namespace rva = sqf::rva;
namespace eu = hamon::eu;

// ---- state (heap, never freed: no engine calls from static destructors at unload) ----

struct St {
    std::vector<GameValue> bodyguards, squadGodUnits, spottedBy;
    bool prevBgGod = false, prevSquadGod = false;
    ULONGLONG bgGodNext = 0, squadGodNext = 0, squadAmmoNext = 0;

    GameValue possessed;
    bool possessing = false;

    struct Ping { std::string name; ULONGLONG until; };
    std::vector<Ping> pings;
    int pingSeq = 0;

    GameValue lifeUnit, lifeLoadout, deathLoadout, lastVehicle;
    float lifePos[3] = {0, 0, 0};
    bool lifeDead = false, prevDeathMarker = false;
    ULONGLONG lifeNext = 0, restoreAt = 0;

    std::string lastMuzzle;
    float lastAmmo = -1.0f;
    ULONGLONG quietUntil = 0, quietNext = 0, spottedNext = 0;

    bool noGWas = false, noGShakeOff = false;

    bool prevNvg = false, prevPerfect = false, nvSaved = false, nvOrigSaved = false;
    int prevColour = 0;
    std::string savedHmd;
    GameValue nvSavedNoise, nvSavedFog, nvSavedAds, nvOrigColorize, nvOrigWeight;
};
St& Sx() { static St* s = new St(); return *s; }

int g_presetSlot = 0;

// ---- small helpers ----

ULONGLONG Now() { return GetTickCount64(); }
float Rand(float m) { return static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX) * m; }
GameValue Player() { return Call(c::n_player); }
bool Alive(const GameValue& u) { return u.data && Call(c::u_alive__OBJECT, u).AsBool(); }
bool IsNullObj(const GameValue& o) { return !o.data || Call(c::u_isNull__OBJECT, o).AsBool(); }
bool SameObj(const GameValue& a, const GameValue& b) { void* x = sqf::Entity(a); return x && x == sqf::Entity(b); }
bool IsKind(const GameValue& o, const char* k) { return Call(c::b_isKindOf__OBJECT__STRING, o, S(k)).AsBool(); }
bool IsPlayerUnit(const GameValue& u) { return Call(c::u_isPlayer__OBJECT, u).AsBool(); }
bool NonEmpty(const GameValue& s) { return s.AsString()[0] != 0; }
GameValue GroupOf(const GameValue& u) { return Call(c::u_group, u); }
GameValue SideOfGroup(const GameValue& g) { return Call(c::u_side__GROUP, g); }
bool SameGroup(const GameValue& a, const GameValue& b) { return Call(c::b_eqeq__GROUP__GROUP, a, b).AsBool(); }
bool SameSide(const GameValue& a, const GameValue& b) { return Call(c::b_eqeq__SIDE__SIDE, a, b).AsBool(); }
bool OnFoot(const GameValue& u) { return IsNullObj(Call(c::u_objectParent, u)); }
float Dist(const GameValue& a, const GameValue& b) { return Call(c::b_distance__ARRAY_OBJECT__ARRAY_OBJECT, a, b).AsNumber(); }
std::string NameOf(const GameValue& u) { return Call(c::u_name__OBJECT, u).AsString(); }
GameValue RelPos(float d, float dir) { return Call(c::b_getRelPos__OBJECT__ARRAY, Player(), MakeArray({N(d), N(dir)})); }
GameValue GetVarObj(const GameValue& u, const char* n, const GameValue& def) {
    return Call(c::b_getVariable__OBJECT__ARRAY, u, MakeArray({S(n), def}));
}
void SetVarObj(const GameValue& u, const char* n, const GameValue& v, bool pub) {
    Call(c::b_setVariable__OBJECT__ARRAY, u, pub ? MakeArray({S(n), v, B(true)}) : MakeArray({S(n), v}));
}
GameValue Mission() { return Call(c::n_missionNamespace); }
GameValue GetVarNs(const GameValue& ns, const char* n) { return Call(c::b_getVariable__NAMESPACE__STRING, ns, S(n)); }
void SetVarNs(const GameValue& ns, const char* n, const GameValue& v) {
    Call(c::b_setVariable__NAMESPACE__ARRAY, ns, MakeArray({S(n), v}));
}
bool HasACE() { return !GetVarNs(Mission(), "ace_medical_treatment_fnc_fullHealLocal").IsNil(); }
void Heal(const GameValue& u) { eu::HealUnit(u); }                     // + ACE full heal when loaded
void AllowDamage(const GameValue& u, bool allow) { eu::SetDamageAllowed(u, allow); }   // engine + ACE switch
void TeleportNearMe(const GameValue& u, float d) {
    Call(c::b_setPosASL, u, Call(c::u_AGLToASL, RelPos(d, Rand(360.0f))));
}
std::vector<GameValue> ToVec(const GameValue& a) {
    std::vector<GameValue> v;
    for (int i = 0, n = ArrCount(a); i < n; ++i) v.push_back(ArrAt(a, i));
    return v;
}

// HMN_fnc_isEnemy: alive, not captive, and the player's side dislikes theirs.
bool IsEnemy(const GameValue& u) {
    if (!Alive(u) || Call(c::u_captive, u).AsBool()) return false;
    GameValue mine = SideOfGroup(GroupOf(Player()));
    return Call(c::b_getFriend, mine, SideOfGroup(GroupOf(u))).AsNumber() < 0.6f;
}

// HMN_fnc_squadAI: living AI in your group.
std::vector<GameValue> SquadAI() {
    std::vector<GameValue> out;
    GameValue units = Call(c::u_units__GROUP, GroupOf(Player()));
    for (int i = 0, n = ArrCount(units); i < n; ++i) {
        const GameValue& u = ArrAt(units, i);
        if (Alive(u) && !IsPlayerUnit(u)) out.push_back(u);
    }
    return out;
}

// HMN_fnc_enemyGroups: enemy groups within a radius of you (or your vehicle).
std::vector<GameValue> EnemyGroups(float r) {
    std::vector<GameValue> out;
    GameValue me = Call(c::u_vehicle, Player());
    GameValue types = MakeArray({S("CAManBase"), S("LandVehicle"), S("Air"), S("Ship"), S("StaticWeapon")});
    GameValue ents = Call(c::b_nearEntities__OBJECT__ARRAY, me, MakeArray({types, N(r)}));
    for (int i = 0, n = ArrCount(ents); i < n; ++i) {
        GameValue cmdr = Call(c::u_effectiveCommander, ArrAt(ents, i));
        if (!IsEnemy(cmdr)) continue;
        GameValue g = GroupOf(cmdr);
        bool dup = false;
        for (const GameValue& o : out) if (SameGroup(o, g)) { dup = true; break; }
        if (!dup) out.push_back(g);
    }
    return out;
}

GameValue SpawnCrateAt(const char* cls) {
    return Call(rva::u_createVehicle, MakeArray({S(cls), RelPos(3.0f, 0.0f), MakeArray({}), N(0.0f), S("NONE")}));
}
GameValue EmptyCrate(const char* cls) {
    GameValue box = SpawnCrateAt(cls);
    if (IsNullObj(box)) return box;
    Call(c::u_clearItemCargoGlobal, box);
    Call(c::u_clearMagazineCargoGlobal, box);
    Call(c::u_clearWeaponCargoGlobal, box);
    Call(c::u_clearBackpackCargoGlobal, box);
    return box;
}

// HMN_fnc_myVehicle: the one you're in, your last one, or the one you're looking at.
GameValue MyVehicle() {
    St& s = Sx();
    GameValue p = Player();
    GameValue v = Call(c::u_objectParent, p);
    if (!IsNullObj(v)) { s.lastVehicle = v; return v; }
    if (Alive(s.lastVehicle)) return s.lastVehicle;
    GameValue look = Call(c::n_cursorObject);
    if (IsKind(look, "AllVehicles") && !IsKind(look, "Man") && Dist(p, look) < 50.0f) return look;
    Notify("No vehicle: get in one, or look at one.");
    return GameValue();
}

void ArsenalCrateUnsafe();   // Arsenal section, below

// ---- Weapons: Fill All Ammo ----

void FillAllAmmoUnsafe() {
    GameValue p = Player();
    if (!Alive(p)) return;
    for (uintptr_t getter : {c::u_primaryWeapon, c::u_handgunWeapon, c::u_secondaryWeapon}) {
        GameValue w = Call(getter, p);
        if (!NonEmpty(w)) continue;
        GameValue cfg = Call(c::b_gtgt__CONFIG__STRING,
                             Call(c::b_gtgt__CONFIG__STRING,
                                  Call(c::b_gtgt__CONFIG__STRING, Call(c::n_configFile), S("CfgWeapons")), w),
                             S("magazines"));
        GameValue mags = Call(c::u_getArray, cfg);
        if (ArrCount(mags) > 0) Call(c::b_addMagazines, p, MakeArray({ArrAt(mags, 0), N(3.0f)}));
        Call(c::b_setAmmo, p, MakeArray({w, N(1000000.0f)}));
    }
    Notify("Ammo refilled.");
}

// ---- Bodyguards ----

void BgSpawnUnsafe() {
    St& s = Sx();
    GameValue p = Player();
    if (!Alive(p)) return;
    int n = static_cast<int>(std::lround(g_feat.bgCount));
    if (n < 1) n = 1;
    if (n > 8) n = 8;
    GameValue type = Call(c::u_typeOf__CONTROL_DISPLAY_OBJECT, p);
    GameValue lo = Call(c::u_getUnitLoadout__ARRAY_OBJECT, p);
    GameValue grp = GroupOf(p);
    int spawned = 0;
    for (int i = 0; i < n; ++i) {
        GameValue u = Call(c::b_createUnit__GROUP__ARRAY, grp,
                           MakeArray({type, RelPos(4.0f, Rand(360.0f)), MakeArray({}), N(2.0f), S("FORM")}));
        if (IsNullObj(u)) continue;
        Call(c::b_setUnitLoadout__OBJECT__ARRAY, u, lo);
        if (g_feat.bgGod) AllowDamage(u, false);
        s.bodyguards.push_back(u);
        ++spawned;
    }
    Notify("Spawned %d bodyguards.", spawned);
}

void BgTeleportUnsafe() {
    for (const GameValue& u : Sx().bodyguards)
        if (Alive(u) && OnFoot(u)) TeleportNearMe(u, 3.0f);
}

void BgDeleteUnsafe() {
    St& s = Sx();
    for (const GameValue& u : s.bodyguards)
        if (!IsNullObj(u)) Call(c::u_deleteVehicle__OBJECT, u);
    s.bodyguards.clear();
}

// ---- Squad ----

void RecruitCrosshairUnsafe() {
    GameValue t = Call(c::n_cursorTarget);
    if (!(Alive(t) && IsKind(t, "CAManBase") && !IsPlayerUnit(t))) { Notify("Look at an AI soldier."); return; }
    Call(c::b_join__ARRAY__GROUP_OBJECT, MakeArray({t}), Player());
    Notify("%s joined your group.", NameOf(t).c_str());
}

void RecruitNearestUnsafe() {
    GameValue p = Player();
    GameValue myGroup = GroupOf(p);
    GameValue civ = Call(c::n_civilian);
    GameValue nearby = Call(c::b_nearEntities__OBJECT__ARRAY, p, MakeArray({S("CAManBase"), N(200.0f)}));
    GameValue best;
    float bestD = 1e9f;
    for (int i = 0, n = ArrCount(nearby); i < n; ++i) {
        const GameValue& u = ArrAt(nearby, i);
        if (!Alive(u) || IsPlayerUnit(u) || SameGroup(GroupOf(u), myGroup) || IsEnemy(u)) continue;
        if (SameSide(SideOfGroup(GroupOf(u)), civ)) continue;
        float d = Dist(p, u);
        if (d < bestD) { bestD = d; best = u; }
    }
    if (best.IsNil()) { Notify("No friendly AI within 200 m."); return; }
    Call(c::b_join__ARRAY__GROUP_OBJECT, MakeArray({best}), p);
    Notify("%s joined your group.", NameOf(best).c_str());
}

void DismissCrosshairUnsafe() {
    GameValue t = Call(c::n_cursorTarget);
    bool inSquad = false;
    for (const GameValue& u : SquadAI()) if (SameObj(u, t)) { inSquad = true; break; }
    if (!inSquad) { Notify("Look at an AI in your group."); return; }
    Call(c::b_join__ARRAY__GROUP_OBJECT, MakeArray({t}), Call(c::n_grpNull));
}

void DismissAllUnsafe() {
    std::vector<GameValue> ai = SquadAI();
    if (ai.empty()) { Notify("No AI in your group."); return; }
    GameValue grp = Call(c::u_createGroup, MakeArray({SideOfGroup(GroupOf(Player())), B(true)}));
    Call(c::b_join__ARRAY__GROUP_OBJECT, MakeArrayV(ai), grp);
    Notify("Dismissed %d AI.", static_cast<int>(ai.size()));
}

void SquadSpawnUnsafe() {
    static const char* kClass[] = {"%s_Soldier_F", "%s_medic_F", "%s_Soldier_LAT_F", "%s_Soldier_AR_F", "%s_Soldier_AA_F"};
    static const char* kName[]  = {"Rifleman", "Medic", "Anti-Tank", "Machine Gunner", "Anti-Air"};
    int r = g_feat.squadRole;
    if (r < 0 || r > 4) r = 0;
    GameValue p = Player();
    GameValue side = SideOfGroup(GroupOf(p));
    const char* letter = SameSide(side, Call(c::n_west)) ? "B" : (SameSide(side, Call(c::n_east)) ? "O" : "I");
    char cls[64];
    snprintf(cls, sizeof cls, kClass[r], letter);
    GameValue u = Call(c::b_createUnit__GROUP__ARRAY, GroupOf(p),
                       MakeArray({S(cls), RelPos(4.0f, Rand(360.0f)), MakeArray({}), N(2.0f), S("FORM")}));
    if (IsNullObj(u)) { Notify("Couldn't spawn that soldier."); return; }
    Notify("Spawned %s.", kName[r]);
}

void SquadHealUnsafe() {
    for (const GameValue& u : SquadAI()) Heal(u);
    Notify("Squad healed.");
}

void SquadBringUnsafe() {
    for (const GameValue& u : SquadAI())
        if (OnFoot(u)) TeleportNearMe(u, 3.0f + Rand(4.0f));
}

void UnpossessCore() {
    St& s = Sx();
    Call(c::b_remoteControl, Call(c::n_objNull), s.possessed);
    Call(c::b_switchCamera, Player(), S("INTERNAL"));
    s.possessed = GameValue();
    s.possessing = false;
}

void PossessUnsafe() {
    St& s = Sx();
    GameValue t = Call(c::n_cursorTarget);
    if (!IsKind(t, "CAManBase")) t = Call(c::u_effectiveCommander, t);
    if (!(Alive(t) && IsKind(t, "CAManBase") && !IsPlayerUnit(t))) {
        Notify("Look at an AI soldier, or a vehicle with AI in it.");
        return;
    }
    OverlayClose();
    if (s.possessing) UnpossessCore();
    s.possessed = t;
    s.possessing = true;
    Call(c::b_remoteControl, Player(), t);
    Call(c::b_switchCamera, t, S("INTERNAL"));
    Notify("Controlling %s.", NameOf(t).c_str());
}

void PossessReturnUnsafe() {
    if (!Sx().possessing) { Notify("You're not controlling anyone."); return; }
    OverlayClose();
    UnpossessCore();
    Notify("Back in your own body.");
}

// ---- Team ----

void TeamPingUnsafe() {
    St& s = Sx();
    GameValue p = Player();
    GameValue pos = Call(c::u_screenToWorld, MakeArray({N(0.5f), N(0.5f)}));
    int d = static_cast<int>(std::lround(Call(c::b_distance2D, p, pos).AsNumber()));
    float dir = std::fmod(std::fmod(Call(c::b_getDir, p, pos).AsNumber(), 360.0f) + 360.0f, 360.0f);
    static const char* kCompass[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    int ci = static_cast<int>(std::lround(dir / 45.0f)) % 8;
    std::string grid = Call(c::u_mapGridPosition, pos).AsString();
    std::string me = NameOf(p);

    char name[48];
    snprintf(name, sizeof name, "HMN_ping_%d", ++s.pingSeq);
    GameValue m = Call(c::u_createMarker, MakeArray({S(name), pos}));
    Call(c::b_setMarkerType, m, S("hd_warning"));
    Call(c::b_setMarkerColor, m, S("ColorRed"));
    char text[96];
    snprintf(text, sizeof text, "%s: contact", me.c_str());
    Call(c::b_setMarkerText, m, S(text));
    s.pings.push_back({name, Now() + 60000});

    char chat[160];
    snprintf(chat, sizeof chat, "Contact, %d m %s of me, grid %s.", d, kCompass[ci], grid.c_str());
    Call(c::b_sideChat, p, S(chat));
}

void TeamClearPingsUnsafe() {
    St& s = Sx();
    for (const St::Ping& pg : s.pings) Call(c::u_deleteMarker, S(pg.name.c_str()));
    s.pings.clear();
}

void TeamReviveAllUnsafe() {
    std::vector<GameValue> units;
    GameValue all = Call(c::n_allPlayers);
    for (int i = 0, n = ArrCount(all); i < n; ++i) {
        const GameValue& u = ArrAt(all, i);
        if (Alive(u) && !IsKind(u, "HeadlessClient_F")) units.push_back(u);
    }
    for (const GameValue& u : SquadAI()) {
        bool dup = false;
        for (const GameValue& o : units) if (SameObj(o, u)) { dup = true; break; }
        if (!dup) units.push_back(u);
    }
    bool ace = HasACE();
    for (const GameValue& u : units) {
        Heal(u);
        if (!ace) {
            SetVarObj(u, "incapacitated", B(false), true);
            Call(c::b_setUnconscious, u, B(false));
        }
    }
    Notify("Revived and healed %d.", static_cast<int>(units.size()));
}

// ---- Loot & Loadout (fn_loot.sqf) ----

void AddCargoFrom(const GameValue& box, const GameValue& from) {
    GameValue w = Call(c::u_weaponsItemsCargo, from);
    for (int i = 0, n = ArrCount(w); i < n; ++i)
        Call(c::b_addWeaponWithAttachmentsCargoGlobal, box, MakeArray({ArrAt(w, i), N(1.0f)}));
    GameValue m = Call(c::u_magazinesAmmoCargo, from);
    for (int i = 0, n = ArrCount(m); i < n; ++i) {
        const GameValue& e = ArrAt(m, i);
        Call(c::b_addMagazineAmmoCargo, box, MakeArray({ArrAt(e, 0), N(1.0f), ArrAt(e, 1)}));
    }
    GameValue it = Call(c::u_itemCargo, from);
    for (int i = 0, n = ArrCount(it); i < n; ++i)
        Call(c::b_addItemCargoGlobal, box, MakeArray({ArrAt(it, i), N(1.0f)}));
    GameValue bp = Call(c::u_backpackCargo, from);
    for (int i = 0, n = ArrCount(bp); i < n; ++i)
        Call(c::b_addBackpackCargoGlobal, box, MakeArray({ArrAt(bp, i), N(1.0f)}));
}

int LootInto(const GameValue& box) {
    if (IsNullObj(box)) return 0;
    GameValue p = Player();
    float r = g_feat.lootRadius;
    bool clothing = g_feat.lootClothing;
    std::vector<GameValue> bodies;

    GameValue dead = Call(c::n_allDeadMen);
    for (int i = 0, n = ArrCount(dead); i < n; ++i) {
        const GameValue& d = ArrAt(dead, i);
        if (Dist(p, d) <= r && !GetVarObj(d, "HMN_looted", B(false)).AsBool()) bodies.push_back(d);
    }
    // Downed enemies and civilians (ACE and Antistasi make downed units captive, so check sides).
    GameValue civ = Call(c::n_civilian);
    GameValue mySide = SideOfGroup(GroupOf(p));
    GameValue nearby = Call(c::b_nearEntities__OBJECT__ARRAY, p, MakeArray({S("CAManBase"), N(r)}));
    for (int i = 0, n = ArrCount(nearby); i < n; ++i) {
        const GameValue& u = ArrAt(nearby, i);
        if (!Alive(u) || IsPlayerUnit(u)) continue;
        bool down = std::strcmp(Call(c::u_lifeState, u).AsString(), "INCAPACITATED") == 0
                 || GetVarObj(u, "ACE_isUnconscious", B(false)).AsBool()
                 || GetVarObj(u, "incapacitated", B(false)).AsBool();
        if (!down) continue;
        GameValue side = SideOfGroup(GroupOf(u));
        if (!SameSide(side, civ) && Call(c::b_getFriend, mySide, side).AsNumber() >= 0.6f) continue;
        bodies.push_back(u);
    }

    int count = 0;
    for (const GameValue& body : bodies) {
        GameValue wi = Call(c::u_weaponsItems, body);
        for (int i = 0, n = ArrCount(wi); i < n; ++i)
            Call(c::b_addWeaponWithAttachmentsCargoGlobal, box, MakeArray({ArrAt(wi, i), N(1.0f)}));
        GameValue ma = Call(c::u_magazinesAmmo, body);
        for (int i = 0, n = ArrCount(ma); i < n; ++i) {
            const GameValue& e = ArrAt(ma, i);
            Call(c::b_addMagazineAmmoCargo, box, MakeArray({ArrAt(e, 0), N(1.0f), ArrAt(e, 1)}));
        }
        for (uintptr_t getter : {c::u_items, c::u_assignedItems}) {
            GameValue a = Call(getter, body);
            for (int i = 0, n = ArrCount(a); i < n; ++i)
                if (NonEmpty(ArrAt(a, i))) Call(c::b_addItemCargoGlobal, box, MakeArray({ArrAt(a, i), N(1.0f)}));
        }

        GameValue uni = Call(c::u_uniform, body), vest = Call(c::u_vest, body), hat = Call(c::u_headgear, body);
        GameValue gog = Call(c::u_goggles, body), pack = Call(c::u_backpack, body);
        GameValue keepU = MakeArray({}), keepV = MakeArray({}), keepB = MakeArray({}), keepH = S(""), keepG = S("");
        if (clothing) {
            for (const GameValue* x : {&uni, &vest, &hat, &gog})
                if (NonEmpty(*x)) Call(c::b_addItemCargoGlobal, box, MakeArray({*x, N(1.0f)}));
            if (NonEmpty(pack)) Call(c::b_addBackpackCargoGlobal, box, MakeArray({pack, N(1.0f)}));
        } else {   // leave the clothes on, emptied
            if (NonEmpty(uni))  keepU = MakeArray({uni, MakeArray({})});
            if (NonEmpty(vest)) keepV = MakeArray({vest, MakeArray({})});
            if (NonEmpty(pack)) keepB = MakeArray({pack, MakeArray({})});
            keepH = hat;
            keepG = gog;
        }
        GameValue keep = MakeArray({MakeArray({}), MakeArray({}), MakeArray({}), keepU, keepV, keepB, keepH, keepG,
                                    MakeArray({}), MakeArray({S(""), S(""), S(""), S(""), S(""), S("")})});
        Call(c::b_setUnitLoadout__OBJECT__ARRAY, body, keep);
        SetVarObj(body, "HMN_looted", B(true), true);
        ++count;
    }

    GameValue holders = MakeArray({S("WeaponHolder"), S("GroundWeaponHolder"), S("WeaponHolderSimulated")});
    std::vector<GameValue> piles = ToVec(Call(c::u_nearestObjects, MakeArray({p, holders, N(r)})));
    for (const GameValue& pile : piles) {
        AddCargoFrom(box, pile);
        GameValue cs = Call(c::u_everyContainer, pile);
        for (int i = 0, n = ArrCount(cs); i < n; ++i) AddCargoFrom(box, ArrAt(ArrAt(cs, i), 1));
        Call(c::u_deleteVehicle__OBJECT, pile);
        ++count;
    }
    return count;
}

void LootBackpackUnsafe() {
    GameValue p = Player();
    if (!NonEmpty(Call(c::u_backpack, p))) Call(c::b_addBackpack, p, S("B_Carryall_khk"));
    Notify("Looted %d bodies and piles into your backpack.", LootInto(Call(c::u_backpackContainer, p)));
}

void LootVehicleUnsafe() {
    GameValue v = MyVehicle();
    if (IsNullObj(v)) return;
    Notify("Looted %d bodies and piles into the vehicle.", LootInto(v));
}

void LootCrateUnsafe() {
    Notify("Looted %d bodies and piles into a crate.", LootInto(EmptyCrate("B_supplyCrate_F")));
}

GameValue Presets() {
    GameValue e = MakeArray({});
    GameValue def = MakeArray({e, e, e, e, e});
    return Call(c::b_getVariable__NAMESPACE__ARRAY, Call(c::n_profileNamespace), MakeArray({S("HMN_loadoutPresets"), def}));
}

void PresetLoadUnsafe() {
    GameValue ps = Presets();
    const GameValue& lo = ArrAt(ps, g_presetSlot);
    if (ArrCount(lo) == 0) { Notify("Preset %d is empty.", g_presetSlot + 1); return; }
    Call(c::b_setUnitLoadout__OBJECT__ARRAY, Player(), lo);
    Notify("Loaded preset %d.", g_presetSlot + 1);
}

void PresetSaveUnsafe() {
    GameValue ps = Presets();
    std::vector<GameValue> v;
    for (int i = 0; i < 5; ++i) {
        if (i == g_presetSlot) v.push_back(Call(c::u_getUnitLoadout__ARRAY_OBJECT, Player()));
        else if (i < ArrCount(ps)) v.push_back(ArrAt(ps, i));
        else v.push_back(MakeArray({}));
    }
    GameValue prof = Call(c::n_profileNamespace);
    Call(c::b_setVariable__NAMESPACE__ARRAY, prof, MakeArray({S("HMN_loadoutPresets"), MakeArrayV(v)}));
    Call(c::n_saveProfileNamespace);
    Notify("Saved your loadout to preset %d.", g_presetSlot + 1);
}

void RestoreDeathLoadoutUnsafe() {
    St& s = Sx();
    if (ArrCount(s.deathLoadout) == 0) { Notify("You haven't died yet."); return; }
    Call(c::b_setUnitLoadout__OBJECT__ARRAY, Player(), s.deathLoadout);
    Notify("Loadout restored.");
}

void SpawnCrateUnsafe() {
    static const char* kName[] = {"Ammo For My Weapons", "Medical", "Explosives", "Launchers"};
    int t = g_feat.crateType;
    if (t == 4) { ArsenalCrateUnsafe(); return; }
    if (t < 0 || t > 3) t = 0;
    GameValue p = Player();
    if (t == 0) {
        GameValue box = EmptyCrate("Box_NATO_Ammo_F");
        for (uintptr_t getter : {c::u_primaryWeapon, c::u_handgunWeapon, c::u_secondaryWeapon}) {
            GameValue w = Call(getter, p);
            if (!NonEmpty(w)) continue;
            GameValue mags = Call(c::u_compatibleMagazines, w);
            for (int i = 0, n = ArrCount(mags); i < n && i < 2; ++i)
                Call(c::b_addMagazineCargoGlobal, box, MakeArray({ArrAt(mags, i), N(20.0f)}));
        }
        Call(c::b_addMagazineCargoGlobal, box, MakeArray({S("HandGrenade"), N(10.0f)}));
        Call(c::b_addMagazineCargoGlobal, box, MakeArray({S("SmokeShell"), N(10.0f)}));
    } else if (t == 1) {
        GameValue box = EmptyCrate("Box_NATO_Support_F");
        if (HasACE()) {
            static const struct { const char* cls; float n; } kAce[] = {
                {"ACE_fieldDressing", 40}, {"ACE_packingBandage", 40}, {"ACE_elasticBandage", 40}, {"ACE_quikclot", 40},
                {"ACE_tourniquet", 10}, {"ACE_splint", 10}, {"ACE_morphine", 20}, {"ACE_epinephrine", 20},
                {"ACE_bloodIV", 10}, {"ACE_bloodIV_500", 10}};
            for (const auto& it : kAce) Call(c::b_addItemCargoGlobal, box, MakeArray({S(it.cls), N(it.n)}));
        } else {
            Call(c::b_addItemCargoGlobal, box, MakeArray({S("FirstAidKit"), N(30.0f)}));
            Call(c::b_addItemCargoGlobal, box, MakeArray({S("Medikit"), N(3.0f)}));
        }
    } else {
        SpawnCrateAt(t == 2 ? "Box_NATO_AmmoOrd_F" : "Box_NATO_WpsLaunch_F");
    }
    Notify("Spawned: %s.", kName[t]);
}

// ---- Arsenal (HMN_fnc_openArsenal, the Arsenal crate, Loot Into Arsenal) ----
// The arsenals are the mods' own UI, opened through their own functions.

void ArsenalOpenUnsafe() {
    OverlayClose();
    GameValue p = Player();
    if (eu::CallModFn("ace_arsenal_fnc_openBox", MakeArray({p, p, B(true)}))) return;   // ACE Arsenal, everything
    if (!eu::SpawnModFn("BIS_fnc_arsenal", MakeArray({S("Open"), MakeArray({B(true)})})))
        Notify("No arsenal available (neither ACE Arsenal nor BIS_fnc_arsenal is loaded).");
}

void ArsenalFactionUnsafe() {
    if (!eu::HasModFn("JN_fnc_arsenal_handleAction")) { Notify("Antistasi's faction arsenal isn't running."); return; }
    OverlayClose();
    eu::CallModFn("JN_fnc_arsenal_handleAction", MakeArray({}));
}

void ArsenalCrateUnsafe() {
    GameValue box = EmptyCrate("B_supplyCrate_F");
    if (IsNullObj(box)) { Notify("Couldn't spawn the crate."); return; }
    if (!eu::CallModFn("ace_arsenal_fnc_initBox", MakeArray({box, B(true), B(true)})))
        eu::SpawnModFn("BIS_fnc_arsenal", MakeArray({S("AmmoboxInit"), MakeArray({box, B(true)})}));
    Notify("Spawned an arsenal crate.");
}

void LootArsenalUnsafe() {
    if (!eu::HasModFn("A3A_fnc_empty")) { Notify("Loot Into Arsenal needs Antistasi."); return; }
    GameValue box = EmptyCrate("B_supplyCrate_F");
    int n = LootInto(box);
    // Antistasi's own transfer: everything into the faction arsenal (items unlock as normal,
    // money is shared out), then the crate is deleted.
    eu::CallModFn("A3A_fnc_empty", MakeArray({box, B(true)}));
    Notify("Sent the loot from %d bodies and piles to the arsenal.", n);
}

// ---- per-frame pieces ----

void LifeTrack(const GameValue& p) {
    St& s = Sx();
    if (s.lifeUnit.IsNil()) s.lifeUnit = p;
    if (!SameObj(p, s.lifeUnit) && Alive(p)) {   // respawned
        s.lifeUnit = p;
        s.lifeDead = false;
        if (g_feat.keepLoadout && ArrCount(s.deathLoadout) > 0) s.restoreAt = Now() + 2000;  // after the mission's own
    }
    GameValue veh = Call(c::u_objectParent, p);
    if (!IsNullObj(veh)) s.lastVehicle = veh;

    if (Alive(s.lifeUnit)) {
        s.lifeLoadout = Call(c::u_getUnitLoadout__ARRAY_OBJECT, s.lifeUnit);
        GameValue pos = Call(rva::u_getPosASL, s.lifeUnit);
        for (int i = 0; i < 3; ++i) s.lifePos[i] = ArrF(pos, i);
        return;
    }
    if (s.lifeDead) return;
    s.lifeDead = true;
    s.deathLoadout = s.lifeLoadout;
    if (!g_feat.deathMarker) return;
    Call(c::u_deleteMarkerLocal, S("HMN_death"));
    GameValue m = Call(c::u_createMarkerLocal, MakeArray({S("HMN_death"), MakeArray({N(s.lifePos[0]), N(s.lifePos[1])})}));
    Call(c::b_setMarkerTypeLocal, m, S("KIA"));
    Call(c::b_setMarkerColorLocal, m, S("ColorRed"));
    float h = Call(c::n_dayTime).AsNumber();
    int hh = static_cast<int>(h) % 24, mm = static_cast<int>((h - std::floor(h)) * 60.0f);
    char text[32];
    snprintf(text, sizeof text, "Died %02d:%02d", hh, mm);
    Call(c::b_setMarkerTextLocal, m, S(text));
}

void StealthTick(const GameValue& p, ULONGLONG now) {
    St& s = Sx();
    // Shot detection without the Fired event: the current muzzle's ammo dropped since last frame.
    GameValue muz = Call(rva::u_currentMuzzle, p);
    std::string m = muz.AsString();
    float ammo = m.empty() ? -1.0f : Call(c::b_ammo__OBJECT__STRING, p, muz).AsNumber();
    if (!m.empty() && m == s.lastMuzzle && ammo >= 0.0f && ammo < s.lastAmmo) s.quietUntil = now + 2000;
    s.lastMuzzle = m;
    s.lastAmmo = ammo;

    if (g_feat.quietShots && now < s.quietUntil && now >= s.quietNext) {   // Quiet Shots
        s.quietNext = now + 250;
        GameValue me = Call(c::u_vehicle, p);
        for (const GameValue& g : EnemyGroups(1000.0f))
            if (Call(c::b_knowsAbout__GROUP_OBJECT__OBJECT, g, me).AsNumber() < 3.5f) Call(c::b_forgetTarget, g, me);
    }

    if (!g_feat.spottedAlert) { s.spottedBy.clear(); return; }               // Spotted Alert
    if (now < s.spottedNext) return;
    s.spottedNext = now + 1000;
    GameValue me = Call(c::u_vehicle, p);
    std::vector<GameValue> cur;
    for (const GameValue& g : EnemyGroups(1200.0f)) {
        bool seen = Call(c::b_knowsAbout__GROUP_OBJECT__OBJECT, g, me).AsNumber() > 1.5f;
        if (!seen) {
            GameValue us = Call(c::u_units__GROUP, g);
            for (int i = 0, n = ArrCount(us) ; i < n && !seen; ++i) {
                const GameValue& u = ArrAt(us, i);
                seen = SameObj(Call(c::u_getAttackTarget, u), me) || SameObj(Call(c::u_assignedTarget, u), me);
            }
        }
        if (seen) cur.push_back(g);
    }
    int fresh = 0;
    for (const GameValue& g : cur) {
        bool known = false;
        for (const GameValue& o : s.spottedBy) if (SameGroup(o, g)) { known = true; break; }
        if (!known) ++fresh;
    }
    s.spottedBy = cur;
    if (fresh > 0) Notify("Spotted by %d enemy group%s.", static_cast<int>(cur.size()), cur.size() > 1 ? "s" : "");
}

void NoGTick(const GameValue& p) {
    St& s = Sx();
    if (g_feat.noG) {
        // ACE scales blackout/redout by 1 / ACE_GForceCoef, so a tiny value makes them unreachable.
        if (std::fabs(GetVarObj(p, "ACE_GForceCoef", N(1.0f)).AsNumber() - 0.001f) > 1e-6f)
            SetVarObj(p, "ACE_GForceCoef", N(0.001f), false);
        bool flying = IsKind(Call(c::u_vehicle, p), "Air");
        if (!s.noGWas || flying != s.noGShakeOff) {
            s.noGShakeOff = flying;
            Call(c::u_enableCamShake, B(!flying));
        }
        s.noGWas = true;
    } else if (s.noGWas) {
        SetVarObj(p, "ACE_GForceCoef", GameValue(), false);   // nil: back to the unit's own coefficient
        Call(c::u_enableCamShake, B(true));
        s.noGWas = false;
        s.noGShakeOff = false;
    }
}

struct NvColour { float colorize[4], weight[4]; };
const NvColour kNv[] = {
    {{0, 0, 0, 0}, {0, 0, 0, 0}},                       // 0: goggles' own (unused)
    {{1.3f, 1.2f, 0.0f, 0.9f}, {6, 1, 1, 0}},            // Green
    {{1.1f, 0.8f, 1.9f, 0.9f}, {1, 1, 6, 0}},            // White Phosphor
    {{1, 1, 1, 0}, {1, 1, 1, 0}},                       // Black & White
    {{1.8f, 1.1f, 0.2f, 0.9f}, {6, 3, 1, 0}},            // Amber
    {{2.0f, 0.25f, 0.25f, 0.9f}, {6, 1, 1, 0}},          // Red
    {{0.3f, 0.8f, 2.0f, 0.9f}, {1, 1, 6, 0}},            // Blue
    {{0.2f, 1.6f, 1.7f, 0.9f}, {1, 6, 6, 0}},            // Cyan
    {{1.5f, 0.3f, 1.9f, 0.9f}, {6, 1, 6, 0}},            // Purple
    {{1.9f, 0.7f, 1.4f, 0.9f}, {6, 1, 3, 0}},            // Pink
};
GameValue Arr4(const float v[4]) { return MakeArray({N(v[0]), N(v[1]), N(v[2]), N(v[3])}); }
bool Same4(const GameValue& a, const float v[4]) {
    if (ArrCount(a) != 4) return false;
    for (int i = 0; i < 4; ++i) if (std::fabs(ArrF(a, i) - v[i]) > 1e-4f) return false;
    return true;
}

void NvTick(const GameValue& p) {
    St& s = Sx();
    if (g_feat.hamonNvg != s.prevNvg) {                                    // Hamon NVGs
        if (g_feat.hamonNvg) {
            s.savedHmd = Call(c::u_hmd, p).AsString();
            if (!s.savedHmd.empty()) Call(c::b_unlinkItem, p, S(s.savedHmd.c_str()));
            Call(c::b_linkItem, p, S("NVGogglesB_gry_F"));
            Call(c::b_action__OBJECT__ARRAY, p, MakeArray({S("nvGoggles"), p}));
        } else {
            if (std::strcmp(Call(c::u_hmd, p).AsString(), "NVGogglesB_gry_F") == 0) Call(c::b_unlinkItem, p, S("NVGogglesB_gry_F"));
            if (!s.savedHmd.empty()) Call(c::b_linkItem, p, S(s.savedHmd.c_str()));
            s.savedHmd.clear();
        }
        s.prevNvg = g_feat.hamonNvg;
    }

    // NV Colour / Perfect Image write ACE's night vision variables (ACE redraws from them).
    GameValue ns = Mission();
    bool aceNv = !GetVarNs(ns, "ace_nightvision_nvgColorize").IsNil();
    if (g_feat.nvPerfect != s.prevPerfect) {
        if (!aceNv) {
            if (g_feat.nvPerfect) Notify("Perfect Image needs ACE's night vision.");
        } else if (g_feat.nvPerfect) {
            s.nvSavedNoise = GetVarNs(ns, "ace_nightvision_noiseScaling");
            s.nvSavedFog   = GetVarNs(ns, "ace_nightvision_fogScaling");
            s.nvSavedAds   = GetVarNs(ns, "ace_nightvision_aimDownSightsBlur");
            s.nvSaved = true;
        } else if (s.nvSaved) {
            SetVarNs(ns, "ace_nightvision_noiseScaling", s.nvSavedNoise);
            SetVarNs(ns, "ace_nightvision_fogScaling", s.nvSavedFog);
            SetVarNs(ns, "ace_nightvision_aimDownSightsBlur", s.nvSavedAds);
            SetVarNs(ns, "ace_nightvision_nextEffectsUpdate", N(-1.0f));
            s.nvSaved = false;
        }
        s.prevPerfect = g_feat.nvPerfect;
    }
    if (g_feat.nvColour == 0 && s.prevColour != 0 && aceNv && s.nvOrigSaved) {   // back to goggles' own
        SetVarNs(ns, "ace_nightvision_nvgColorize", s.nvOrigColorize);
        SetVarNs(ns, "ace_nightvision_nvgWeight", s.nvOrigWeight);
        SetVarNs(ns, "ace_nightvision_nextEffectsUpdate", N(-1.0f));
        s.nvOrigSaved = false;
    }
    s.prevColour = g_feat.nvColour;
    if (!aceNv || (g_feat.nvColour <= 0 && !g_feat.nvPerfect)) return;

    bool changed = false;
    if (g_feat.nvColour > 0 && g_feat.nvColour < 10) {
        const NvColour& col = kNv[g_feat.nvColour];
        GameValue curC = GetVarNs(ns, "ace_nightvision_nvgColorize");
        GameValue curW = GetVarNs(ns, "ace_nightvision_nvgWeight");
        if (!Same4(curC, col.colorize) || !Same4(curW, col.weight)) {
            if (!s.nvOrigSaved) { s.nvOrigColorize = curC; s.nvOrigWeight = curW; s.nvOrigSaved = true; }
            SetVarNs(ns, "ace_nightvision_nvgOffset", N(0.0f));
            SetVarNs(ns, "ace_nightvision_nvgBlend", MakeArray({N(0), N(0), N(0), N(0)}));
            SetVarNs(ns, "ace_nightvision_nvgColorize", Arr4(col.colorize));
            SetVarNs(ns, "ace_nightvision_nvgWeight", Arr4(col.weight));
            changed = true;
        }
    }
    if (g_feat.nvPerfect) {   // generation 7 = no blur; big blur radius leaves the view outside ACE's radial blur
        if (GetVarNs(ns, "ace_nightvision_nvgGeneration").AsNumber() != 7.0f ||
            GetVarNs(ns, "ace_nightvision_nvgBlurRadius").AsNumber() != 10.0f ||
            GetVarNs(ns, "ace_nightvision_noiseScaling").AsNumber() != 0.0f) {
            SetVarNs(ns, "ace_nightvision_nvgGeneration", N(7.0f));
            SetVarNs(ns, "ace_nightvision_nvgBlurRadius", N(10.0f));
            SetVarNs(ns, "ace_nightvision_noiseScaling", N(0.0f));
            SetVarNs(ns, "ace_nightvision_fogScaling", N(0.0f));
            SetVarNs(ns, "ace_nightvision_aimDownSightsBlur", N(0.0f));
            changed = true;
        }
    }
    if (changed) SetVarNs(ns, "ace_nightvision_nextEffectsUpdate", N(-1.0f));
}

void TickUnsafe() {
    St& s = Sx();
    GameValue p = Player();
    if (p.IsNil()) return;
    ULONGLONG now = Now();

    if (now >= s.lifeNext) { s.lifeNext = now + 1000; LifeTrack(p); }
    if (s.restoreAt && now >= s.restoreAt) {
        s.restoreAt = 0;
        if (Alive(p) && ArrCount(s.deathLoadout) > 0) {
            Call(c::b_setUnitLoadout__OBJECT__ARRAY, p, s.deathLoadout);
            Notify("Loadout restored.");
        }
    }
    if (s.prevDeathMarker && !g_feat.deathMarker) Call(c::u_deleteMarkerLocal, S("HMN_death"));
    s.prevDeathMarker = g_feat.deathMarker;

    for (auto it = s.pings.begin(); it != s.pings.end();) {   // pings last 60 s
        if (now >= it->until) { Call(c::u_deleteMarker, S(it->name.c_str())); it = s.pings.erase(it); }
        else ++it;
    }

    if (s.possessing && (!Alive(s.possessed) || !Alive(p))) { UnpossessCore(); Notify("Back in your own body."); }

    StealthTick(p, now);
    NoGTick(p);
    NvTick(p);

    // Bodyguard immortality: on change, then re-asserted every 2 s while on (mods can reset it).
    if (g_feat.bgGod != s.prevBgGod || (g_feat.bgGod && now >= s.bgGodNext)) {
        s.bgGodNext = now + 2000;
        for (const GameValue& u : s.bodyguards) if (Alive(u)) AllowDamage(u, !g_feat.bgGod);
        s.prevBgGod = g_feat.bgGod;
    }
    // Squad Immortality: every 2 s for current AI (new joiners too); off undoes all of them.
    if (g_feat.squadGod && now >= s.squadGodNext) {
        s.squadGodNext = now + 2000;
        for (const GameValue& u : SquadAI()) {
            AllowDamage(u, false);
            bool known = false;
            for (const GameValue& o : s.squadGodUnits) if (SameObj(o, u)) { known = true; break; }
            if (!known) s.squadGodUnits.push_back(u);
        }
    }
    if (!g_feat.squadGod && s.prevSquadGod) {
        for (const GameValue& u : s.squadGodUnits) if (!IsNullObj(u)) AllowDamage(u, true);
        s.squadGodUnits.clear();
    }
    s.prevSquadGod = g_feat.squadGod;
    // Squad Infinite Ammo: top up every 5 s.
    if (g_feat.squadAmmo && now >= s.squadAmmoNext) {
        s.squadAmmoNext = now + 5000;
        for (const GameValue& u : SquadAI()) Call(c::b_setVehicleAmmo, u, N(1.0f));
    }
}

}  // namespace

void SelfMoreTick() { FeaturesRun(TickUnsafe, "Self tick"); }
bool SelfPossessing() { return Sx().possessing; }

void SelfFillAllAmmo()           { FeaturesRun(FillAllAmmoUnsafe, "Fill All Ammo"); }
void SelfBgSpawn()               { FeaturesRun(BgSpawnUnsafe, "Bodyguards: Spawn"); }
void SelfBgTeleport()            { FeaturesRun(BgTeleportUnsafe, "Bodyguards: Teleport"); }
void SelfBgDelete()              { FeaturesRun(BgDeleteUnsafe, "Bodyguards: Delete"); }
void SelfSquadRecruitCrosshair() { FeaturesRun(RecruitCrosshairUnsafe, "Squad: Recruit Crosshair"); }
void SelfSquadRecruitNearest()   { FeaturesRun(RecruitNearestUnsafe, "Squad: Recruit Nearest"); }
void SelfSquadDismissCrosshair() { FeaturesRun(DismissCrosshairUnsafe, "Squad: Dismiss Crosshair"); }
void SelfSquadDismissAll()       { FeaturesRun(DismissAllUnsafe, "Squad: Dismiss All"); }
void SelfSquadSpawn()            { FeaturesRun(SquadSpawnUnsafe, "Squad: Spawn"); }
void SelfSquadHeal()             { FeaturesRun(SquadHealUnsafe, "Squad: Heal"); }
void SelfSquadBring()            { FeaturesRun(SquadBringUnsafe, "Squad: Bring"); }
void SelfPossessCrosshair()      { FeaturesRun(PossessUnsafe, "Squad: Control AI"); }
void SelfPossessReturn()         { FeaturesRun(PossessReturnUnsafe, "Squad: Return"); }
void SelfTeamPing()              { FeaturesRun(TeamPingUnsafe, "Team: Ping"); }
void SelfTeamClearPings()        { FeaturesRun(TeamClearPingsUnsafe, "Team: Clear Pings"); }
void SelfTeamReviveAll()         { FeaturesRun(TeamReviveAllUnsafe, "Team: Revive All"); }
void SelfLootBackpack()          { FeaturesRun(LootBackpackUnsafe, "Loot: Backpack"); }
void SelfLootVehicle()           { FeaturesRun(LootVehicleUnsafe, "Loot: Vehicle"); }
void SelfLootCrate()             { FeaturesRun(LootCrateUnsafe, "Loot: Crate"); }
void SelfPresetLoad(int slot)    { g_presetSlot = slot; FeaturesRun(PresetLoadUnsafe, "Load Preset"); }
void SelfPresetSave(int slot)    { g_presetSlot = slot; FeaturesRun(PresetSaveUnsafe, "Save Preset"); }
void SelfRestoreDeathLoadout()   { FeaturesRun(RestoreDeathLoadoutUnsafe, "Restore Death Loadout"); }
void SelfSpawnCrate()            { FeaturesRun(SpawnCrateUnsafe, "Spawn Crate"); }
void SelfArsenal()               { FeaturesRun(ArsenalOpenUnsafe, "Arsenal"); }
void SelfFactionArsenal()        { FeaturesRun(ArsenalFactionUnsafe, "Faction Arsenal"); }
void SelfLootArsenal()           { FeaturesRun(LootArsenalUnsafe, "Loot Into Arsenal"); }

}  // namespace hamon
