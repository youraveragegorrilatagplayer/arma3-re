#include "features.hpp"

#include <windows.h>
#include <cmath>

#include "sqf_abi.hpp"
#include "overlay.hpp"   // SpActive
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

// ---- engine calls (may fault; only reached through SafeRun) ----

__declspec(noinline) void ApplyUnsafe() {
    GameValue p = Call(rva::n_player);
    if (p.IsNil() || !Call(rva::u_alive, p).AsBool()) return;
    const FeatureState& f = g_feat;

    if (f.immortal) Call(rva::b_allowDamage, p, GameValue::Bool(false));
    else if (s_applied.immortal) Call(rva::b_allowDamage, p, GameValue::Bool(true));
    s_applied.immortal = f.immortal;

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
void FeaturesTick()    { Run(ApplyUnsafe, "feature tick"); }
bool FeaturesHeal()    { return Run(HealUnsafe, "Refill Health"); }
bool FeaturesSuicide() { return Run(SuicideUnsafe, "Suicide"); }

}  // namespace hamon
