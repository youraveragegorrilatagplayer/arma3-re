#include "esp.hpp"

#include "engine_util.hpp"
#include "features.hpp"

namespace hamon {
namespace {

using namespace eu;

struct E {
    std::vector<GameValue> enemies;   // refreshed every 500 ms
    std::vector<EspDot> dots;         // refreshed every frame
    ULONGLONG listNext = 0;
};
E& Ex() { static E* e = new E(); return *e; }

// Hostile to you: alive, not captive, and your side dislikes theirs.
bool Hostile(const GameValue& u, const GameValue& mySide) {
    if (!Alive(u) || Call(c::u_captive__OBJECT, u).AsBool()) return false;
    GameValue side = Call(c::u_side__GROUP, Call(c::u_group__OBJECT, u));
    return Call(c::b_getFriend, mySide, side).AsNumber() < 0.6f;
}

void RebuildList(const GameValue& p) {
    E& e = Ex();
    e.enemies.clear();
    GameValue mySide = Call(c::u_side__GROUP, Call(c::u_group__OBJECT, p));
    GameValue units = Call(c::n_allUnits);
    float range = g_feat.espRange;
    for (int i = 0, n = ArrCount(units); i < n; ++i) {
        const GameValue& u = ArrAt(units, i);
        if (SameObj(u, p) || IsPlayerUnit(u)) continue;
        if (Dist(p, u) > range || !Hostile(u, mySide)) continue;
        e.enemies.push_back(u);
    }
}

void TickUnsafe() {
    E& e = Ex();
    e.dots.clear();
    if (!g_feat.espEnemies) { e.enemies.clear(); return; }
    GameValue p = Player();
    if (p.IsNil()) return;
    ULONGLONG now = Now();
    if (now >= e.listNext) { e.listNext = now + 500; RebuildList(p); }

    // worldToScreen returns UI coordinates; the full view spans safeZoneX..+W, safeZoneY..+H.
    float zx = Call(c::n_safeZoneX).AsNumber(), zy = Call(c::n_safeZoneY).AsNumber();
    float zw = Call(c::n_safeZoneW).AsNumber(), zh = Call(c::n_safeZoneH).AsNumber();
    if (zw <= 0.0f || zh <= 0.0f) return;
    for (const GameValue& u : e.enemies) {
        if (!Alive(u)) continue;
        GameValue head = Call(c::u_ASLToAGL, Call(c::u_eyePos__OBJECT, u));
        GameValue scr = Call(c::u_worldToScreen, head);
        if (ArrCount(scr) != 2) continue;   // behind the camera
        float nx = (ArrF(scr, 0) - zx) / zw, ny = (ArrF(scr, 1) - zy) / zh;
        if (nx < 0.0f || nx > 1.0f || ny < 0.0f || ny > 1.0f) continue;
        e.dots.push_back({nx, ny, Dist(p, u)});
        if (e.dots.size() >= 512) break;
    }
}

}  // namespace

void EspTick() {
    if (!FeaturesRun(TickUnsafe, "Enemy ESP")) Ex().dots.clear();
}
const std::vector<EspDot>& EspDots() { return Ex().dots; }

}  // namespace hamon
