#pragma once

#include <array>

enum class Zone { Residence, Teaching, Gate, Qingfen, Zijing };
enum class RideMode { Preview, Class, Lunch, Crossing, Dinner, Endless };

struct Route {
    const char* title;
    Zone destination;
    int metres;
    int seconds;
    std::array<Zone, 5> zones;
};

inline constexpr std::array<Route, 6> campusRoutes{{
    {"Residence Ride", Zone::Residence, 540, 90, {Zone::Residence, Zone::Residence, Zone::Residence, Zone::Residence, Zone::Residence}},
    {"Late for Class", Zone::Teaching, 566, 90, {Zone::Residence, Zone::Gate, Zone::Residence, Zone::Qingfen, Zone::Teaching}},
    {"Lunch Rush", Zone::Qingfen, 636, 100, {Zone::Residence, Zone::Teaching, Zone::Gate, Zone::Residence, Zone::Qingfen}},
    {"Campus Crossing", Zone::Gate, 782, 120, {Zone::Residence, Zone::Qingfen, Zone::Teaching, Zone::Zijing, Zone::Gate}},
    {"Dinner Rush", Zone::Zijing, 640, 100, {Zone::Residence, Zone::Gate, Zone::Teaching, Zone::Residence, Zone::Zijing}},
    {"Endless Ride", Zone::Residence, 0, 0, {Zone::Residence, Zone::Teaching, Zone::Qingfen, Zone::Gate, Zone::Zijing}}
}};

inline const Route& campusRoute(RideMode mode) {
    return campusRoutes[static_cast<int>(mode)];
}

inline const char* zoneName(Zone zone) {
    constexpr const char* names[]{"Zijing Residence", "Sixth Teaching Building", "Second Gate",
                                  "Qingfen Canteen", "Zijing Canteen"};
    return names[static_cast<int>(zone)];
}

inline Zone zoneAt(RideMode mode, int block) {
    if (block < 0) return Zone::Residence;
    const Route& route = campusRoute(mode);
    int stage = block / 4;
    if (mode == RideMode::Endless) return route.zones[stage % 5];
    const int arrivalBlock = route.metres / 24;
    if (block >= arrivalBlock - 1) return route.destination;
    return route.zones[stage % 4];
}
