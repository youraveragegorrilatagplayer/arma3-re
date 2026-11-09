// ImGui overlay drawn inside the game's swapchain via the Present hook.
//
// Visual design and navigation modelled on the Stand menu: a command tree (root list of tabs,
// each a list of items, list items holding their own children), a left tab column, a magenta
// selection bar and address-bar breadcrumb. Drawn with raw draw-list primitives, Stand's
// metrics, scaled to the current resolution.
#include "overlay.hpp"

#include <windows.h>
#include <d3d11.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include <initializer_list>
#include <string>
#include <vector>

#include "imgui.h"
#include "backends/imgui_impl_dx11.h"
#include "backends/imgui_impl_win32.h"

#include "features.hpp"
#include "self_more.hpp"
#include "vehicle.hpp"
#include "esp.hpp"
#include "log.hpp"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace hamon {

namespace design {
    // Stand: tabs_width 112, command_width 450, command_height 32, addressbar_height 24,
    // spacer 3, scrollbar_width 6; command/tabs text ~24px at 1080p, address bar ~18px.
    constexpr float TAB_W = 112, CMD_W = 450, ROW_H = 32, HEADER_H = 24, SPACER = 3, SCROLLBAR_W = 6;
    constexpr float FONT_ROW = 24, FONT_HDR = 18;
    constexpr float ORIGIN_X = 1323, ORIGIN_Y = 560;   // MenuGrid::default_origin (top-left, 1920x1080)
    constexpr int   ROWS = 14;
    constexpr ImU32 ACCENT   = IM_COL32(255, 0, 255, 255);
    constexpr ImU32 LIST_BG  = IM_COL32(0, 0, 0, 102);
    constexpr ImU32 TEXT      = IM_COL32(235, 235, 235, 255);
    constexpr ImU32 TEXT_SEL  = IM_COL32(255, 255, 255, 255);
    constexpr ImU32 TEXT_DIM  = IM_COL32(170, 170, 170, 255);
}

// ---- command tree ----
enum class Kind { List, Toggle, Slider, Action, Info, Select, Divider };
struct Node {
    std::string name;
    Kind        kind = Kind::Info;
    const char* desc  = "";
    bool*       b     = nullptr;
    float*      f     = nullptr;
    float       fmin = 0, fmax = 1, fstep = 0.1f;
    void      (*action)() = nullptr;
    void      (*actionArg)(int) = nullptr;   // Action with an argument (e.g. a catalog index)
    int         arg   = 0;
    const char* (*info)() = nullptr;
    int*        iv    = nullptr;        // Select: chosen index
    const char* const* opts = nullptr;  // Select: option labels
    int         optCount = 0;
    void      (*gen)(Node&) = nullptr;  // dynamic List: rebuilds children each time it's entered
    int         tag   = 0;              // dynamic List: parameter for gen
    std::vector<Node> children;
};

static Node List(std::string n, std::vector<Node> c, const char* d = "") {
    Node x; x.name = std::move(n); x.kind = Kind::List; x.desc = d; x.children = std::move(c); return x;
}
static Node Dyn(const char* n, void (*gen)(Node&), int tag = 0, const char* d = "") {
    Node x; x.name = n; x.kind = Kind::List; x.desc = d; x.gen = gen; x.tag = tag; return x;
}
static Node ActionI(std::string n, void (*a)(int), int arg, const char* d = "") {
    Node x; x.name = std::move(n); x.kind = Kind::Action; x.desc = d; x.actionArg = a; x.arg = arg; return x;
}
static Node Divider(const char* n) { Node x; x.name = n; x.kind = Kind::Divider; return x; }
static Node Note(std::string n) { Node x; x.name = std::move(n); x.kind = Kind::Info; return x; }
static Node Toggle(const char* n, const char* d, bool* b) {
    Node x; x.name = n; x.kind = Kind::Toggle; x.desc = d; x.b = b; return x;
}
static Node Slider(const char* n, const char* d, float* f, float mn, float mx, float st) {
    Node x; x.name = n; x.kind = Kind::Slider; x.desc = d; x.f = f; x.fmin = mn; x.fmax = mx; x.fstep = st; return x;
}
static Node Action(const char* n, const char* d, void (*a)()) {
    Node x; x.name = n; x.kind = Kind::Action; x.desc = d; x.action = a; return x;
}
static Node Info(const char* n, const char* d, const char* (*i)()) {
    Node x; x.name = n; x.kind = Kind::Info; x.desc = d; x.info = i; return x;
}
static Node Select(const char* n, const char* d, int* idx, const char* const* opts, int count) {
    Node x; x.name = n; x.kind = Kind::Select; x.desc = d; x.iv = idx; x.opts = opts; x.optCount = count; return x;
}

static void SetVisible(bool v);

// radar state (drawn every frame when on, menu open or not)
static bool  s_radar      = false;
static float s_radarRange = 200.0f;   // metres to the radar edge

static const char* const kMissileOpts[] = {"Titan AT", "Scalpel", "DAGR", "Macer"};
static const char* const kExplosionOpts[] = {"Small", "Large", "Grenade", "Bomb"};
static const char* const kOhkOpts[]       = {"Infantry", "Vehicles", "Everything"};
static const char* const kSwapOpts[]      = {"30mm HE", "30mm APFSDS", "120mm HE", "120mm APFSDS", "40mm Grenade", "Bomb (GBU-12)"};
static const char* const kRoleOpts[]    = {"Rifleman", "Medic", "Anti-Tank", "Machine Gunner", "Anti-Air"};
static const char* const kCrateOpts[]   = {"Ammo For My Weapons", "Medical", "Explosives", "Launchers", "Arsenal Crate"};
static const char* const kNvOpts[]      = {"Goggles' Own", "Green", "White Phosphor", "Black & White", "Amber",
                                           "Red", "Blue", "Cyan", "Purple", "Pink"};

template <int I> static const char* InfoDmg() { return SpActive() ? FeaturesDamageDiag(I) : "-"; }
template <int I> static void ActPresetLoad() { SelfPresetLoad(I); }
template <int I> static void ActPresetSave() { SelfPresetSave(I); }

