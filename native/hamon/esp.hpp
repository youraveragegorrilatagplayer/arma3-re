// Enemy ESP: a dot over every hostile unit in range, drawn by the overlay. Allies, civilians and
// captives are left out (the side relation test Hamon uses: getFriend < 0.6, not captive).
#pragma once

#include <vector>

namespace hamon {

struct EspDot {
    float nx, ny;   // screen position, 0..1 across the full game view
    float dist;     // metres
};

void EspTick();                        // every frame, from FeaturesTick (engine calls)
const std::vector<EspDot>& EspDots();  // this frame's dots; plain data, safe to read in the overlay

}  // namespace hamon
