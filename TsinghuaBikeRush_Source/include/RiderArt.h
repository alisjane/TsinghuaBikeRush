#pragma once

// Palette and shared shape values keep portraits and world actors recognizable.
#include "Simulation.h"
#include "raylib.h"

inline constexpr Color mochiLavender{177,157,221,255};
inline constexpr Color controllerCap{40,36,47,255};
inline constexpr Color riderEyes{28,23,34,255};
inline constexpr Color scooterPaint{233,169,65,255};
inline constexpr Color carPaint{210,95,98,255};
inline constexpr Color shuttlePaint{166,161,216,255};
inline constexpr float bunWidth = 1.16f;
inline constexpr float bunDepth = 1.07f;

inline constexpr Color trafficColor(Personality type) {
    switch (type) {
    case Personality::Late: return {242,179,154,255};
    case Personality::Distracted: return {177,191,229,255};
    case Personality::Social: return {247,221,152,255};
    case Personality::Pedestrian: return {232,178,194,255};
    case Personality::Delivery: return {245,205,79,255};
    case Personality::Racer: return {133,183,201,255};
    case Personality::Controller: return {200,221,135,255};
    case Personality::WalkGroup: return {209,180,221,255};
    default: return {186,213,130,255};
    }
}