static void ActChat()    { SafeSystemChat("[Hamon] systemChat from the native menu."); }
static void ActHeal()    { FeaturesHeal(); }
static void ActSuicide() { SetVisible(false); FeaturesSuicide(); }
static void ActMissile() { SetVisible(false); FeaturesLaunchMissile(); }
static const char* InfoTime()  { static char b[32]; if (!SpActive()) return "-"; snprintf(b, sizeof b, "%.2f", SafeTime()); return b; }
static const char* InfoTick()  { static char b[32]; if (!SpActive()) return "-"; snprintf(b, sizeof b, "%.2f", SafeTick()); return b; }
static const char* InfoClass() { static char b[96]; if (!SpActive()) return "-"; return SafeTypeOfPlayer(b, sizeof b) ? b : "<fault>"; }
static const char* InfoEntity() {
    static char b[32]; if (!SpActive()) return "-";
    unsigned long long p = 0;
    return (SafeEntityPtr(&p) && p) ? (snprintf(b, sizeof b, "0x%llx", p), b) : "<none>";
}
static const char* InfoVel() {
    static char b[64]; if (!SpActive()) return "-";
    float v[3];
    return SafeVelocity(v) ? (snprintf(b, sizeof b, "[%.1f %.1f %.1f]", v[0], v[1], v[2]), b) : "<none>";
}

// ---- Vehicle tab dynamic lists ----

static bool LessI(const std::string& a, const std::string& b) { return _stricmp(a.c_str(), b.c_str()) < 0; }
static void SortedAdd(std::vector<std::string>& v, const std::string& s) {
    if (std::find(v.begin(), v.end(), s) == v.end()) v.push_back(s);
}
static Node SpawnNode(const std::vector<VehEntry>& cat, int i) { return ActionI(cat[i].name, VehSpawn, i, cat[i].cls.c_str()); }

// By Type > <category>: that category's vehicles, by mod.
static void GenCategory(Node& n) {
    n.children.clear();
    const auto& cat = VehCatalog();
    std::vector<std::string> mods;
    for (const VehEntry& e : cat) if (e.cat == n.tag) SortedAdd(mods, e.mod);
    std::sort(mods.begin(), mods.end(), LessI);
    for (const std::string& m : mods) {
        Node l = List(m, {});
        for (int i = 0; i < (int)cat.size(); ++i)
            if (cat[i].cat == n.tag && cat[i].mod == m) l.children.push_back(SpawnNode(cat, i));
        n.children.push_back(std::move(l));
    }
    if (n.children.empty()) n.children.push_back(Note(cat.empty() ? "Vehicle catalog unavailable (see log)" : "None loaded"));
}

// By Faction > <faction> > <category>.
static void GenFactions(Node& n) {
    n.children.clear();
    const auto& cat = VehCatalog();
    std::vector<std::string> factions;
    for (const VehEntry& e : cat) SortedAdd(factions, e.faction);
    std::sort(factions.begin(), factions.end(), LessI);
    for (const std::string& f : factions) {
        Node fl = List(f, {});
        for (int c = 0; c < kVehCats; ++c) {
            Node cl = List(kVehCatNames[c], {});
            for (int i = 0; i < (int)cat.size(); ++i)
                if (cat[i].cat == c && cat[i].faction == f) cl.children.push_back(SpawnNode(cat, i));
            if (!cl.children.empty()) fl.children.push_back(std::move(cl));
        }
        n.children.push_back(std::move(fl));
    }
    if (n.children.empty()) n.children.push_back(Note("Vehicle catalog unavailable (see log)"));
}

static void GenSpawned(Node& n) {
    n.children.clear();
    std::vector<std::string> labels = VehSpawnedLabels();
    for (int i = 0; i < (int)labels.size(); ++i)
        n.children.push_back(List(labels[i], {
            ActionI("Teleport Into", VehSpawnedInto, i),
            ActionI("Bring To Me", VehSpawnedBring, i),
            ActionI("Delete", VehSpawnedDelete, i),
        }));
    if (n.children.empty()) n.children.push_back(Note("No spawned vehicles"));
}

static void GenOptions(Node& n, std::vector<std::string> labels, void (*apply)(int)) {
    n.children.clear();
    for (int i = 0; i < (int)labels.size(); ++i) n.children.push_back(ActionI(labels[i], apply, i));
    if (n.children.empty()) n.children.push_back(Note(VehListNote()));
}
static void GenPaint(Node& n) { GenOptions(n, VehPaintOptions(), VehPaint); }
static void GenParts(Node& n) { GenOptions(n, VehPartOptions(), VehPart); }

