#include "features.hpp"

#include <windows.h>
#include <cmath>

#include "sqf_abi.hpp"
#include "overlay.hpp"   // SpActive
#include "self_more.hpp" // SelfPossessing, SelfMoreTick
#include "vehicle.hpp"   // VehicleTick
#include "weapons.hpp"   // WeaponsTick
#include "log.hpp"

namespace hamon {

FeatureState g_feat;

namespace {

using sqf::Call;
using sqf::GameValue;
namespace rva = sqf::rva;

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

    // Re-assert the damage state every frame once immortality has been used, so other mods
    // (ACE medical, etc.) that also touch allowDamage can't leave it stuck on. Off => every
    // frame allowDamage true, which reliably makes you killable again.
    // Levitation also blocks damage (Hamon: CBA blockDamage "hamon_lev").
    static bool immortalTouched = false;
    bool blockDamage = f.immortal || f.levitate || (f.possessProtect && SelfPossessing());
    if (blockDamage) immortalTouched = true;
    if (immortalTouched) Call(rva::b_allowDamage, p, GameValue::Bool(!blockDamage));
    s_applied.immortal = f.immortal;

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

    if (f.autoHeal && Call(rva::u_damage, p).AsNumber() > 0.0f)
        Call(rva::b_setDamage, p, GameValue::Number(0.0f));

    if (f.infAmmo) {
        GameValue muzzle = Call(rva::u_currentMuzzle, p);
        if (muzzle.AsString()[0])   // "" when no weapon
            Call(rva::b_setAmmo, p, sqf::MakeArray({muzzle, GameValue::Number(999999.0f)}));
    }
}

__declspec(noinline) void HealUnsafe() {
    GameValue p = Call(rva::n_player);
    if (!p.IsNil()) Call(rva::b_setDamage, p, GameValue::Number(0.0f));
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
    Log("fault in %s; native features disabled until the DLL is reloaded", what);
    return false;
}

}  // namespace

void FeaturesApply()   { Run(ApplyUnsafe, "feature apply"); }
void FeaturesTick()    {
    SelfMoreTick();                       // before ApplyUnsafe: shot detection reads ammo first
    WeaponsTick();                        // same (Infinite Ammo refills in ApplyUnsafe)
    Run(ApplyUnsafe, "feature tick");
    VehicleTick();
}
bool FeaturesRun(void (*fn)(), const char* what) { return Run(fn, what); }

static int s_dmgAllowed = -1;
static void DamageAllowedUnsafe() {
    GameValue p = Call(rva::n_player);
    s_dmgAllowed = p.IsNil() ? -1 : (Call(sqf::cmd::u_isDamageAllowed__OBJECT, p).AsBool() ? 1 : 0);
}
const char* FeaturesDamageState() {
    if (!Run(DamageAllowedUnsafe, "isDamageAllowed")) return "-";
    return s_dmgAllowed < 0 ? "-" : (s_dmgAllowed ? "yes (killable)" : "no (immortal)");
}
bool FeaturesHeal()    { return Run(HealUnsafe, "Refill Health"); }
bool FeaturesSuicide() { return Run(SuicideUnsafe, "Suicide"); }
bool FeaturesLaunchMissile() { return Run(LaunchMissileUnsafe, "Launch Missile"); }

}  // namespace hamon
