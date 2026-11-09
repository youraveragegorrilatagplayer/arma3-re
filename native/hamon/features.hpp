// Native versions of Hamon's Self features (fn_tabself.sqf), vanilla commands only.
// All functions run on the engine thread (from the Present hook) and do nothing unless a
// singleplayer world is active. Engine calls are SEH-guarded; a fault disables features.
#pragma once

namespace hamon {

struct FeatureState {
    bool  immortal  = false;   // Immortality      -> allowDamage false (Hamon: CBA blockDamage)
    bool  autoHeal  = false;   // Auto Heal        -> setDamage 0 when hurt, checked every second
    bool  stamina   = false;   // Infinite Stamina -> enableStamina false + setFatigue 0
    bool  captive   = false;   // Ignored By Enemies -> setCaptive true (Hamon: CBA setCaptive)
    bool  invisible = false;   // Invisibility     -> hideObject true (Hamon: CBA setHidden)
    float superRun  = 1.0f;    // Super Run        -> setAnimSpeedCoef, 1..3
    bool  levitate  = false;   // Levitation       -> fly along the camera with move keys; no damage
    float levSpeed  = 10.0f;   // Levitation Speed -> m/s (x3 while sprinting), 1..100
    bool  noRecoil  = false;   // No Recoil        -> setUnitRecoilCoefficient 0
    bool  noSway    = false;   // No Sway          -> setCustomAimCoef 0
    bool  infAmmo   = false;   // Infinite Ammo    -> setAmmo [currentMuzzle, big] each frame
    int   missileType  = 0;    // Launch Missile ammo: 0 Titan, 1 Scalpel, 2 DAGR, 3 Macer
    float missileSpeed = 180.0f; // Launch Missile speed (m/s), 50..400
};

extern FeatureState g_feat;

void FeaturesApply();     // push the current state to the player now (after a menu change)
void FeaturesTick();      // once a second: re-apply (survives respawn) and auto heal
bool FeaturesHeal();          // Refill Health
bool FeaturesSuicide();       // Suicide
bool FeaturesLaunchMissile(); // Launch a missile in the look direction

}  // namespace hamon