static Node BuildVehicle() {
    std::vector<Node> spawner = {Dyn("By Faction", GenFactions, 0, "Every faction's vehicles, then by type."), Divider("By Type")};
    for (int c = 0; c < kVehCats; ++c) spawner.push_back(Dyn(kVehCatNames[c], GenCategory, c));
    for (Node& x : std::vector<Node>{
             Divider("Settings"),
             Toggle("Drive Spawned Vehicles", "Puts you in the driver's seat (or any free seat).", &g_feat.spInside),
             Toggle("Spawn Aircraft In The Air", "Aircraft spawn at 300 m with the engine running.", &g_feat.spAirInAir),
             Toggle("Spawn In Front", "Spawns 10 m in front of you. Off: spawns where you stand.", &g_feat.spFront),
             Toggle("Delete Previous Vehicle", "Deletes your last spawned vehicle.", &g_feat.spDeletePrev),
             Toggle("Keep Velocity", "Spawning while moving puts you in the new vehicle at the same speed and heading.", &g_feat.spKeepVel),
             Toggle("Make Spawned Vehicles Indestructible", "", &g_feat.spIndestructible),
             Divider("Spawned Vehicles"),
             Dyn("List Of Spawned Vehicles", GenSpawned),
             Toggle("Map Markers On Spawned Vehicles", "Shows your spawned vehicles on your map (only you see the markers).", &g_feat.vehMarkers),
             Action("Delete All Spawned Vehicles", "", VehDeleteAllSpawned),
         })
        spawner.push_back(std::move(x));

    return List("Vehicle", {
        List("Spawner", std::move(spawner), "Every vehicle from your loaded mods, by type and then by mod."),
        List("Paint & Parts", {
            Dyn("Paint", GenPaint, 0, "The paint schemes the vehicle's config offers."),
            Dyn("Parts", GenParts, 0, "Select a part to add or remove it."),
        }),
        List("Handling & Cargo", {
            Action("Air Brake", "Helicopters and VTOLs stop dead in the air.", VehAirBrake),
            Toggle("Never Flip", "If the land vehicle you're in rolls onto its side or roof while slow, it's set back on its wheels.", &g_feat.neverFlip),
        }),
        Divider("Current Vehicle"),
        Action("Fix Vehicle", "Repairs, refuels and rearms.", VehFix),
        Toggle("Indestructible", "Whatever vehicle you're in can't be damaged.", &g_feat.vehGod),
        Toggle("Infinite Fuel", "Keeps the vehicle you're in fuelled.", &g_feat.vehFuel),
        Toggle("Super Drive", "Hold forward to accelerate far beyond the vehicle's normal top speed (land vehicles you drive).", &g_feat.superDrive),
        Slider("Super Drive Acceleration", "Extra acceleration in m/s².", &g_feat.superDriveAccel, 5.0f, 100.0f, 5.0f),
        Action("Boost", "Instantly adds 30 m/s of forward speed.", VehBoost),
        Action("Turn Vehicle Upright", "", VehUpright),
        Action("Toggle Engine On/Off", "", VehEngine),
        Action("Lock/Unlock Doors", "", VehLockToggle),
        Toggle("Invisibility", "Hides the vehicle you're in from everyone.", &g_feat.vehInvisible),
        Toggle("Auto Countermeasures", "When a missile is fired at the vehicle you're in, its flares or chaff go out automatically.", &g_feat.autoCM),
        Toggle("Missiles Always Miss", "With Auto Countermeasures on, locked missiles fired at you lose their lock.", &g_feat.cmSpoof),
        Toggle("Lock-On Warning", "Beeps when something locks onto the vehicle you're in, and again if it fires.", &g_feat.lockWarn),
        Toggle("Auto Repair", "Fixes the vehicle you're in about once a second.", &g_feat.autoRepair),
        Toggle("Instant Reload", "Vehicle weapons you fire have no delay between shots.", &g_feat.instantReload),
        Toggle("Ammo Regen", "Rearms the vehicle you're in every 3 seconds.", &g_feat.ammoRegen),
        Action("Unlimited Cargo Space", "Lets the vehicle hold any amount of cargo.", VehUnlimitedCargo),
        Action("Empty Cargo", "Deletes everything in the vehicle's inventory.", VehEmptyCargo),
        Action("Unlock Vehicle I'm Looking At", "", VehUnlockLooking),
        Divider("Saved Vehicle"),
        Action("Save This Vehicle", "Remembers the vehicle so you can call it back from anywhere.", VehSave),
        Action("Bring Saved Vehicle", "Moves your saved vehicle next to you, if nobody is in it.", VehBringSaved),
        Action("Teleport Into Saved Vehicle", "", VehIntoSaved),
        Divider("Other"),
        Action("Enter Nearest Vehicle", "Gets you into the closest vehicle within 50 m with a free seat.", VehEnterNearest),
        Action("Teleport Into Last Vehicle", "", VehIntoLast),
        Action("Destroy", "", VehDestroy),
        Action("Delete", "Deletes the vehicle.", VehDelete),
    });
}

