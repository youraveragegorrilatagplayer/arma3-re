// The rest of Hamon's Self tab, natively: Stealth, Night Vision, Bodyguards, Squad, Team,
// Loot & Loadout, Fill All Ammo and No G-Force (fn_tabself.sqf, fn_self*.sqf, fn_loot.sqf).
// Toggles and sliders live in g_feat (features.hpp); actions below are menu callbacks.
#pragma once

namespace hamon {

void SelfMoreTick();      // every frame, engine thread; timers inside
bool SelfPossessing();    // controlling an AI right now (for body protection)

// Weapons
void SelfFillAllAmmo();
// Bodyguards
void SelfBgSpawn();
void SelfBgTeleport();
void SelfBgDelete();
// Squad
void SelfSquadRecruitCrosshair();
void SelfSquadRecruitNearest();
void SelfSquadDismissCrosshair();
void SelfSquadDismissAll();
void SelfSquadSpawn();
void SelfSquadHeal();
void SelfSquadBring();
void SelfPossessCrosshair();
void SelfPossessReturn();
// Team
void SelfTeamPing();
void SelfTeamClearPings();
void SelfTeamReviveAll();
// Loot & Loadout
void SelfLootBackpack();
void SelfLootVehicle();
void SelfLootCrate();
void SelfPresetLoad(int slot);   // 0..4
void SelfPresetSave(int slot);   // 0..4
void SelfRestoreDeathLoadout();
void SelfSpawnCrate();
void SelfArsenal();          // ACE Arsenal (or BIS Virtual Arsenal), every item
void SelfFactionArsenal();   // Antistasi's faction arsenal, from anywhere
void SelfLootArsenal();      // mass loot straight into Antistasi's faction arsenal

}  // namespace hamon
