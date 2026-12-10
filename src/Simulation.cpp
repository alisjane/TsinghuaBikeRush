#include "Simulation.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace {
constexpr double stepTime = 1.0 / 120.0;
constexpr float maxFrameTime = 0.25f;
constexpr float laneWidth = 2.2f;
constexpr float holdDelay = 0.14f;
constexpr float heldSteeringSpeed = 5.5f;
// Treat one world unit as one metre for cycling speed.
constexpr float startingSpeed = 24.0f / 3.6f;
constexpr float maxSpeed = 36.0f / 3.6f;

float nearestLane(float x) {
    return std::round(x / laneWidth) * laneWidth;
}

void advance(Rider& rider, float distance) {
    rider.z += distance;
    rider.wheel = std::fmod(rider.wheel + distance / 0.32f, 6.2831853f);
}
}

Simulation::Simulation() {
    reset();
}

void Simulation::reset() {
    activeRoute_ = false;
    mode_ = RideMode::Preview;
    impact_ = {};
    groups_ = {};
    routeTicks_ = 0;
    protection_ = 0;
    collisions_ = 0;
    result_ = RouteResult::Riding;
    pendingTime_ = 0;
    steeringTarget_ = 0;
    steeringHeld_ = 0;
    previousSteer_ = 0;
    cameraX_ = 0;
    player = Rider{0, 0, startingSpeed};
    traffic = {Rider{-2.2f, 12, 3.5f}, Rider{2.2f, 22, 4.2f}};
}

void Simulation::startRoute(std::uint32_t seed) {
    reset();
    activeRoute_ = true;
    std::mt19937 random(seed);
    const int side = random() % 2 == 0 ? -1 : 1;
    const float offset = static_cast<float>(random() % 500) / 100.0f;
    const auto place = [this](int slot, Personality type, float x, float z,
                              float speed, int direction) {
        Rider& rider = traffic[slot];
        rider = Rider{x, z, speed};
        rider.personality = type;
        rider.homeX = x;
        rider.direction = direction;
    };
    place(0, Personality::Leisure, side * laneWidth, 13, 3.4f, 1);
    place(1, Personality::Late, -side * laneWidth, -7, 9.4f, 1);
    place(2, Personality::Distracted, 0, 26 + offset, 4.1f, 1);
    place(3, Personality::Social, 0, 32 + offset, 4.6f, 1);
    place(4, Personality::Social, side * laneWidth, 32 + offset, 4.6f, 1);
    place(5, Personality::Pedestrian, side * 3.9f, 66, 1.7f, -side);
    place(6, Personality::Delivery, -side * laneWidth, 78 + offset, 8.8f, 1);
    place(7, Personality::Leisure, -side * laneWidth, 95 + offset, 4.6f, -1);
    place(8, Personality::Late, side * laneWidth, 116 + offset, 6.4f, -1);
    place(9, Personality::Social, 0, 134 + offset, 4.3f, 1);
    place(10, Personality::Social, -side * laneWidth, 134 + offset, 4.3f, 1);
    place(11, Personality::Pedestrian, -side * 3.9f, 162, 1.7f, side);
}

float Simulation::update(float frameTime, Input input) {
    if (result_ != RouteResult::Riding) return 0;
    // Catch up through ordinary hitches. Limit catch-up after a long stall.
    pendingTime_ += std::clamp(frameTime, 0.0f, maxFrameTime);
    float advanced = 0;
    while (pendingTime_ >= stepTime && result_ == RouteResult::Riding) {
        step(static_cast<float>(stepTime), input);
        pendingTime_ -= stepTime;
        advanced += static_cast<float>(stepTime);
    }
    return advanced;
}

void Simulation::step(float dt, Input input) {
    const int steer = std::clamp(input.steer, -1, 1);
    // Both renderers look along positive Z, with negative world X on screen-right.
    const int worldDirection = -steer;
    if (steer != previousSteer_) {
        steeringHeld_ = 0;
        steeringTarget_ = nearestLane(steeringTarget_) + worldDirection * laneWidth;
    }
    if (steer != 0) {
        const float previousHeld = steeringHeld_;
        steeringHeld_ = std::min(holdDelay + dt, steeringHeld_ + dt);
        const float heldTime = std::min(dt, std::max(0.0f, previousHeld + dt - holdDelay));
        steeringTarget_ += worldDirection * heldSteeringSpeed * heldTime;
    }
    previousSteer_ = steer;
    steeringTarget_ = std::clamp(steeringTarget_, -laneWidth, laneWidth);

    const float dx = steeringTarget_ - player.x;
    player.x += dx * (1 - std::exp(-12 * dt));
    const float leanTarget = std::clamp(dx * 0.22f, -0.35f, 0.35f);
    player.lean += (leanTarget - player.lean) * (1 - std::exp(-10 * dt));
    cameraX_ += (player.x - cameraX_) * (1 - std::exp(-5 * dt));

    const float previousSpeed = player.speed;
    const float acceleration = input.brake ? -3.0f : input.accelerate ? 1.8f : 0.0f;
    player.speed = std::clamp(previousSpeed + acceleration * dt, 0.0f, maxSpeed);
    advance(player, (previousSpeed + player.speed) * 0.5f * dt);

    if (activeRoute_) {
        updateTraffic(dt);
        ++routeTicks_;
        if (collisions_ >= 3) result_ = RouteResult::Collision;
        else if (mode_ != RideMode::Endless && remaining() <= 0) result_ = RouteResult::Timeout;
        else if (mode_ != RideMode::Endless && player.z >= definition().metres) result_ = RouteResult::Arrived;
        return;
    }

    for (int i = 0; i < trafficCount(); ++i) {
        auto& rider = traffic[i];
        advance(rider, rider.speed * dt);
        if (rider.z < player.z - 8) {
            rider.z += 40;
        }
        if (rider.z > player.z + 45) {
            rider.z -= 40;
        }
    }
}