static Node BuildRoot() {
    return List("HAMON", {
        List("Self", {
            List("Movement", {
                Toggle("Levitation", "Fly freely: movement keys move you where you look, sprint is 3x. No damage while on.", &g_feat.levitate),
                Slider("Levitation Speed", "Metres per second.", &g_feat.levSpeed, 1.0f, 100.0f, 1.0f),
                Slider("Super Run", "Animation speed multiplier for your unit. 1.0 is normal.", &g_feat.superRun, 1.0f, 3.0f, 0.1f),
            }),
            List("Appearance", {
                Action("Open Arsenal", "Full arsenal with every item from your loaded mods (ACE Arsenal when ACE is loaded).", SelfArsenal),
                Toggle("Invisibility", "Hides your unit from everyone, including yourself.", &g_feat.invisible),
            }),
            List("Weapons", {
                Action("Fill All Ammo", "Refills your loaded magazines and adds 3 spares for each weapon.", SelfFillAllAmmo),
                Toggle("Infinite Ammo", "Your current magazine is kept full every frame.", &g_feat.infAmmo),
                Toggle("No Recoil",     "Weapon recoil kept at zero.",  &g_feat.noRecoil),
                Toggle("No Sway",       "Weapon sway removed.",         &g_feat.noSway),
                Toggle("Explosive Hits", "Your bullets explode where they land.", &g_feat.explosive),
                Select("Explosion Type", "", &g_feat.explosionType, kExplosionOpts, 4),
                Toggle("Rapid Fire", "No delay between shots on foot (vehicle weapons: Vehicle > Instant Reload).", &g_feat.rapidFire),
                Toggle("Flat Ballistics", "Your bullets fly dead straight at full speed: no drop, no slowdown.", &g_feat.flat),
                Divider("One-Hit Kill"),
                Toggle("One-Hit Kill", "Whatever your bullets hit dies or is destroyed. Never affects players or vehicles with players inside.", &g_feat.ohk),
                Select("One-Hit Kill Targets", "Everything also flattens buildings, walls and trees you shoot.", &g_feat.ohkMode, kOhkOpts, 3),
                Divider("Ammo Swap"),
                Toggle("Ammo Swap", "Replaces every shot you fire on foot with the ammo below. Careful up close with the big stuff.", &g_feat.ammoSwap),
                Select("Swap To", "", &g_feat.swapType, kSwapOpts, 6),
                Divider("Other"),
                Toggle("Teleport Gun", "Teleports you to wherever your shots land.", &g_feat.tpGun),
                List("Guided Missile", {
                    Action("Launch Missile", "Spawn the selected missile and fire it where you look (closes the menu).", ActMissile),
                    Select("Missile Type", "", &g_feat.missileType, kMissileOpts, 4),
                    Slider("Missile Speed", "Launch speed in m/s.", &g_feat.missileSpeed, 50.0f, 400.0f, 10.0f),
                }),
            }),
            List("Stealth", {
                Toggle("Quiet Shots",   "For 2 s after you fire, enemies within 1 km that haven't clearly seen you forget where you are.", &g_feat.quietShots),
                Toggle("Spotted Alert", "Tells you when an enemy group notices you.", &g_feat.spottedAlert),
            }),
            List("Night Vision", {
                Toggle("Hamon NVGs",    "Puts on the grey ENVG-II (all thermal palettes with Hamon's config loaded). Your own goggles come back when off.", &g_feat.hamonNvg),
                Select("NV Colour",     "Tint for night vision on any goggles (needs ACE).", &g_feat.nvColour, kNvOpts, 10),
                Toggle("Perfect Image", "As clear as ACE night vision gets: no grain, blur or fog (needs ACE).", &g_feat.nvPerfect),
            }),
            List("Bodyguards", {
                Slider("Count", "How many to spawn.", &g_feat.bgCount, 1.0f, 8.0f, 1.0f),
                Action("Spawn", "Spawns bodyguards in your group, wearing your loadout.", SelfBgSpawn),
                Toggle("Immortality", "Applies to current and future bodyguards.", &g_feat.bgGod),
                Action("Teleport To Me", "", SelfBgTeleport),
                Action("Delete All Bodyguards", "", SelfBgDelete),
            }),
            List("Squad", {
                Action("Recruit Crosshair AI", "Adds the AI soldier you're looking at to your group.", SelfSquadRecruitCrosshair),
                Action("Recruit Nearest Friendly AI", "The closest friendly AI within 200 m that isn't in your group.", SelfSquadRecruitNearest),
                Action("Dismiss Crosshair AI", "", SelfSquadDismissCrosshair),
                Action("Dismiss All AI", "Moves every AI in your group into a group of their own.", SelfSquadDismissAll),
                Select("Role", "", &g_feat.squadRole, kRoleOpts, 5),
                Action("Spawn Soldier", "Spawns a vanilla soldier of your side in that role, in your group.", SelfSquadSpawn),
                Toggle("Squad Immortality", "AI in your group can't be damaged, including ones that join later.", &g_feat.squadGod),
                Toggle("Squad Infinite Ammo", "Tops up your AI's ammo every 5 seconds.", &g_feat.squadAmmo),
                Action("Heal Squad", "", SelfSquadHeal),
                Action("Bring Squad To Me", "Teleports your AI (on foot) next to you.", SelfSquadBring),
                Action("Control Crosshair AI", "Take direct control of the AI you're looking at (or a vehicle's commander).", SelfPossessCrosshair),
                Action("Return To My Body", "", SelfPossessReturn),
                Toggle("Protect My Body While Away", "Your own unit can't be damaged while you control an AI.", &g_feat.possessProtect),
            }),
            List("Team", {
                Action("Ping Crosshair", "Marks what you're aiming at on the map for 60 s and says it in side chat.", SelfTeamPing),
                Action("Clear My Pings", "", SelfTeamClearPings),
                Action("Revive & Heal Everyone", "Wakes up and heals every player and your AI squad.", SelfTeamReviveAll),
            }),
            List("Loot & Loadout", {
                Slider("Loot Radius", "Metres around you that mass loot reaches.", &g_feat.lootRadius, 10.0f, 5000.0f, 50.0f),
                Toggle("Take Clothing Too", "Also takes uniforms, vests, headgear, goggles and backpacks.", &g_feat.lootClothing),
                Action("Loot Into Backpack", "Takes everything from bodies and dropped gear near you (gives you a Carryall if needed).", SelfLootBackpack),
                Action("Loot Into Vehicle", "Same, into the vehicle you're in (or your last one, or the one you're looking at).", SelfLootVehicle),
                Action("Loot Into New Crate", "Same, into a new supply crate in front of you.", SelfLootCrate),
                Action("Loot Into Arsenal", "Same, straight into Antistasi's faction arsenal through Antistasi's own transfer.", SelfLootArsenal),
                List("Load Preset", {
                    Action("Load Preset 1", "", ActPresetLoad<0>), Action("Load Preset 2", "", ActPresetLoad<1>),
                    Action("Load Preset 3", "", ActPresetLoad<2>), Action("Load Preset 4", "", ActPresetLoad<3>),
                    Action("Load Preset 5", "", ActPresetLoad<4>),
                }),
                List("Save Current Loadout To", {
                    Action("Preset 1", "", ActPresetSave<0>), Action("Preset 2", "", ActPresetSave<1>),
                    Action("Preset 3", "", ActPresetSave<2>), Action("Preset 4", "", ActPresetSave<3>),
                    Action("Preset 5", "", ActPresetSave<4>),
                }),
                Toggle("Keep Loadout After Respawn", "You respawn with whatever you had when you died.", &g_feat.keepLoadout),
                Toggle("Death Marker", "Marks where you last died on your map (only you see it).", &g_feat.deathMarker),
                Action("Restore Death Loadout", "Puts your loadout back to what you had when you last died.", SelfRestoreDeathLoadout),
                Select("Crate", "Arsenal Crate: a crate with the full arsenal on it (ACE or BIS).", &g_feat.crateType, kCrateOpts, 5),
                Action("Spawn Crate", "Spawns the chosen crate in front of you.", SelfSpawnCrate),
            }),
            Action("Arsenal",            "Full arsenal with every item from your loaded mods (ACE Arsenal when ACE is loaded).", SelfArsenal),
            Action("Faction Arsenal",    "Opens Antistasi's faction arsenal from anywhere (only unlocked items, like at HQ).", SelfFactionArsenal),
            Toggle("Immortality",        "You can't be damaged.",                 &g_feat.immortal),
            Toggle("Auto Heal",          "Heals you whenever you're hurt.",       &g_feat.autoHeal),
            Action("Refill Health",      "Fully heals you.",                      ActHeal),
            Toggle("Infinite Stamina",   "Never get tired.",                      &g_feat.stamina),
            Toggle("No G-Force Effects", "No G blackout/redout (ACE) and no camera shake while flying.", &g_feat.noG),
            Toggle("Ignored By Enemies", "Enemy AI won't target you (captive).",  &g_feat.captive),
            Action("Suicide",            "Kills your unit.",                      ActSuicide),
        }),
        BuildVehicle(),
        List("World", {
            Toggle("Enemy ESP", "A dot over every enemy in range, through walls. Allies, civilians and captives are left out.", &g_feat.espEnemies),
            Slider("ESP Range", "Metres.", &g_feat.espRange, 100.0f, 3000.0f, 100.0f),
            Toggle("Unit Radar", "Top-down radar of every unit, read from memory.", &s_radar),
            Slider("Radar Range", "Metres shown to the radar edge.", &s_radarRange, 50.0f, 1000.0f, 50.0f),
        }),
        List("Game",    {Info("(fn_tabgame.sqf)",    "Not ported yet.", nullptr)}),
        List("Debug", {
            Action("Restart Native Features", "After an error stopped them (the header says so). Check hamon.log for what failed.", FeaturesRestart),
            List("Damage", {
                Info("Engine allows damage", "isDamageAllowed player.", InfoDmg<0>),
                Info("ACE allows damage", "ace_medical_allowDamage on your unit; ACE ignores every hit while it's false.", InfoDmg<1>),
                Info("Blocked by", "Native features currently blocking your damage.", InfoDmg<2>),
                Info("State", "", InfoDmg<3>),
                Action("Write Damage State To Log", "Every damage/medical/status variable on your unit, into hamon.log.", FeaturesLogDamageState),
            }),
            List("Via command handlers", {
                Info("time",          "Mission time.",   InfoTime),
                Info("diag_tickTime", "Engine tick.",    InfoTick),
                Info("typeOf player", "Player class.",   InfoClass),
                Action("Send systemChat test", "Fire a chat line natively.", ActChat),
            }),
            List("Direct memory (no handler)", {
                Info("player entity", "Raw entity pointer, read from memory.",            InfoEntity),
                Info("velocity",      "Vec3 read from the entity struct, no command.",    InfoVel),
            }),
        }),
    });
}

