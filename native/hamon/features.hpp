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

    // The rest of Self (self_more.cpp)
    bool  noG          = false;  // No G-Force Effects: ACE_GForceCoef + no cam shake while flying
    float bgCount      = 2.0f;   // Bodyguards: how many to spawn, 1..8
    bool  bgGod        = false;  // Bodyguards: immortal
    int   squadRole    = 0;      // Squad: Rifleman, Medic, Anti-Tank, Machine Gunner, Anti-Air
    bool  squadGod     = false;  // Squad Immortality
    bool  squadAmmo    = false;  // Squad Infinite Ammo (every 5 s)
    bool  possessProtect = true; // Protect My Body While Away (controlling an AI)
    float lootRadius   = 50.0f;  // Loot Radius, 10..5000 m
    bool  lootClothing = false;  // Take Clothing Too
    bool  keepLoadout  = false;  // Keep Loadout After Respawn
    bool  deathMarker  = false;  // Death Marker
    int   crateType    = 0;      // Supply crate: Ammo, Medical, Explosives, Launchers, Arsenal Crate
    bool  quietShots   = false;  // Stealth: enemies forget you for 2 s after you fire
    bool  spottedAlert = false;  // Stealth: notify when an enemy group notices you
    bool  hamonNvg     = false;  // Night Vision: wear Hamon NVGs (grey ENVG-II)
    int   nvColour     = 0;      // Night Vision: ACE tint (0 = goggles' own)
    bool  nvPerfect    = false;  // Night Vision: ACE perfect image

    // World (esp.cpp)
    bool  espEnemies    = false; // Enemy ESP: dot over hostile units
    float espRange      = 1000.0f; // metres, 100..3000

    // Shot features (weapons.cpp)
    bool  explosive     = false; // Explosive Hits
    int   explosionType = 0;     // Small, Large, Grenade, Bomb
    bool  rapidFire     = false; // Rapid Fire (on foot)
    bool  flat          = false; // Flat Ballistics: bullets keep heading and speed for 4 s
    bool  ohk           = false; // One-Hit Kill
    int   ohkMode       = 0;     // Infantry, Vehicles, Everything
    bool  ammoSwap      = false; // Ammo Swap (on foot)
    int   swapType      = 0;     // index into the Swap To list
    bool  tpGun         = false; // Teleport Gun

    // Vehicle (vehicle.cpp)
    bool  vehGod        = false; // Indestructible: allowDamage false on the vehicle you're in
    bool  vehFuel       = false; // Infinite Fuel
    bool  superDrive    = false; // Super Drive: hold forward to accelerate past top speed
    float superDriveAccel = 20.0f; // m/s², 5..100
    bool  vehInvisible  = false; // Invisibility: hideObjectGlobal on the vehicle you're in
    bool  autoCM        = false; // Auto Countermeasures on an incoming missile
    bool  cmSpoof       = false; // Missiles Always Miss (with Auto Countermeasures)
    bool  lockWarn      = false; // Lock-On Warning
    bool  autoRepair    = false; // Auto Repair, once a second
    bool  instantReload = false; // Instant Reload for your seat's weapons
    bool  ammoRegen     = false; // Ammo Regen, every 3 s
    bool  neverFlip     = false; // Never Flip (land vehicles)
    bool  vehMarkers    = false; // Map Markers On Spawned Vehicles
    bool  spInside      = true;  // Spawner: Drive Spawned Vehicles
    bool  spAirInAir    = true;  // Spawner: Spawn Aircraft In The Air
    bool  spFront       = true;  // Spawner: Spawn In Front
    bool  spDeletePrev  = false; // Spawner: Delete Previous Vehicle
    bool  spKeepVel     = false; // Spawner: Keep Velocity
    bool  spIndestructible = false; // Spawner: Make Spawned Vehicles Indestructible
};

extern FeatureState g_feat;

void FeaturesApply();     // push the current state to the player now (after a menu change)
void FeaturesTick();      // once a second: re-apply (survives respawn) and auto heal
bool FeaturesHeal();          // Refill Health
bool FeaturesSuicide();       // Suicide
bool FeaturesLaunchMissile(); // Launch a missile in the look direction

// Run an engine-calling function under SEH, only in a singleplayer world. A fault disables
// native features until the DLL is reloaded. For the other feature modules.
bool FeaturesRun(void (*fn)(), const char* what);
bool FeaturesStopped();   // a fault stopped every feature (shown in the menu header)
void FeaturesRestart();   // clear that after a fault (Debug > Restart Native Features)

// Debug > Damage: 0 engine isDamageAllowed, 1 ACE ace_medical_allowDamage, 2 native features
// blocking damage, 3 hidden/captive. FeaturesLogDamageState dumps the unit's related variables.
const char* FeaturesDamageDiag(int line);
void FeaturesLogDamageState();

}  // namespace hamon
