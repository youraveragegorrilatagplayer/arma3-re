#include "features.hpp"

#include <windows.h>
#include <cmath>
#include <cstdio>
#include <string>

#include "sqf_abi.hpp"
#include "engine_util.hpp"
#include "overlay.hpp"   // SpActive
#include "self_more.hpp" // SelfPossessing, SelfMoreTick
#include "vehicle.hpp"   // VehicleTick
#include "weapons.hpp"   // WeaponsTick
#include "esp.hpp"       // EspTick
#include "log.hpp"

namespace hamon {

FeatureState g_feat;

namespace {

using sqf::Call;
using sqf::GameValue;
namespace rva = sqf::rva;
namespace eu = hamon::eu;

// What we last pushed to the game, so switching a feature off sends the reverse command once.
struct Applied {
    bool  immortal = false, stamina = false, captive = false, invisible = false;
    bool  noRecoil = false, noSway = false;
    float superRun = 1.0f;
};
Applied s_applied;
bool    s_disabled = false;

bool NotOne(float v) { return std::fabs(v - 1.0f) > 0.001f; }

// Hamon fn_tabself.sqf "Levitation": move along the camera with the movement keys (sprint x3),
// never below the terrain, velocity zeroed, then setPosASL. Runs every frame; with no keys
// held it just holds you in place. Only on foot.
void Levitate(const GameValue& p, float levSpeed) {
    auto N = [](float v) { return GameValue::Number(v); };
    if (!Call(rva::u_isNull, Call(rva::u_objectParent, p)).AsBool()) return;   // in a vehicle

    GameValue dv = Call(rva::u_getCameraViewDirection, p);
    float d[3] = {sqf::ArrF(dv, 0), sqf::ArrF(dv, 1), sqf::ArrF(dv, 2)};
    float rx = d[1], ry = -d[0];                       // look x up = (dy, -dx, 0)
    float rl = std::sqrt(rx * rx + ry * ry);
    if (rl > 1e-4f) { rx /= rl; ry /= rl; } else { rx = ry = 0.0f; }

    auto act = [](const char* a) { return Call(rva::u_inputAction, GameValue::String(a)).AsNumber(); };
    float fwd  = act("MoveForward") - act("MoveBack");
    float side = act("TurnRight") - act("TurnLeft");
    float speed = levSpeed * (act("Turbo") > 0.0f ? 3.0f : 1.0f);
    float dt = Call(rva::n_diag_deltaTime).AsNumber();
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;                          // no huge jump after a hitch

    GameValue pp = Call(rva::u_getPosASL, p);
    float step = speed * dt;
    float pos[3] = {
        sqf::ArrF(pp, 0) + (d[0] * fwd + rx * side) * step,
        sqf::ArrF(pp, 1) + (d[1] * fwd + ry * side) * step,
        sqf::ArrF(pp, 2) + (d[2] * fwd) * step,
    };
    float ground = Call(rva::u_getTerrainHeightASL, sqf::MakeArray({N(pos[0]), N(pos[1])})).AsNumber();
    if (pos[2] < ground) pos[2] = ground;

    Call(rva::b_setVelocity, p, sqf::MakeArray({N(0), N(0), N(0)}));
    Call(rva::b_setPosASL, p, sqf::MakeArray({N(pos[0]), N(pos[1]), N(pos[2])}));
}

// ---- engine calls (may fault; only reached through SafeRun) ----

__declspec(noinline) void ApplyUnsafe() {
    GameValue p = Call(rva::n_player);
    if (p.IsNil() || !Call(rva::u_alive, p).AsBool()) return;
    const FeatureState& f = g_feat;

    // Damage has two switches: the engine's allowDamage and ACE medical's ace_medical_allowDamage
    // (ACE drops every hit while it's false; CBA/ACE "blockDamage", which SQF Hamon's
    // Immortality uses, sets it). Once immortality has been used, both are re-asserted every
    // frame so no other mod can leave them stuck. Levitation and controlling an AI (with
    // Protect My Body) also block damage.
    static bool immortalTouched = false;
    static void* lastUnit = nullptr;
    bool blockDamage = f.immortal || f.levitate || (f.possessProtect && SelfPossessing());
    void* unit = sqf::Entity(p);
    // Turning it off, and every new unit (mission start, respawn): drop SQF Hamon's CBA
    // damage-block reasons too, so a saved SQF profile can't keep you immortal.
    if (!blockDamage && (s_applied.immortal || unit != lastUnit)) {
        for (const char* reason : {"hamon_god", "hamon_lev", "hamon_possess"})
            eu::CallModFn("CBA_fnc_setStatusEffect",
                          sqf::MakeArray({p, GameValue::String("blockDamage"), GameValue::String(reason), GameValue::Bool(false)}));
    }
    lastUnit = unit;
    if (blockDamage) immortalTouched = true;
    if (immortalTouched) eu::SetDamageAllowed(p, !blockDamage);
    s_applied.immortal = blockDamage;

    if (f.levitate) Levitate(p, f.levSpeed);

    if (f.captive) Call(rva::b_setCaptive, p, GameValue::Bool(true));
    else if (s_applied.captive) Call(rva::b_setCaptive, p, GameValue::Bool(false));
    s_applied.captive = f.captive;

    if (f.invisible) Call(rva::b_hideObject, p, GameValue::Bool(true));
    else if (s_applied.invisible) Call(rva::b_hideObject, p, GameValue::Bool(false));
    s_applied.invisible = f.invisible;

    if (f.stamina) {
        Call(rva::b_enableStamina, p, GameValue::Bool(false));
        Call(rva::b_setFatigue, p, GameValue::Number(0.0f));
        // ACE Advanced Fatigue keeps its own reserves (missionNamespace, for the local player);
        // hold them full, as Hamon does. Enhanced Movement reads ACE's.
        if (eu::HasAceFatigue()) {
            eu::SetNsVar("ace_advanced_fatigue_anReserve", GameValue::Number(2300.0f));
            eu::SetNsVar("ace_advanced_fatigue_anFatigue", GameValue::Number(0.0f));
            eu::SetNsVar("ace_advanced_fatigue_muscleDamage", GameValue::Number(0.0f));
            eu::SetNsVar("ace_advanced_fatigue_ae1Reserve", GameValue::Number(4000000.0f));
            eu::SetNsVar("ace_advanced_fatigue_ae2Reserve", GameValue::Number(84000.0f));
        }
    } else if (s_applied.stamina) {
        Call(rva::b_enableStamina, p, GameValue::Bool(true));
    }
    s_applied.stamina = f.stamina;

    if (NotOne(f.superRun)) Call(rva::b_setAnimSpeedCoef, p, GameValue::Number(f.superRun));
    else if (NotOne(s_applied.superRun)) Call(rva::b_setAnimSpeedCoef, p, GameValue::Number(1.0f));
    s_applied.superRun = f.superRun;

    if (f.noRecoil) Call(rva::b_setUnitRecoilCoef, p, GameValue::Number(0.0f));
    else if (s_applied.noRecoil) Call(rva::b_setUnitRecoilCoef, p, GameValue::Number(1.0f));
    s_applied.noRecoil = f.noRecoil;

    if (f.noSway) Call(rva::b_setCustomAimCoef, p, GameValue::Number(0.0f));
    else if (s_applied.noSway) Call(rva::b_setCustomAimCoef, p, GameValue::Number(1.0f));
    s_applied.noSway = f.noSway;

    // Auto Heal: once a second, vanilla damage or ACE wounds/blood/pain/unconscious -> full heal.
    static ULONGLONG healNext = 0;
    if (f.autoHeal && GetTickCount64() >= healNext) {
        healNext = GetTickCount64() + 1000;
        if (eu::IsHurt(p)) eu::HealUnit(p);
    }

    // Infinite Ammo. On foot: the loaded magazine topped up to its capacity every frame (Hamon).
    // In a vehicle or static weapon: the vehicle rearmed 4 times a second, so the gun you're
    // on never runs dry (Hamon refilled it on each shot; there's no Fired event natively).
    static ULONGLONG vehAmmoNext = 0;
    if (f.infAmmo) {
        GameValue veh = Call(rva::u_objectParent, p);
        if (!Call(rva::u_isNull, veh).AsBool()) {
            if (GetTickCount64() >= vehAmmoNext) {
                vehAmmoNext = GetTickCount64() + 250;
                Call(sqf::cmd::b_setVehicleAmmo, veh, GameValue::Number(1.0f));
            }
        } else {
            GameValue muzzle = Call(rva::u_currentMuzzle, p);
            std::string mag = Call(sqf::cmd::u_currentMagazine__OBJECT, p).AsString();
            if (muzzle.AsString()[0] && !mag.empty()) {   // "" when no weapon / no magazine
                float cap = eu::CfgNum(eu::Cfg(eu::Cfg(eu::ConfigFile(), "CfgMagazines"), mag.c_str()), "count");
                if (cap > 0.0f && Call(sqf::cmd::b_ammo__OBJECT__STRING, p, muzzle).AsNumber() < cap)
                    Call(rva::b_setAmmo, p, sqf::MakeArray({muzzle, GameValue::Number(cap)}));
            }
        }
    }
}

__declspec(noinline) void HealUnsafe() {
    GameValue p = Call(rva::n_player);
    if (!p.IsNil()) eu::HealUnit(p);
}

__declspec(noinline) void SuicideUnsafe() {
    GameValue p = Call(rva::n_player);
    if (!p.IsNil()) Call(rva::b_setDamage, p, GameValue::Number(1.0f));
}

// Spawn a real missile at the camera and fling it in the look direction. Vector math in C++
// (read camera points, normalise); the rest is createVehicle + setVelocity. Homing is phase 2.
__declspec(noinline) void LaunchMissileUnsafe() {
    auto N = [](float f) { return GameValue::Number(f); };
    using sqf::MakeArray;
    auto camAt = [&](float d, float o[3]) {
        GameValue r = Call(rva::u_posCameraToWorld, MakeArray({N(0), N(0), N(d)}));
        o[0] = sqf::ArrF(r, 0); o[1] = sqf::ArrF(r, 1); o[2] = sqf::ArrF(r, 2);
    };
    float p0[3], p1[3];
    camAt(0.0f, p0);
    camAt(10.0f, p1);
    float dir[3] = {p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]};
    float len = std::sqrt(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
    if (len < 0.001f) return;
    for (float& c : dir) c /= len;
    float st[3] = {p0[0] + dir[0] * 4, p0[1] + dir[1] * 4, p0[2] + dir[2] * 4};
    float speed = g_feat.missileSpeed;
    if (speed < 1.0f) speed = 1.0f;

    static const char* kClass[] = {"M_Titan_AT", "M_Scalpel_AT", "M_PG_AT", "Missile_AGM_02_F"};
    int mt = g_feat.missileType;
    if (mt < 0 || mt > 3) mt = 0;
    GameValue veh = Call(rva::u_createVehicle, MakeArray({
        GameValue::String(kClass[mt]),
        MakeArray({N(st[0]), N(st[1]), N(st[2])}),
        MakeArray({}),
        N(0.0f),
        GameValue::String("CAN_COLLIDE"),
    }));
    if (veh.IsNil()) return;
    Call(rva::b_setVectorDirAndUp, veh,
         MakeArray({MakeArray({N(dir[0]), N(dir[1]), N(dir[2])}), MakeArray({N(0), N(0), N(1)})}));
    Call(rva::b_setVelocity, veh, MakeArray({N(dir[0] * speed), N(dir[1] * speed), N(dir[2] * speed)}));
}

bool SafeRun(void (*fn)()) {
    __try { fn(); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

bool Run(void (*fn)(), const char* what) {
    if (s_disabled || !SpActive()) return false;
    if (SafeRun(fn)) return true;
    s_disabled = true;
    Log("fault in %s; native features stopped (Debug > Restart Native Features, or reload the DLL)", what);
    Notify("Native features stopped after an error in %s. Debug > Restart Native Features.", what);
    return false;
}

}  // namespace

void FeaturesApply()   { Run(ApplyUnsafe, "feature apply"); }
void FeaturesTick()    {
    SelfMoreTick();                       // before ApplyUnsafe: shot detection reads ammo first
    WeaponsTick();                        // same (Infinite Ammo refills in ApplyUnsafe)
    Run(ApplyUnsafe, "feature tick");
    VehicleTick();
    EspTick();
}
bool FeaturesRun(void (*fn)(), const char* what) { return Run(fn, what); }
bool FeaturesStopped() { return s_disabled; }
void FeaturesRestart() {
    if (!s_disabled) { Notify("Native features are running."); return; }
    s_disabled = false;
    Log("native features restarted from the menu");
    Notify("Native features restarted.");
}

// ---- damage diagnostics (Debug > Damage) ----

static char s_diag[4][96];
static void DamageDiagUnsafe() {
    namespace c = sqf::cmd;
    for (auto& l : s_diag) l[0] = 0;
    GameValue p = Call(rva::n_player);
    if (p.IsNil()) return;
    snprintf(s_diag[0], sizeof s_diag[0], "%s", Call(c::u_isDamageAllowed__OBJECT, p).AsBool() ? "yes" : "NO");
    GameValue ace = eu::ObjVar(p, "ace_medical_allowDamage", GameValue());
    snprintf(s_diag[1], sizeof s_diag[1], "%s", !eu::HasAceMedical() ? "ACE medical not loaded"
                                              : ace.IsNil() ? "not set (yes)" : (ace.AsBool() ? "yes" : "NO"));
    const FeatureState& f = g_feat;
    bool poss = f.possessProtect && SelfPossessing();
    snprintf(s_diag[2], sizeof s_diag[2], "%s%s%s%s", f.immortal ? "Immortality " : "", f.levitate ? "Levitation " : "",
             poss ? "Controlling AI " : "", (f.immortal || f.levitate || poss) ? "" : "none");
    snprintf(s_diag[3], sizeof s_diag[3], "hidden %s, captive %s",
             Call(c::u_isObjectHidden__OBJECT, p).AsBool() ? "YES" : "no", Call(c::u_captive, p).AsBool() ? "YES" : "no");
}
const char* FeaturesDamageDiag(int line) {
    if (line < 0 || line > 3 || !Run(DamageDiagUnsafe, "damage diag")) return "-";
    return s_diag[line];
}

// Every variable on your unit that could gate damage (ACE, CBA status effects, other mods).
static void LogDamageStateUnsafe() {
    namespace c = sqf::cmd;
    GameValue p = Call(rva::n_player);
    if (p.IsNil()) return;
    Log("damage state: isDamageAllowed=%d damage=%.3f hidden=%d captive=%d",
        Call(c::u_isDamageAllowed__OBJECT, p).AsBool(), Call(c::u_damage__OBJECT, p).AsNumber(),
        Call(c::u_isObjectHidden__OBJECT, p).AsBool(), Call(c::u_captive, p).AsBool());
    GameValue names = Call(c::u_allVariables__OBJECT, p);
    int shown = 0;
    for (int i = 0, n = sqf::ArrCount(names); i < n; ++i) {
        std::string name = sqf::ArrAt(names, i).AsString();
        if (name.find("damage") == std::string::npos && name.find("status") == std::string::npos &&
            name.find("god") == std::string::npos && name.find("immortal") == std::string::npos &&
            name.find("medical") == std::string::npos && name.find("hmn") == std::string::npos) continue;
        GameValue v = Call(c::b_getVariable__OBJECT__STRING, p, GameValue::String(name.c_str()));
        std::string text = v.IsNil() ? "nil" : Call(c::u_str__ANY, v).AsString();
        if (text.size() > 300) text = text.substr(0, 300) + "...";
        Log("  %s = %s", name.c_str(), text.c_str());
        ++shown;
    }
    Log("damage state: %d matching of %d variables on your unit", shown, sqf::ArrCount(names));
}
void FeaturesLogDamageState() {
    if (Run(LogDamageStateUnsafe, "damage state log")) Notify("Damage state written to hamon.log.");
}
bool FeaturesHeal()    { return Run(HealUnsafe, "Refill Health"); }
bool FeaturesSuicide() { return Run(SuicideUnsafe, "Suicide"); }
bool FeaturesLaunchMissile() { return Run(LaunchMissileUnsafe, "Launch Missile"); }

}  // namespace hamon