// ---- navigation state ----
struct Frame { const Node* list; int cursor = 0; int scroll = 0; };

static bool                 s_init    = false;
static bool                 s_visible = false;
static ID3D11Device*        s_device  = nullptr;
static ID3D11DeviceContext* s_context = nullptr;
static HWND                 s_wnd     = nullptr;
static WNDPROC              s_oldProc = nullptr;
static ImFont*              s_font    = nullptr;
static Node                 s_root;
static int                  s_tab     = 0;     // index into s_root.children
static std::vector<Frame>   s_nav;             // s_nav[0] = current tab's list; deeper = submenus

static Frame& Top() { return s_nav.back(); }
static const Node& CurList() { return *Top().list; }

static void SwitchTab(int t) {
    s_tab = (t + (int)s_root.children.size()) % (int)s_root.children.size();
    s_nav.assign(1, Frame{&s_root.children[s_tab]});
}

// Move the cursor by dir, skipping dividers (wraps around).
static int Step(const Node& list, int cur, int dir) {
    int n = (int)list.children.size();
    for (int k = 0; k < n; ++k) {
        cur = (cur + dir + n) % n;
        if (list.children[cur].kind != Kind::Divider) return cur;
    }
    return cur;
}
static int FirstItem(const Node& list) {
    int n = (int)list.children.size();
    for (int i = 0; i < n; ++i) if (list.children[i].kind != Kind::Divider) return i;
    return 0;
}

// Dynamic lists are rebuilt on entry. Only the list being entered is rebuilt; no frame points
// into its children at that moment (its own frame isn't pushed yet, deeper ones are gone).
static void Regen(const Node& list) {
    if (list.gen) list.gen(const_cast<Node&>(list));
}
static void Descend(const Node& list) {
    Regen(list);
    s_nav.push_back(Frame{&list});
    Top().cursor = FirstItem(list);
}
static void Back() { if (s_nav.size() > 1) s_nav.pop_back(); }

static bool s_pendingBackRefresh = false;
void OverlayBackRefresh() { s_pendingBackRefresh = true; }

// Runs at the start of the next key poll, so the action that asked for it has returned
// (rebuilding frees the node it was called from).
static void DoBackRefresh() {
    if (!s_pendingBackRefresh) return;
    s_pendingBackRefresh = false;
    if (s_nav.size() > 1) s_nav.pop_back();
    const Node& list = *Top().list;
    if (!list.gen || s_nav.size() < 2) return;   // a tab root is never dynamic
    Regen(list);
    int n = (int)list.children.size();
    Frame& fr = Top();
    if (fr.cursor >= n) fr.cursor = n ? n - 1 : 0;
    if (n && list.children[fr.cursor].kind == Kind::Divider) fr.cursor = Step(list, fr.cursor, 1);
}

// ---- ImGui / D3D ----

static LRESULT CALLBACK HookedWndProc(HWND h, UINT msg, WPARAM w, LPARAM l) {
    if (s_visible) {
        ImGui_ImplWin32_WndProcHandler(h, msg, w, l);
        switch (msg) {
            case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK:
            case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_MBUTTONDOWN: case WM_MBUTTONUP:
            case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL:
            case WM_KEYDOWN: case WM_KEYUP: case WM_CHAR: case WM_SYSKEYDOWN: case WM_SYSKEYUP:
                return TRUE;
            default: break;
        }
    }
    return CallWindowProcW(s_oldProc, h, msg, w, l);
}

static bool Init(IDXGISwapChain* sc) {
    if (FAILED(sc->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&s_device)))) {
        Log("overlay: GetDevice failed"); return false;
    }
    s_device->GetImmediateContext(&s_context);
    DXGI_SWAP_CHAIN_DESC d = {};
    sc->GetDesc(&d);
    s_wnd = d.OutputWindow;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.MouseDrawCursor = false;   // keyboard-only navigation; never show a cursor
    float px = design::FONT_ROW * (d.BufferDesc.Height / 1080.0f);
    ImFontConfig cfg;
    cfg.OversampleH = 3;
    cfg.OversampleV = 2;
    s_font = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", px, &cfg);
    if (!s_font) s_font = io.Fonts->AddFontDefault();

    if (!ImGui_ImplWin32_Init(s_wnd) || !ImGui_ImplDX11_Init(s_device, s_context)) {
        Log("overlay: ImGui backend init failed"); return false;
    }
    s_oldProc = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrW(s_wnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&HookedWndProc)));
    s_root = BuildRoot();
    SwitchTab(0);
    Log("overlay: ImGui %s ready, window %p, font %.0fpx", IMGUI_VERSION, s_wnd, px);
    s_init = true;
    return true;
}

