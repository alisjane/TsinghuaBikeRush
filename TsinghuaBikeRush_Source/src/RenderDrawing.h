#pragma once

// Helpers shared by the native world view, the projected view and the ride HUD.
#include "ArcadeUi.h"

#include <cmath>

namespace RenderDrawing {
inline constexpr float tau = 6.2831853f;
inline constexpr float crankCenterHeight = .42f;
inline constexpr float crankCenterZ = -.02f;
inline constexpr float pedalThickness = .035f;
inline constexpr float shoeHalfHeight = .041f;
inline constexpr Color road{151,163,181,255};
inline constexpr Color grass{183,209,128,255};
inline constexpr Color cream{246,233,215,255};
inline constexpr Color jade{75,154,140,255};
inline constexpr Color lime{179,209,107,255};
inline constexpr Color sun{240,239,160,255};
inline constexpr Color violet{166,161,216,255};
inline constexpr Color dark{72,88,109,255};
inline constexpr Color brick{192,131,118,255};

inline Color tint(Color color, float light) {
    return ColorLerp(color, light < 0 ? Color{112, 104, 162, 255}
                                      : Color{255, 248, 216, 255}, std::abs(light));
}

inline float ease(float x) {
    const float t = std::clamp(x,0.f,1.f);
    return t*t*(3.f-2.f*t);
}

// Pedals and shoes share these endpoints in bike-local metres. Opposite sides are half a turn apart.
inline Vector3 pedalPosition(float crank, int side) {
    const float angle = crank + (side == 1 ? 0 : tau / 2);
    // A slightly longer, wider crank exposes each alternating stroke at the ride camera.
    constexpr float pedalHalfWidth = .38f;
    constexpr float crankRadius = .145f;
    // Local +Z points forward. On the top half of the stroke, the pedal moves toward +Z.
    return {side * pedalHalfWidth, crankCenterHeight - crankRadius * std::sin(angle),
            crankCenterZ + crankRadius * std::cos(angle)};
}

// Map the road and actors onto the 1280 × 720 canvas. Depth controls sprite scale.
struct Projection {
    float x, z;
    Vector2 p(float a, float b, float h = 0) const {
        float d = std::max(1.f, b - z + 6);
        float k = 570 / d;
        return { arcadeWidth * .5f - (a - x) * k, arcadeHeight * .34f + (3.5f - h) * k };
    }
    float scale(float b) const {
        return 570 / std::max(1.f, b - z + 6);
    }
};

void comicBurst(Vector2 center,const char* label,int size,Color tone,float opacity=1,float tilt=-7);
}
