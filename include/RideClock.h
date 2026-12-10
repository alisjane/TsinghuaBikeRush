#pragma once

#include <algorithm>

struct RideClock {
    float countdown = 3;
    bool paused = false;

    float advance(float frameTime) {
        if (paused) return 0;
        const float dt = std::clamp(frameTime, 0.0f, 0.25f);
        const float waiting = std::min(countdown, dt);
        countdown -= waiting;
        return dt - waiting;
    }
};