static void Text(ImDrawList* dl, float sz, ImVec2 p, ImU32 col, const char* t) { dl->AddText(s_font, sz, p, col, t); }
static void TextR(ImDrawList* dl, float sz, float rx, float y, ImU32 col, const char* t) {
    ImVec2 ts = s_font->CalcTextSizeA(sz, FLT_MAX, 0, t);
    dl->AddText(s_font, sz, ImVec2(rx - ts.x, y), col, t);
}

static void DrawCheck(ImDrawList* dl, float x2, float cy, float s, bool on, ImU32 col) {
    float sz = 20.0f * s, x1 = x2 - sz, y1 = cy - sz * 0.5f, y2 = cy + sz * 0.5f;
    dl->AddRect(ImVec2(x1, y1), ImVec2(x2, y2), col, 3.0f * s, 0, 2.0f * s);
    if (on) {
        ImVec2 a(x1 + sz * 0.22f, y1 + sz * 0.52f), b(x1 + sz * 0.42f, y2 - sz * 0.24f), c(x2 - sz * 0.2f, y1 + sz * 0.26f);
        dl->AddLine(a, b, col, 2.5f * s);
        dl->AddLine(b, c, col, 2.5f * s);
    }
}
static void DrawChevron(ImDrawList* dl, float x2, float cy, float s, ImU32 col) {
    float w = 8.0f * s, h = 16.0f * s;
    ImVec2 pts[3] = {ImVec2(x2 - w, cy - h * 0.5f), ImVec2(x2, cy), ImVec2(x2 - w, cy + h * 0.5f)};
    dl->AddPolyline(pts, 3, col, 0, 3.0f * s);
}

static void SetVisible(bool v) {
    s_visible = v;
    Log("menu %s", v ? "opened" : "closed");
}

static void Nudge(const Node& r, int dir) {
    if (r.kind != Kind::Slider || !r.f) return;
    float v = *r.f + dir * r.fstep;
    v = std::round(v / r.fstep) * r.fstep;
    *r.f = std::clamp(v, r.fmin, r.fmax);
    FeaturesApply();
}

static void Cycle(const Node& r, int dir) {
    if (r.kind != Kind::Select || !r.iv || r.optCount <= 0) return;
    *r.iv = (*r.iv + dir + r.optCount) % r.optCount;
}

static void Activate(const Node& r) {
    switch (r.kind) {
        case Kind::List:   Descend(r); break;
        case Kind::Toggle: if (r.b) { *r.b = !*r.b; FeaturesApply(); } break;
        case Kind::Action:
            if (r.action) r.action();
            else if (r.actionArg) r.actionArg(r.arg);
            break;
        default: break;
    }
}

// Keys polled directly (GetAsyncKeyState), like Stand; hold to repeat after 400 ms, then 75 ms.
struct KeyState { bool down = false; ULONGLONG next = 0; };
static bool KeyHit(std::initializer_list<int> vks, KeyState& st, bool repeat) {
    bool down = false;
    for (int vk : vks) down |= (GetAsyncKeyState(vk) & 0x8000) != 0;
    ULONGLONG now = GetTickCount64();
    if (!down) { st.down = false; return false; }
    if (!st.down) { st.down = true; st.next = now + 400; return true; }
    if (repeat && now >= st.next) { st.next = now + 75; return true; }
    return false;
}

void OverlayPollKeys(bool focused) {
    static KeyState kOpen, kRootUp, kRootDown, kUp, kDown, kLeft, kRight, kClick, kBack;
    if (!s_init || !focused) return;
    if (KeyHit({VK_F4, VK_ADD}, kOpen, false)) SetVisible(!s_visible);
    if (!s_visible) return;
    DoBackRefresh();

    // Each binding lists the Num-Lock-on key and its Num-Lock-off equivalent, so the numpad
    // works either way (Num7=Home, Num1=End, Num5=Clear, Num0=Insert when Num Lock is off).
    if (KeyHit({VK_RSHIFT, VK_NUMPAD7, VK_HOME}, kRootUp, true))     { SwitchTab(s_tab - 1); return; }
    if (KeyHit({VK_RCONTROL, VK_NUMPAD1, VK_END}, kRootDown, true)) { SwitchTab(s_tab + 1); return; }

    Frame& fr = Top();
    int n = (int)CurList().children.size();
    if (n > 0) {
        if (KeyHit({VK_DOWN, VK_NUMPAD2}, kDown, true)) fr.cursor = Step(CurList(), fr.cursor, +1);
        if (KeyHit({VK_UP, VK_NUMPAD8}, kUp, true))     fr.cursor = Step(CurList(), fr.cursor, -1);
        const Node& item = CurList().children[fr.cursor];
        if (KeyHit({VK_RIGHT, VK_NUMPAD6}, kRight, true)) {
            if (item.kind == Kind::Slider) Nudge(item, +1);
            else if (item.kind == Kind::Select) Cycle(item, +1);
            else if (item.kind == Kind::List) Descend(item);
        }
        if (KeyHit({VK_LEFT, VK_NUMPAD4}, kLeft, true)) {
            if (item.kind == Kind::Slider) Nudge(item, -1);
            else if (item.kind == Kind::Select) Cycle(item, -1);
            else Back();
        }
        if (KeyHit({VK_RETURN, VK_NUMPAD5, VK_CLEAR}, kClick, false)) Activate(item);
    } else {
        KeyHit({VK_LEFT, VK_NUMPAD4}, kLeft, true) && (Back(), true);
    }
    if (KeyHit({VK_BACK, VK_NUMPAD0, VK_INSERT}, kBack, false)) Back();
}

static const char* RowValue(const Node& r, char* buf, size_t n) {
    if (r.kind == Kind::Slider) {
        snprintf(buf, n, r.fstep >= 1.0f ? "< %.0f >" : "< %.1f >", r.f ? *r.f : 0.0f);
        return buf;
    }
    if (r.kind == Kind::Info)   return r.info ? r.info() : "";
    if (r.kind == Kind::Select && r.iv && r.opts && r.optCount > 0) {
        int i = *r.iv < 0 ? 0 : (*r.iv >= r.optCount ? r.optCount - 1 : *r.iv);
        snprintf(buf, n, "< %s >", r.opts[i]);
        return buf;
    }
    return "";
}