Encounter Simulation::encounterAt(int section) const {
    constexpr Encounter sequence[]{Encounter::Blocked, Encounter::Distracted,
        Encounter::Social, Encounter::Crossing, Encounter::Delivery, Encounter::Mixed, Encounter::Chain};
    int variation = static_cast<int>(seed_ % 7u) + static_cast<int>(mode_);
    if (section < 2) variation = 0;
    const Zone zone = zoneAt(mode_, section * 3);
    if (section > 1 && zone == Zone::Teaching) variation += 2;
    if (section > 1 && (zone == Zone::Qingfen || zone == Zone::Zijing)) variation += 3;
    return sequence[(section + variation) % 7];
}

void Simulation::startRide(RideMode mode, std::uint32_t seed) {
    if (mode == RideMode::Preview) {
        startRoute(seed);
        return;
    }
    reset();
    mode_ = mode;
    seed_ = seed;
    activeRoute_ = true;
    for (int group = 0; group < 4; ++group) placeGroup(group, group);
}

void Simulation::placeGroup(int group, int section) {
    groups_[group] = section;
    std::mt19937 random(seed_ ^ (static_cast<std::uint32_t>(section) * 2654435761u));
    const float side = random() % 2 == 0 ? -1 : 1;
    const float z = section * 72.0f + (section % 3 == 2 ? 34.0f : 20.0f);
    const auto place = [&](int slot, Personality type, float lane, float offset,
                           float speed, int direction = 1) {
        Rider& rider = traffic[group * 3 + slot];
        rider = Rider{lane, z + offset, speed};
        rider.homeX = lane;
        rider.personality = type;
        rider.direction = direction;
        rider.variant = slot;
    };
    switch (encounterAt(section)) {
    case Encounter::Blocked:
        place(0, Personality::Leisure, 0, 0, 3.0f);
        place(1, Personality::Late, side * laneWidth, 25, 5.1f, -1);
        place(2, Personality::Late, -side * laneWidth, section == 0 ? 57 : 41, 5.1f, -1);
        break;
    case Encounter::Distracted:
        place(0, Personality::Distracted, side * laneWidth, 0, 4.0f);
        place(1, Personality::Leisure, 0, 10, 3.3f);
        place(2, Personality::Late, -side * laneWidth, 30, 5.4f, -1);
        break;
    case Encounter::Social:
        place(0, Personality::Social, 0, 0, 4.0f);
        place(1, Personality::Social, side * laneWidth, 0, 4.0f);
        place(2, Personality::Late, -side * laneWidth, 30, 6.0f, -1);
        break;
    case Encounter::Crossing:
        place(0, Personality::Pedestrian, side * 3.9f, 0, 1.8f, static_cast<int>(-side));
        traffic[group * 3].z = std::floor(z / 24) * 24 + 18;
        place(1, Personality::Leisure, 0, -8, 3.9f);
        place(2, Personality::Leisure, -side * laneWidth, 28, 4.8f, -1);
        break;
    case Encounter::Delivery:
        place(0, Personality::Delivery, side * laneWidth, -12, 9.6f);
        place(1, Personality::Leisure, side * laneWidth, 11, 2.8f);
        place(2, Personality::Distracted, 0, 17, 4.0f);
        break;
    case Encounter::Mixed:
        place(0, Personality::Pedestrian, side * 3.9f, 0, 1.7f, static_cast<int>(-side));
        traffic[group * 3].z = std::floor(z / 24) * 24 + 18;
        place(1, Personality::Leisure, 0, 7, 3.6f);
        place(2, Personality::Delivery, side * laneWidth, 33, 6.8f, -1);
        break;
    case Encounter::Chain:
        place(0, Personality::Leisure, 0, 8, 2.8f);
        place(1, Personality::Delivery, 0, 0, 8.4f);
        place(2, Personality::Late, 0, -8, 8.6f);
        break;
    }
    if (section > 3 && section % 3 != 2) {
        for (int i = group * 3; i < group * 3 + 3; ++i) {
            Rider& rider = traffic[i];
            if (rider.direction < 0 && rider.personality != Personality::Pedestrian)
                rider.speed += std::min(1.8f, section * 0.12f);
        }
    }
}

