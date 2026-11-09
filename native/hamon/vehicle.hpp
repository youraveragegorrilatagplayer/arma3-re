// Native port of Hamon's Vehicle tab (fn_tabvehicle.sqf, fn_spawnvehicle.sqf,
// fn_vehiclecatalog.sqf, fn_vehicleextras.sqf). Vanilla commands only; toggles live in
// g_feat (features.hpp) and are applied by VehicleTick every frame.
#pragma once

#include <string>
#include <vector>

namespace hamon {

enum VehCat { kCars, kTanks, kHelicopters, kPlanes, kBoats, kDrones, kStatic, kVehCats };
extern const char* const kVehCatNames[kVehCats];

struct VehEntry { std::string name, cls, mod, faction; int cat; };

// Every spawnable vehicle from the loaded mods (built from config on first use, then cached).
const std::vector<VehEntry>& VehCatalog();
void VehSpawn(int catalogIndex);

// Spawned vehicles (labels "Name (123 m)"; index i matches the label order).
std::vector<std::string> VehSpawnedLabels();
void VehSpawnedInto(int i);
void VehSpawnedBring(int i);
void VehSpawnedDelete(int i);
void VehDeleteAllSpawned();

// Paint & Parts for the vehicle you're in / last in / looking at.
std::vector<std::string> VehPaintOptions();   // empty: no vehicle or no options (see VehListNote)
void VehPaint(int i);
std::vector<std::string> VehPartOptions();
void VehPart(int i);
const char* VehListNote();                    // why the last Paint/Parts list was empty

// Current vehicle
void VehFix();
void VehBoost();
void VehUpright();
void VehEngine();
void VehLockToggle();
void VehUnlimitedCargo();
void VehEmptyCargo();
void VehUnlockLooking();
void VehAirBrake();
// Saved vehicle / other
void VehSave();
void VehBringSaved();
void VehIntoSaved();
void VehEnterNearest();
void VehIntoLast();
void VehDestroy();
void VehDelete();

void VehicleTick();   // every frame, from FeaturesTick

}  // namespace hamon