static void DrawMenu() {
    using namespace design;
    ImGuiIO& io = ImGui::GetIO();
    float W = io.DisplaySize.x, H = io.DisplaySize.y, s, offX = 0, offY = 0;
    if (W / H >= 16.0f / 9.0f) { s = H / 1080.0f; offX = (W - 1920.0f * s) * 0.5f; }
    else                       { s = W / 1920.0f; offY = (H - 1080.0f * s) * 0.5f; }
    float tabW = TAB_W * s, cmdW = CMD_W * s, rowH = ROW_H * s, scroll = SCROLLBAR_W * s;
    float hdrH = HEADER_H * s, gap = SPACER * s, fRow = FONT_ROW * s, fHdr = FONT_HDR * s;

    int nTabs = (int)s_root.children.size();
    Frame& fr = Top();
    const auto& items = CurList().children;
    int n = (int)items.size();
    if (fr.cursor >= n) fr.cursor = n ? n - 1 : 0;
    int visible = n < ROWS ? n : ROWS;
    if (fr.cursor < fr.scroll) fr.scroll = fr.cursor;
    if (fr.cursor >= fr.scroll + visible) fr.scroll = fr.cursor - visible + 1;

    float listH = rowH * (visible ? visible : 1);
    float menuW = tabW + gap + cmdW;
    float ox = offX + ORIGIN_X * s, oy = offY + ORIGIN_Y * s;
    float ty0 = oy + hdrH + gap;

    ImDrawList* dl = ImGui::GetForegroundDrawList();
    auto vcentre = [&](float boxH, float font) { return (boxH - font) * 0.5f; };

    // address bar: breadcrumb left, counter right
    dl->AddRectFilled(ImVec2(ox, oy), ImVec2(ox + menuW, oy + hdrH), ACCENT);
    std::string path = "HAMON";
    for (const Frame& f : s_nav) { path += " / "; path += f.list->name; }
    if (FeaturesStopped()) path += "   [FEATURES STOPPED: Debug > Restart]";
    Text(dl, fHdr, ImVec2(ox + 6 * s, oy + vcentre(hdrH, fHdr)), TEXT_SEL, path.c_str());
    char cnt[24]; snprintf(cnt, sizeof cnt, "%d/%d", n ? fr.cursor + 1 : 0, n);
    TextR(dl, fHdr, ox + menuW - 6 * s, oy + vcentre(hdrH, fHdr), TEXT_SEL, cnt);

    // left tab column (root children)
    for (int i = 0; i < nTabs; ++i) {
        float yy = ty0 + i * rowH;
        bool act = i == s_tab;
        dl->AddRectFilled(ImVec2(ox, yy), ImVec2(ox + tabW, yy + rowH), act ? ACCENT : LIST_BG);
        Text(dl, fRow, ImVec2(ox + 6 * s, yy + vcentre(rowH, fRow)), act ? TEXT_SEL : TEXT, s_root.children[i].name.c_str());
    }

    // current list
    float lx = ox + tabW + gap;
    dl->AddRectFilled(ImVec2(lx, ty0), ImVec2(lx + cmdW, ty0 + listH), LIST_BG);
    char vbuf[64];
    for (int vi = 0; vi < visible; ++vi) {
        int i = fr.scroll + vi;
        if (i >= n) break;
        const Node& r = items[i];
        float ry = ty0 + vi * rowH;
        if (r.kind == Kind::Divider) {   // section label, centred and dim; the cursor skips it
            ImVec2 ts = s_font->CalcTextSizeA(fRow * 0.8f, FLT_MAX, 0, r.name.c_str());
            Text(dl, fRow * 0.8f, ImVec2(lx + (cmdW - ts.x) * 0.5f, ry + vcentre(rowH, fRow * 0.8f)), TEXT_DIM, r.name.c_str());
            continue;
        }
        bool sel = i == fr.cursor;
        if (sel) dl->AddRectFilled(ImVec2(lx, ry), ImVec2(lx + cmdW, ry + rowH), ACCENT);
        ImU32 tcol = (r.kind == Kind::Info && !sel) ? TEXT_DIM : (sel ? TEXT_SEL : TEXT);
        Text(dl, fRow, ImVec2(lx + 6 * s, ry + vcentre(rowH, fRow)), tcol, r.name.c_str());
        float rightX = lx + cmdW - 6 * s - (n > visible ? scroll : 0);
        ImU32 vcol = sel ? TEXT_SEL : TEXT;
        if (r.kind == Kind::Toggle)    DrawCheck(dl, rightX, ry + rowH * 0.5f, s, r.b && *r.b, vcol);
        else if (r.kind == Kind::List) DrawChevron(dl, rightX - 2 * s, ry + rowH * 0.5f, s, vcol);
        else { const char* val = RowValue(r, vbuf, sizeof vbuf); if (val[0]) TextR(dl, fRow, rightX, ry + vcentre(rowH, fRow), vcol, val); }
    }

    // scrollbar
    if (n > visible) {
        float sx = lx + cmdW - scroll;
        dl->AddRectFilled(ImVec2(sx, ty0), ImVec2(sx + scroll, ty0 + listH), IM_COL32(0, 0, 0, 120));
        dl->AddRectFilled(ImVec2(sx, ty0 + listH * fr.scroll / n), ImVec2(sx + scroll, ty0 + listH * (fr.scroll + visible) / n), ACCENT);
    }

}

// ---- notifications (Hamon fn_notify: Stand-style toast, top-left, 4 s) ----
struct Toast { std::string text; ULONGLONG until; };
static std::vector<Toast> s_toasts;

void Notify(const char* fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    Log("notify: %s", buf);
    s_toasts.push_back({buf, GetTickCount64() + 4000});
    if (s_toasts.size() > 5) s_toasts.erase(s_toasts.begin());
}

void OverlayClose() { if (s_visible) SetVisible(false); }