void Simulation::updateTraffic(float dt) {
    protection_ = std::max(0.0f, protection_ - dt);
    const auto previous = traffic;
    for (int i = 0; i < trafficCount(); ++i) {
        Rider& rider = traffic[i];
        if (mode_ != RideMode::Preview && rider.z - player.z > 68) continue;
        if (rider.z < player.z - 14 && mode_ == RideMode::Preview) {
            const int group = i == 4 || i == 10 ? i - 1 : i;
            rider.z = player.z + 100 + (group * 17) % 55;
            rider.x = rider.homeX;
            rider.age = 0;
            rider.overlapping = false;
        }
        rider.reaction = std::max(0.0f, rider.reaction - dt);
        const bool pedestrian = rider.personality == Personality::Pedestrian;
        const float gap = rider.z - player.z;
        const bool waiting = pedestrian && gap >= 20 && rider.age == 0;
        if (!waiting) rider.age += dt;
        rider.state = TrafficState::Cruise;
        float targetX = rider.homeX;
        float wanted = rider.speed;
        if (pedestrian) {
            const bool moving = rider.age > 1.0f && !(rider.age > 1.8f && rider.age < 2.35f);
            const float oldX = rider.x;
            if (moving) rider.x = std::clamp(rider.x + rider.direction * rider.speed * dt, -3.9f, 3.9f);
            rider.wheel += std::abs(rider.x - oldX) * 5.3f;
            rider.state = rider.x == oldX ? TrafficState::Waiting : TrafficState::Crossing;
        } else if (rider.speed > 0) {
            if (rider.personality == Personality::Distracted) {
                const float drift = 1.10f * (1 + std::sin(rider.age * 0.68f - 1.5f));
                targetX -= std::copysign(drift, rider.homeX == 0 ? 1 : rider.homeX);
                rider.state = TrafficState::Drifting;
            }
            if (rider.personality == Personality::Social)
                wanted += 0.55f * std::sin(rider.age * 0.7f);
            float closest = 14;
            float leaderPace = wanted;
            for (int j = 0; j < trafficCount(); ++j) {
                if (j == i) continue;
                const Rider& leader = previous[j];
                const float ahead = (leader.z - rider.z) * rider.direction;
                if (ahead <= 0 || ahead >= closest || std::abs(leader.x - rider.x) > 0.86f) continue;
                if (leader.direction == rider.direction || leader.personality == Personality::Pedestrian) {
                    closest = ahead;
                    leaderPace = leader.personality == Personality::Pedestrian ? 0 :
                                 leader.pace < 0 ? leader.speed : leader.pace;
                }
            }
            if (closest < 14) {
                wanted = std::min(wanted, std::max(0.0f, leaderPace + (closest - 3.0f) * 0.78f));
                if (wanted < rider.speed - 0.35f) rider.state = TrafficState::Following;
                if (rider.personality == Personality::Delivery && closest < 7)
                    rider.state = TrafficState::Braking;
                if (rider.personality == Personality::Late && closest < 9 && leaderPace < wanted) {
                    const float passingLane = rider.homeX == 0 ? laneWidth : 0;
                    bool clear = true;
                    for (const Rider& other : previous) {
                        if (std::abs(other.x - passingLane) < 0.95f &&
                            std::abs(other.z - rider.z) < (other.direction == rider.direction ? 8 : 22))
                            clear = false;
                    }
                    if (clear) {
                        targetX = passingLane;
                        wanted = rider.speed;
                        rider.state = TrafficState::Passing;
                    }
                }
            }
            if (rider.reaction > 0) {
                wanted *= 0.55f;
                rider.state = TrafficState::Recovering;
            }
            if (rider.pace < 0) rider.pace = rider.speed;
            const float oldX = rider.x;
            rider.x += (targetX - rider.x) * std::min(1.0f, dt * 2.3f);
            rider.lean += (std::clamp((rider.x - oldX) / dt * 0.22f, -0.28f, 0.28f) - rider.lean) * dt * 7;
            rider.pace += std::clamp(wanted - rider.pace, -4.8f * dt, 2.9f * dt);
            advance(rider, rider.direction * rider.pace * dt);
        }

        const bool overlap = std::abs(rider.x - player.x) < (pedestrian ? 0.62f : 0.63f)
                          && std::abs(rider.z - player.z) < (pedestrian ? 0.67f : 0.99f);
        if (overlap && !rider.overlapping && protection_ == 0) {
            ++collisions_;
            impact_ = {collisions_, i, rider.x > player.x ? -1.0f : 1.0f, collisions_ == 3};
            protection_ = 1.1f;
            player.speed *= 0.68f;
            rider.reaction = 0.75f;
        }
        rider.overlapping = overlap;
    }
    if (mode_ != RideMode::Preview) {
        for (int group = 0; group < 4; ++group) {
            const int section = groups_[group];
            if (player.z > (section + 1) * 72.0f + 20.0f)
                placeGroup(group, section + 4);
        }
    }
}
