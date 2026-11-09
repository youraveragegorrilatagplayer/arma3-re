#include "weapons.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "engine_util.hpp"
#include "features.hpp"
#include "log.hpp"

namespace hamon {
namespace {

using namespace eu;

const char* const kExplosion[] = {"HelicopterExploSmall", "HelicopterExploBig", "GrenadeHand", "Bo_GBU12_LGB"};
const char* const kSwapAmmo[]  = {"B_30mm_HE", "B_30mm_APFSDS", "Sh_120mm_HE", "Sh_120mm_APFSDS", "G_40mm_HE", "Bo_GBU12_LGB"};
constexpr int kSwapCount = sizeof(kSwapAmmo) / sizeof(kSwapAmmo[0]);

struct Shot {
    GameValue obj;
    float pos[3], vel[3];
    float speed;          // launch speed, kept by Flat Ballistics
    bool  flat;
    ULONGLONG flatUntil, dropAt;
};
struct Pending { float pos[3]; GameValue hit; ULONGLONG at; };   // raycast fallback

struct W {
    std::vector<Shot> shots;
    std::vector<Pending> pending;
    std::string lastMuzzle;
    float lastAmmo = -1.0f;
    bool loggedFallback = false, loggedTracking = false;
};
W& Wx() { static W* w = new W(); return *w; }

GameValue V3(const float v[3]) { return Vec3(v[0], v[1], v[2]); }
float Len(const float v[3]) { return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
bool OnFoot(const GameValue& p) { return IsNullObj(Parent(p)); }
bool AnyShotFeature() { const FeatureState& f = g_feat; return f.explosive || f.flat || f.ohk || f.ammoSwap || f.tpGun; }
GameValue CfgAmmo(const std::string& cls) { return Cfg(Cfg(ConfigFile(), "CfgAmmo"), cls.c_str()); }

// First surface between a and b (ASL): [posASL, normal, object, parentObject, ...], or nil.
GameValue Ray(const float a[3], const float b[3]) {
    GameValue r = Call(c::u_lineIntersectsSurfaces__ARRAY,
                       MakeArray({V3(a), V3(b), Player(), ObjNull(), B(true), N(1.0f), S("FIRE"), S("GEOM")}));
    if (ArrCount(r) == 0) return GameValue();
    GameValue first = ArrAt(r, 0);
    return first;
}
GameValue RayObject(const GameValue& hit) {
    GameValue parent = ArrAt(hit, 3);
    if (!IsNullObj(parent)) return parent;
    GameValue obj = ArrAt(hit, 2);
    return obj;
}

// One-Hit Kill: never players, nor vehicles with a player inside.
void OneHitKill(const GameValue& o) {
    if (IsNullObj(o) || !Alive(o) || IsPlayerUnit(o)) return;
    GameValue crew = Call(c::u_crew__OBJECT, o);
    for (int i = 0, n = ArrCount(crew); i < n; ++i) if (IsPlayerUnit(ArrAt(crew, i))) return;
    bool man = IsKind(o, "CAManBase");
    bool veh = !man && IsKind(o, "AllVehicles");
    int mode = g_feat.ohkMode;
    if (mode == 0 ? man : (mode == 1 ? veh : true)) Call(c::b_setDamage, o, N(1.0f));
}

// Where a shot landed: explosion, kill, teleport.
void Impact(const float pos[3], const GameValue& hitObj) {
    if (g_feat.ohk && !hitObj.IsNil()) OneHitKill(hitObj);
    if (g_feat.explosive) {
        GameValue agl = Call(c::u_ASLToAGL, V3(pos));
        if (ArrF(agl, 2) < 50.0f) {
            int t = std::clamp(g_feat.explosionType, 0, 3);
            Call(c::u_createVehicle__ARRAY, MakeArray({S(kExplosion[t]), agl, MakeArray({}), N(0.0f), S("CAN_COLLIDE")}));
        }
    }
    if (g_feat.tpGun) {
        GameValue me = Call(c::u_vehicle__OBJECT, Player());
        Call(c::b_setVelocity__OBJECT__ARRAY, me, Vec3(0, 0, 0));
        Call(c::b_setPosASL, me, Vec3(pos[0], pos[1], pos[2] + 0.2f));
    }
}

bool IsTracked(const GameValue& o) {
    for (const Shot& s : Wx().shots) if (SameObj(s.obj, o)) return true;
    return false;
}

// Ammo Swap: delete the projectile and fire the chosen ammo from the same spot and heading.
GameValue Swap(const GameValue& p, const GameValue& proj) {
    std::string cls = kSwapAmmo[std::clamp(g_feat.swapType, 0, kSwapCount - 1)];
    float v[3], from[3];
    ToF3(Call(c::u_velocity__OBJECT, proj), v);
    ToF3(Call(c::u_getPosASL__OBJECT, proj), from);
    float len = Len(v);
    if (len < 1.0f) return proj;
    float dir[3] = {v[0] / len, v[1] / len, v[2] / len};
    float speed = CfgNum(CfgAmmo(cls), "typicalSpeed");
    if (speed <= 0.0f) speed = len;
    Call(c::u_deleteVehicle__OBJECT, proj);
    GameValue shot = Call(c::u_createVehicle__ARRAY,
                          MakeArray({S(cls.c_str()), Vec3(0, 0, 1000), MakeArray({}), N(0.0f), S("CAN_COLLIDE")}));
    if (IsNullObj(shot)) return GameValue();
    // Start 2 m out so it doesn't hit you.
    Call(c::b_setPosASL, shot, Vec3(from[0] + dir[0] * 2, from[1] + dir[1] * 2, from[2] + dir[2] * 2));
    Call(c::b_setVectorDir, shot, V3(dir));
    Call(c::b_setVelocity__OBJECT__ARRAY, shot, Vec3(dir[0] * speed, dir[1] * speed, dir[2] * speed));
    Call(c::b_setShotParents, shot, MakeArray({p, p}));   // kills are credited to you
    return shot;
}

void Track(const GameValue& p, GameValue proj, const std::string& ammoCls, ULONGLONG now) {
    std::string cls = ammoCls;
    if (g_feat.ammoSwap && OnFoot(p)) {
        proj = Swap(p, proj);
        if (proj.IsNil()) return;
        cls = kSwapAmmo[std::clamp(g_feat.swapType, 0, kSwapCount - 1)];
    }
    Shot s;
    s.obj = proj;
    ToF3(Call(c::u_getPosASL__OBJECT, proj), s.pos);
    ToF3(Call(c::u_velocity__OBJECT, proj), s.vel);
    s.speed = Len(s.vel);
    std::string sim = CfgText(CfgAmmo(cls), "simulation");
    s.flat = _stricmp(sim.c_str(), "shotBullet") == 0 || _stricmp(sim.c_str(), "shotSpread") == 0;
    s.flatUntil = now + 4000;
    s.dropAt = now + 20000;
    Wx().shots.push_back(std::move(s));
    if (Wx().shots.size() > 64) Wx().shots.erase(Wx().shots.begin());
}

// No projectile found: raycast along your aim, and land the effects after the flight time.
void Fallback(const GameValue& p, const std::string& ammoCls, ULONGLONG now) {
    W& w = Wx();
    if (!(g_feat.explosive || g_feat.ohk || g_feat.tpGun)) return;
    if (!w.loggedFallback) { w.loggedFallback = true; Log("weapons: no projectile found for %s, using a raycast", ammoCls.c_str()); }
    float dir[3], from[3];
    ToF3(Call(c::b_weaponDirection, p, Call(c::u_currentWeapon__OBJECT, p)), dir);
    ToF3(Call(c::u_eyePos__OBJECT, p), from);
    float to[3] = {from[0] + dir[0] * 3000, from[1] + dir[1] * 3000, from[2] + dir[2] * 3000};
    GameValue hit = Ray(from, to);
    if (hit.IsNil()) return;
    Pending pd;
    ToF3(ArrAt(hit, 0), pd.pos);
    pd.hit = RayObject(hit);
    float d[3] = {pd.pos[0] - from[0], pd.pos[1] - from[1], pd.pos[2] - from[2]};
    float speed = CfgNum(CfgAmmo(ammoCls), "typicalSpeed");
    if (speed <= 0.0f) speed = 800.0f;
    pd.at = now + static_cast<ULONGLONG>(Len(d) / speed * 1000.0f);
    w.pending.push_back(std::move(pd));
}

void DetectShots(const GameValue& p, ULONGLONG now) {
    W& w = Wx();
    GameValue muz = Call(c::u_currentMuzzle__OBJECT, p);
    std::string m = muz.AsString();
    float ammo = m.empty() ? -1.0f : Call(c::b_ammo__OBJECT__STRING, p, muz).AsNumber();
    int fired = (!m.empty() && m == w.lastMuzzle && ammo >= 0.0f && ammo < w.lastAmmo)
                    ? static_cast<int>(w.lastAmmo - ammo + 0.5f) : 0;
    w.lastMuzzle = m;
    w.lastAmmo = ammo;
    if (fired <= 0 || !AnyShotFeature()) return;

    std::string mag = Call(c::u_currentMagazine__OBJECT, p).AsString();
    if (mag.empty()) return;
    std::string ammoCls = CfgText(Cfg(Cfg(ConfigFile(), "CfgMagazines"), mag.c_str()), "ammo");
    if (ammoCls.empty()) return;

    GameValue found = Call(c::u_nearestObjects, MakeArray({p, MakeArray({S(ammoCls.c_str())}), N(60.0f)}));
    int got = 0;
    for (int i = 0, n = ArrCount(found); i < n && got < fired; ++i) {
        GameValue o = ArrAt(found, i);
        if (IsTracked(o)) continue;
        GameValue parents = Call(c::u_getShotParents, o);   // [vehicle, instigator]
        if (!SameObj(ArrAt(parents, 0), p) && !SameObj(ArrAt(parents, 1), p)) continue;
        Track(p, o, ammoCls, now);
        ++got;
    }
    if (got > 0 && !w.loggedTracking) { w.loggedTracking = true; Log("weapons: tracking projectiles (%s)", ammoCls.c_str()); }
    if (got == 0) Fallback(p, ammoCls, now);
}

void UpdateShots(ULONGLONG now) {
    W& w = Wx();
    for (size_t i = 0; i < w.shots.size();) {
        Shot& s = w.shots[i];
        if (IsNullObj(s.obj) || !Alive(s.obj)) {
            // Gone: it hit something. Look along its last 0.15 s of travel for the surface.
            float end[3] = {s.pos[0] + s.vel[0] * 0.15f, s.pos[1] + s.vel[1] * 0.15f, s.pos[2] + s.vel[2] * 0.15f};
            GameValue hit = Ray(s.pos, end);
            float at[3] = {s.pos[0], s.pos[1], s.pos[2]};
            GameValue obj;
            if (!hit.IsNil()) { ToF3(ArrAt(hit, 0), at); obj = RayObject(hit); }
            Impact(at, obj);
            w.shots.erase(w.shots.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }
        if (now >= s.dropAt) { w.shots.erase(w.shots.begin() + static_cast<std::ptrdiff_t>(i)); continue; }
        // Flat Ballistics: keep the current heading at the launch speed (no drop, no slowdown).
        ToF3(Call(c::u_velocity__OBJECT, s.obj), s.vel);
        if (g_feat.flat && s.flat && now < s.flatUntil) {
            float len = Len(s.vel);
            if (len > 1.0f) {
                for (float& x : s.vel) x = x / len * s.speed;
                Call(c::b_setVelocity__OBJECT__ARRAY, s.obj, V3(s.vel));
            }
        }
        ToF3(Call(c::u_getPosASL__OBJECT, s.obj), s.pos);
        ++i;
    }
    for (size_t i = 0; i < w.pending.size();) {
        if (now < w.pending[i].at) { ++i; continue; }
        Pending pd = w.pending[i];
        w.pending.erase(w.pending.begin() + static_cast<std::ptrdiff_t>(i));
        Impact(pd.pos, pd.hit);
    }
}

void TickUnsafe() {
    GameValue p = Player();
    if (p.IsNil()) return;
    ULONGLONG now = Now();
    if (Alive(p) && OnFoot(p)) {
        DetectShots(p, now);
        if (g_feat.rapidFire) {
            GameValue muz = Call(c::u_currentMuzzle__OBJECT, p);
            if (NonEmpty(muz)) Call(c::b_setWeaponReloadingTime, p, MakeArray({p, muz, N(0.0f)}));
        }
    } else {
        Wx().lastAmmo = -1.0f;
    }
    UpdateShots(now);
}

}  // namespace

void WeaponsTick() { FeaturesRun(TickUnsafe, "Weapons tick"); }

}  // namespace hamon