static void DrawToasts() {
    using namespace design;
    ULONGLONG now = GetTickCount64();
    s_toasts.erase(std::remove_if(s_toasts.begin(), s_toasts.end(), [&](const Toast& t) { return now >= t.until; }),
                   s_toasts.end());
    if (s_toasts.empty()) return;
    ImGuiIO& io = ImGui::GetIO();
    float s = io.DisplaySize.y / 1080.0f;
    float w = 340 * s, h = 64 * s, x = 20 * s;
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    for (size_t i = 0; i < s_toasts.size(); ++i) {
        const Toast& t = s_toasts[i];
        float left = static_cast<float>(t.until - now) / 500.0f;     // fade over the last 0.5 s
        float a = left < 1.0f ? left : 1.0f;
        float y = 20 * s + static_cast<float>(i) * 72 * s;
        auto alpha = [&](ImU32 c, float k) { return (c & 0x00FFFFFF) | (static_cast<ImU32>(((c >> 24) & 0xFF) * k) << 24); };
        dl->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), alpha(IM_COL32(0, 0, 0, 190), a));
        dl->AddRectFilled(ImVec2(x - 4 * s, y), ImVec2(x, y + h), alpha(ACCENT, a));
        dl->AddText(s_font, 18 * s, ImVec2(x + 10 * s, y + 6 * s), alpha(TEXT_SEL, a), "Hamon");
        dl->AddText(s_font, 16 * s, ImVec2(x + 10 * s, y + 32 * s), alpha(TEXT, a), t.text.c_str(), nullptr, w - 20 * s);
    }
}

// Top-down radar: player at centre, north up, a dot per unit from its east/north offset.
static void DrawRadar() {
    using namespace design;
    ImGuiIO& io = ImGui::GetIO();
    float s = io.DisplaySize.y / 1080.0f;
    float r = 150.0f * s;                       // radar radius in pixels
    float cx = 40.0f * s + r, cy = io.DisplaySize.y * 0.5f;
    ImDrawList* dl = ImGui::GetForegroundDrawList();

    dl->AddRectFilled(ImVec2(cx - r, cy - r), ImVec2(cx + r, cy + r), IM_COL32(0, 0, 0, 120));
    dl->AddRect(ImVec2(cx - r, cy - r), ImVec2(cx + r, cy + r), ACCENT, 0, 0, 1.5f * s);
    dl->AddLine(ImVec2(cx - r, cy), ImVec2(cx + r, cy), IM_COL32(255, 255, 255, 40));
    dl->AddLine(ImVec2(cx, cy - r), ImVec2(cx, cy + r), IM_COL32(255, 255, 255, 40));
    dl->AddText(s_font, 14.0f * s, ImVec2(cx - 4 * s, cy - r + 2 * s), TEXT_DIM, "N");

    static float pts[512 * 2];
    int n = SafeEspPoints(pts, 512);
    float range = s_radarRange > 1.0f ? s_radarRange : 1.0f;
    for (int i = 0; i < n; ++i) {
        float east = pts[i * 2], north = pts[i * 2 + 1];
        float px = cx + east / range * r;       // east -> right
        float py = cy - north / range * r;      // north -> up
        if (px < cx - r || px > cx + r || py < cy - r || py > cy + r) continue;
        dl->AddCircleFilled(ImVec2(px, py), 3.0f * s, IM_COL32(255, 60, 60, 255));
    }
    dl->AddCircleFilled(ImVec2(cx, cy), 3.5f * s, TEXT_SEL);   // player
    char lbl[48]; snprintf(lbl, sizeof lbl, "RADAR  %d units  %.0fm", n, range);
    dl->AddText(s_font, 14.0f * s, ImVec2(cx - r, cy + r + 2 * s), TEXT_DIM, lbl);
}

// Enemy ESP: a red dot over each hostile unit's head, distance underneath.
static void DrawEsp() {
    using namespace design;
    const std::vector<EspDot>& dots = EspDots();
    if (dots.empty()) return;
    ImGuiIO& io = ImGui::GetIO();
    float W = io.DisplaySize.x, H = io.DisplaySize.y, s = H / 1080.0f;
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    for (const EspDot& d : dots) {
        ImVec2 c(d.nx * W, d.ny * H);
        float r = (d.dist < 100.0f ? 5.0f : 4.0f) * s;
        dl->AddCircleFilled(c, r + 1.5f * s, IM_COL32(0, 0, 0, 170));
        dl->AddCircleFilled(c, r, IM_COL32(255, 40, 40, 255));
        char t[16];
        snprintf(t, sizeof t, "%.0fm", d.dist);
        float fs = 13.0f * s;
        ImVec2 ts = s_font->CalcTextSizeA(fs, FLT_MAX, 0, t);
        dl->AddText(s_font, fs, ImVec2(c.x - ts.x * 0.5f + 1, c.y + r + 2 * s + 1), IM_COL32(0, 0, 0, 200), t);
        dl->AddText(s_font, fs, ImVec2(c.x - ts.x * 0.5f, c.y + r + 2 * s), IM_COL32(255, 210, 210, 255), t);
    }
}

bool OverlayVisible() { return s_visible; }

void OverlayRender(IDXGISwapChain* sc) {
    if (!s_init && !Init(sc)) return;
    if (!s_visible && !s_radar && s_toasts.empty() && EspDots().empty()) return;

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    DrawEsp();
    if (s_radar) DrawRadar();
    DrawToasts();
    if (s_visible) DrawMenu();
    ImGui::Render();

    ID3D11Texture2D* backbuffer = nullptr;
    if (SUCCEEDED(sc->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&backbuffer))) && backbuffer) {
        ID3D11RenderTargetView* rtv = nullptr;
        if (SUCCEEDED(s_device->CreateRenderTargetView(backbuffer, nullptr, &rtv)) && rtv) {
            s_context->OMSetRenderTargets(1, &rtv, nullptr);
            ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
            rtv->Release();
        }
        backbuffer->Release();
    }
}

void OverlayShutdown() {
    if (!s_init) return;
    if (s_wnd && s_oldProc)
        SetWindowLongPtrW(s_wnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(s_oldProc));
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    if (s_context) { s_context->Release(); s_context = nullptr; }
    if (s_device)  { s_device->Release();  s_device = nullptr; }
    s_init = false;
    Log("overlay: shut down");
}

}  // namespace hamon
