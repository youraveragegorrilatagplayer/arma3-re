// Native port of Hamon's shot features (fn_tabself.sqf: Explosive Hits, Rapid Fire, Flat
// Ballistics, One-Hit Kill, Ammo Swap, Teleport Gun). Hamon runs these from the FiredMan event;
// natively a shot is detected by your muzzle's ammo count dropping, and the projectile is found
// with nearestObjects + getShotParents and followed every frame until it lands.
#pragma once

namespace hamon {

void WeaponsTick();   // every frame, from FeaturesTick (before the ammo refill in ApplyUnsafe)

}  // namespace hamon
