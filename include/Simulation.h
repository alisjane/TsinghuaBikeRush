#pragma once

#include "Campus.h"

#include <array>
#include <cstdint>

enum class Personality { Leisure, Late, Distracted, Social, Pedestrian, Delivery };
enum class TrafficState { Cruise, Following, Passing, Drifting, Waiting, Crossing, Braking, Recovering };
enum class Encounter { Blocked, Distracted, Social, Crossing, Delivery, Mixed, Chain };

struct CollisionEvent {
    int serial = 0;
    int rider = -1;
    float direction = 1;
    bool final = false;
};

enum class RouteResult { Riding, Arrived, Timeout, Collision };

struct Rider {
    float x = 0;
    float z = 0;
    float speed = 0; // World units per second.
    float lean = 0;
    float wheel = 0;
    Personality personality = Personality::Leisure;
    float homeX = 0;
    float age = 0;
    int direction = 1;
    bool overlapping = false;
    float pace = -1;
    float reaction = 0;
    int variant = 0;
    TrafficState state = TrafficState::Cruise;
};

struct Input {
    int steer = 0; // Negative for screen-left, positive for screen-right.
    bool accelerate = false;
    bool brake = false;
};

class Simulation {
    double pendingTime_ = 0;
    float steeringTarget_ = 0;
    float steeringHeld_ = 0;
    int previousSteer_ = 0;
    float cameraX_ = 0;

    bool activeRoute_ = false;
    RideMode mode_ = RideMode::Preview;
    std::uint32_t seed_ = 2026;
    std::array<int, 4> groups_{};
    CollisionEvent impact_;
    void placeGroup(int slot, int section);
    int routeTicks_ = 0;
    float protection_ = 0;
    int collisions_ = 0;
    RouteResult result_ = RouteResult::Riding;

    void step(float dt, Input input);
    void updateTraffic(float dt);

public:
    Rider player;
    // Fixed slots keep the representative route deterministic and inexpensive.
    std::array<Rider, 12> traffic;
    static constexpr float routeDistance = 540;
    static constexpr float routeSeconds = 90;
    int trafficCount() const { return activeRoute_ ? 12 : 2; }
    float elapsed() const { return routeTicks_ / 120.0f; }
    float remaining() const { return definition().seconds - elapsed(); }
    RideMode mode() const { return mode_; }
    const Route& definition() const { return campusRoute(mode_); }
    const CollisionEvent& impact() const { return impact_; }
    Encounter encounterAt(int section) const;
    void startRide(RideMode mode, std::uint32_t seed = 2026);
    float protection() const { return protection_; }
    int collisions() const { return collisions_; }
    RouteResult result() const { return result_; }

    Simulation();
    void reset();
    void startRoute(std::uint32_t seed = 2026);
    // Return the time advanced, for presentation animation.
    float update(float frameTime, Input input);
    float cameraX() const { return cameraX_; }
};
