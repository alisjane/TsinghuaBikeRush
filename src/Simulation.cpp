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
constexpr float bumpDuration = .57f;
// Keep crossing traffic alive to the end of the visible side-road approaches.
constexpr float crossingExitX = 24.f;
constexpr float lunchCycle = 12.f;
constexpr float lunchGreen = 6.8f;
constexpr float lunchAmber = 11.25f;

// Fixed world locations. Moving riders enter well beyond the camera's forward view.
struct LunchRider {
    float x, z, speed;
    Personality type;
    int direction = 1;
};
constexpr LunchRider lunchRoad[] {
    {0, 12, 3.3f, Personality::Leisure}, {-2.2f, 21, 3.7f, Personality::Social},
    {0, 23, 3.7f, Personality::Social}, {3.9f, 36, 1.95f, Personality::Pedestrian, -1},
    {2.2f, 53, 4.4f, Personality::Distracted}, {-2.2f, 65, 4.0f, Personality::Leisure},
    {0, 72, 3.8f, Personality::Leisure}, {-2.2f, 98, 5.1f, Personality::Late, -1},
    {0, 103, 3.5f, Personality::Leisure}, {2.2f, 113, 4.0f, Personality::Social},
    {0, 114, 4.0f, Personality::Social}, {-3.9f, 126, 1.85f, Personality::Pedestrian},
    {2.52f, 128, 0, Personality::Leisure}, {2.52f, 132, 0, Personality::Leisure},
    {2.52f, 136, 0, Personality::Leisure}, {-2.2f, 144, 5.8f, Personality::Delivery, -1},
    {0, 151, 3.2f, Personality::Leisure}, {3.9f, 172, 1.93f, Personality::Pedestrian, -1},
    {2.2f, 178, 5.1f, Personality::Delivery, -1}, {-2.2f, 187, 4.3f, Personality::Leisure, -1}
};
constexpr float lunchMergeZ = 44.f;
constexpr float lunchTrafficLead = 29.f;
constexpr float lunchJunctionLead = 17.f;

struct CrossingMove {
    Personality type;
    Vehicle vehicle;
    float delay, duration, offset, bend;
    int direction;
};

// Each wave starts from a side street. The last seconds are reserved for the rider.
constexpr CrossingMove lunchWaves[][4] {
    {{Personality::Leisure,Vehicle::Shuttle,0,4.6f,0,0,1},
     {Personality::Social,Vehicle::None,1.25f,4.9f,2,0,-1},
     {Personality::Social,Vehicle::None,1.65f,4.9f,3.3f,0,-1},
     {Personality::Social,Vehicle::None,1.95f,4.8f,4.5f,0,-1}},
    {{Personality::Leisure,Vehicle::Car,0,4.15f,-.8f,0,-1},
     {Personality::Leisure,Vehicle::Car,1.05f,4.15f,.85f,0,1},
     {Personality::Delivery,Vehicle::None,1.25f,4.8f,2.0f,3.3f,-1},
     {Personality::Delivery,Vehicle::None,1.65f,4.8f,3.0f,3.1f,1}},
    {{Personality::Leisure,Vehicle::Shuttle,0,4.65f,0,0,-1},
     {Personality::Delivery,Vehicle::None,.95f,4.9f,1.5f,2.1f,1},
     {Personality::Social,Vehicle::None,1.4f,4.8f,2.5f,0,1},
     {Personality::Social,Vehicle::None,1.85f,4.8f,3.7f,0,-1}}
};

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
    score_ = {};
    bumpTime_ = bumpHeight_ = bumpSeverity_ = 0;
    lunchEarlyTick_ = lunchFinalTick_ = -1;
    nextRiderId_ = 1;
    cleanCrossings_ = crossingHits_ = 0;
    fastTime_ = 0;
    groups_ = {};
    junctionPositions_.fill(-100);
    junctionCycles_.fill(-1);
    routeTicks_ = 0;
    protection_ = 0;
    collisions_ = 0;
    result_ = RouteResult::Riding;
    pendingTime_ = 0;
    steeringTarget_ = 0;
    steeringHeld_ = 0;
    previousSteer_ = 0;
    cameraX_ = 0;
    emergencyDeceleration_ = 0;
    emergencyHeld_ = resumeCruise_ = false;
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
    const bool continuous = mode_ == RideMode::Class || mode_ == RideMode::Lunch;
    bumpTime_ = std::max(0.f,bumpTime_-dt);
    const int steer = std::clamp(input.steer, -1, 1);
    // Both renderers look along positive Z, with negative world X on screen-right.
    const int worldDirection = -steer;
    if (continuous) {
        steeringTarget_ += worldDirection * heldSteeringSpeed * dt;
    } else {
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
    }
    previousSteer_ = steer;
    const float steeringLimit = continuous ? 2.73f : laneWidth;
    steeringTarget_ = std::clamp(steeringTarget_, -steeringLimit, steeringLimit);

    const float bumpOffset = mode_ == RideMode::Lunch ? bumpLean() * .28f : 0;
    const float dx = std::clamp(steeringTarget_ + bumpOffset,-steeringLimit,steeringLimit) - player.x;
    player.x += dx * (1 - std::exp(-12 * dt));
    const float leanTarget = std::clamp(dx * 0.22f, -0.35f, 0.35f);
    player.lean += (leanTarget - player.lean) * (1 - std::exp(-10 * dt));
    cameraX_ += (player.x - cameraX_) * (1 - std::exp(-5 * dt));

    const float previousZ = player.z;
    const int previousHits = collisions_;
    const float previousSpeed = player.speed;
    if (input.emergencyBrake) {
        if (!emergencyHeld_) emergencyDeceleration_ = previousSpeed / 0.4f;
        player.speed = std::max(0.0f, previousSpeed - emergencyDeceleration_ * dt);
        if (player.speed < 0.001f) player.speed = 0;
        resumeCruise_ = true;
    } else if (input.brake) {
        player.speed = std::max(0.0f, previousSpeed - 3.0f * dt);
        resumeCruise_ = false;
    } else if (input.accelerate) {
        player.speed = std::min(maxSpeed, previousSpeed + 1.8f * dt);
    } else if (resumeCruise_ || continuous) {
        player.speed = previousSpeed + std::clamp(startingSpeed - previousSpeed, -1.6f * dt, 3.0f * dt);
    }
    emergencyHeld_ = input.emergencyBrake;
    if (!emergencyHeld_ && player.speed >= startingSpeed) resumeCruise_ = false;
    advance(player, (previousSpeed + player.speed) * 0.5f * dt);
    if (mode_ == RideMode::Lunch) {
        for (float bump : lunchBumps) {
            if (previousZ < bump && player.z >= bump) {
                const float excess = std::clamp((player.speed - 5.f) / 5.f,0.f,1.f);
                bumpTime_ = bumpDuration;
                bumpSeverity_ = excess;
                bumpHeight_ = .065f + .42f * excess;
                player.speed *= 1 - .28f * excess;
            }
        }
    }

    if (activeRoute_) {
        updateTraffic(dt);
        ++routeTicks_;
        if (collisions_ >= 3) result_ = RouteResult::Collision;
        else if (mode_ != RideMode::Endless && remaining() <= 0) result_ = RouteResult::Timeout;
        else if (mode_ != RideMode::Endless && player.z >= definition().metres) result_ = RouteResult::Arrived;
        if (continuous) updateScore(previousZ, previousHits, dt);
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

float Simulation::signalPhase(float position) const {
    return std::fmod(elapsed() + position * 0.021f + 13.0f, 13.0f);
}

Signal Simulation::junctionSignal(float position) const {
    if (mode_ == RideMode::Lunch) {
        if (std::abs(position - lunchJunction) < .025f) return lunchSignal(lunchFinalTick_);
        if (std::abs(position - lunchEarlyCrossing) < .025f) return lunchSignal(lunchEarlyTick_);
    }
    const float phase = signalPhase(position);
    if (phase < 5.8f) return Signal::Go;
    if (phase < 7.0f) return Signal::Prepare;
    return Signal::Stop;
}

bool Simulation::crossingStop(float localZ) const {
    if (mode_ != RideMode::Preview) {
        for (float position : junctionPositions_) {
            if (std::abs(position - localZ) < 0.025f) return junctionSignal(position) == Signal::Stop;
        }
    }
    // The location shifts the cycle. The opening comes before the next wave.
    return std::fmod(elapsed() + localZ * 0.03125f, 8.0f) < 3.4f;
}

Encounter Simulation::encounterAt(int section) const {
    constexpr Encounter sequence[]{Encounter::Blocked, Encounter::Distracted, Encounter::Social,
        Encounter::Crossing, Encounter::Delivery, Encounter::Mixed, Encounter::Chain, Encounter::Race,
        Encounter::CrossingControl, Encounter::Parked, Encounter::Narrow, Encounter::Dining,
        Encounter::Academic, Encounter::Destination};
    if (section == 0) return Encounter::Blocked;
    if (section == 1) return Encounter::CrossingControl;
    const float position = section * 36.0f + 18;
    if (mode_ != RideMode::Endless && position < definition().metres &&
        definition().metres - position <= 36) return Encounter::Destination;
    const Zone zone = zoneAt(mode_, static_cast<int>(position / campusBlockMetres));
    const int variation = static_cast<int>(seed_ % 13u) + static_cast<int>(mode_);
    if (section % 3 == 1 && zone == Zone::Teaching) return Encounter::Academic;
    if (section % 3 == 1 && (zone == Zone::Qingfen || zone == Zone::Zijing)) return Encounter::Dining;
    if (section % 3 == 2 && zone == Zone::Intersection) return Encounter::CrossingControl;
    return sequence[(section + variation) % 14];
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
    if (mode == RideMode::Class) startAlgebraTraffic();
    else if (mode_ == RideMode::Lunch) {
        for (Rider& rider : traffic) rider.active = false;
    } else for (int group = 0; group < groupCount; ++group) placeGroup(group, group);
    for (int i = 0; i < static_cast<int>(campusJunctions.size()); ++i) {
        junctionPositions_[i] = firstJunctionPosition(mode, campusJunctions[i]);
        const int base = groupCount * groupSize + i * junctionSlots;
        for (int j = 0; j < junctionSlots; ++j) traffic[base + j].active = false;
    }
}

void Simulation::startAlgebraTraffic() {
    for (auto& rider : traffic) rider.active = false;
    std::mt19937 random(seed_);
    const float side = random() % 2 ? 1.0f : -1.0f;
    struct RouteRider { float z, lane, pace; Personality type; int direction; };
    constexpr RouteRider script[]{
        {13, 0, 4.5f, Personality::Leisure, 1}, {17, 1, 5.4f, Personality::Late, 1},
        {28, -1, 4.9f, Personality::Distracted, 1}, {36, 1, 4.5f, Personality::Social, 1},
        {44, 0, 5.4f, Personality::Leisure, 1}, {62, -1, 4.3f, Personality::Leisure, 1},
        {65, 0, 4.6f, Personality::Social, 1}, {66, 1, 4.6f, Personality::Social, 1},
        {79, 1, 6.2f, Personality::Delivery, 1}, {94, -1, 4.1f, Personality::Racer, -1},
        {102, 0, 4.8f, Personality::Leisure, 1}, {116, 1, 4.0f, Personality::Leisure, 1},
        {120, -1, 5.3f, Personality::Late, 1}, {126, 1, 4.4f, Personality::Leisure, 1},
        {164, 1, 3.7f, Personality::Leisure, 1}, {168, 0, 4.8f, Personality::Distracted, 1},
        {178, -1, 5.7f, Personality::Delivery, 1}, {192, 0, 4.5f, Personality::Leisure, 1},
        {199, 1, 4.4f, Personality::Social, 1}, {202, 0, 4.6f, Personality::Social, 1},
        {218, -1, 4.3f, Personality::Racer, -1}, {235, 1, 4.1f, Personality::Leisure, 1},
        {239, 0, 4.7f, Personality::Late, 1}, {244, 1, 4.4f, Personality::Delivery, 1},
        {258, 0, 4.7f, Personality::Leisure, 1}, {268, -1, 4.8f, Personality::Distracted, 1},
        {284, 0, 4.2f, Personality::Leisure, 1}, {290, 1, 4.8f, Personality::Social, 1},
        {294, 0, 4.8f, Personality::Social, 1}, {306, -1, 5.7f, Personality::Delivery, 1},
        {314, 0, 5.0f, Personality::Late, 1}
    };
    int slot = 0;
    for (const RouteRider& entry : script) {
        const float x = entry.lane * side * laneWidth;
        Rider& rider = traffic[slot++];
        const float routeZ = entry.z <= 156 ? entry.z : 156 + (entry.z - 156) * 0.71f;
        const float spacing = slot == 1 ? 0.0f : (static_cast<int>(random() % 9) - 4) * 0.06f;
        rider = Rider{x, routeZ + spacing, entry.pace};
        rider.personality = entry.type;
        rider.direction = entry.direction;
        rider.homeX = x;
        rider.variant = slot % 3;
        rider.id = nextRiderId_++;
        rider.spawnZ = rider.z;
    }
}

void Simulation::award(int points, const char* feedback, bool combo) {
    if (combo) ++score_.combo;
    const int multiplier = std::clamp(score_.combo, 1, 5);
    score_.lastAward = points * (combo ? multiplier : 1);
    score_.points += score_.lastAward;
    score_.feedback = feedback;
    score_.pulse = 1.55f;
}

void Simulation::updateScore(float previousZ, int previousHits, float dt) {
    score_.pulse = std::max(0.0f, score_.pulse - dt);
    const bool hit = previousHits != collisions_;
    if (hit) {
        score_.combo = 0;
        score_.lastAward = 0;
        score_.feedback = "COMBO LOST";
        score_.pulse = 1.12f;
        fastTime_ = 0;
    }
    for (auto& rider : traffic) {
        if (!rider.active || rider.scored || !rider.id || rider.direction != 1 ||
            onFoot(rider.personality) || rider.obstacle || rider.vehicle != Vehicle::None || rider.junctionMotion != JunctionMotion::Road) continue;
        const float gap = rider.z - player.z;
        if (gap >= 1.5f) rider.ledPlayer = true;
        if (!rider.ledPlayer) continue;
        if (std::abs(gap) < 2.2f) rider.nearDistance = std::min(rider.nearDistance, std::abs(player.x - rider.x));
        if (rider.z < previousZ - 1.5f && rider.nearDistance < 4.6f) {
            rider.scored = true;
            if (!hit && !rider.touched && rider.nearDistance >= 0.63f)
                award(rider.nearDistance < 1.28f ? 160 : 100,
                      rider.nearDistance < 1.28f ? "CLOSE CALL!" : "NICE PASS!", true);
        }
    }
    const float crossing = junctionPositions_[0];
    if (previousZ < crossing - 9 && player.z >= crossing - 9) crossingHits_ = collisions_;
    if (previousZ < crossing + 7 && player.z >= crossing + 7 && cleanCrossings_ == 0) {
        ++cleanCrossings_;
        if (!hit && crossingHits_ == collisions_) award(280, "CLEAN CROSSING!", true);
    }
    if (!hit && player.speed >= 9.15f) {
        fastTime_ += dt;
        if (fastTime_ >= 5) {
            award(90, "FULL SPEED!", false);
            fastTime_ = 0;
        }
    } else fastTime_ = 0;
}

char MissionResult::grade(int remainingHearts, RideMode mode) const {
    if (!completion) return 'F';
    const bool lunch = mode == RideMode::Lunch;
    if (remainingHearts == 3 && total() >= (lunch ? 6800 : 9500)) return 'S';
    if (remainingHearts >= 2 && total() >= (lunch ? 4200 : 6800)) return 'A';
    return total() >= (lunch ? 2600 : 3500) ? 'B' : 'C';
}

MissionResult Simulation::missionResult() const {
    if (result_ != RouteResult::Arrived) return {0,0,0,score_.points};
    return {1000,static_cast<int>(std::max(0.f,remaining()) * 20),
            std::max(0,2-collisions_) * 300,score_.points};
}

void Simulation::placeGroup(int group, int section) {
    groups_[group] = section;
    std::mt19937 random(seed_ ^ (static_cast<std::uint32_t>(section) * 2654435761u));
    const float side = random() % 2 == 0 ? -1 : 1;
    const float z = section * 36.0f + 17;
    const int base = group * groupSize;
    for (int i = 0; i < groupSize; ++i) traffic[base + i].active = false;
    const auto place = [&](int slot, Personality type, float lane, float offset,
                           float speed, int direction = 1) {
        Rider& rider = traffic[base + slot];
        rider = Rider{lane, z + offset, speed};
        rider.homeX = lane;
        rider.personality = type;
        rider.direction = direction;
        rider.variant = slot;
        rider.id = nextRiderId_++;
        rider.spawnZ = rider.z;
    };
    // A junction has its own staged traffic. Leave its sight lines clear.
    for (const Junction& junction : campusJunctions) {
        const float period = campusBlocks.size() * campusBlockMetres;
        const float gap = std::remainder(z - firstJunctionPosition(mode_, junction), period);
        if (std::abs(gap) < 16) return;
    }
    const Encounter encounter = encounterAt(section);
    switch (encounter) {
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
        traffic[base].z = std::floor(z / 24) * 24 + 18;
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
        traffic[base].z = std::floor(z / 24) * 24 + 18;
        place(1, Personality::Leisure, 0, 7, 3.6f);
        place(2, Personality::Delivery, side * laneWidth, 33, 6.8f, -1);
        break;
    case Encounter::Chain:
        place(0, Personality::Leisure, 0, 8, 2.8f);
        place(1, Personality::Delivery, 0, 0, 8.4f);
        place(2, Personality::Late, 0, -8, 8.6f);
        break;
    default: break;
    }
    switch (encounter) {
    case Encounter::Race:
    case Encounter::Academic:
        place(0, Personality::Racer, side * laneWidth, -6, 11.8f);
        place(1, Personality::Late, 0, 6, 8.6f);
        place(2, Personality::Leisure, side * laneWidth, 12, 3.8f);
        break;
    case Encounter::Dining:
    case Encounter::Destination:
    case Encounter::CrossingControl: {
        const float crossingZ = std::floor(z / 24) * 24 + 18;
        place(0, Personality::Controller, side * 4.02f, crossingZ - z, 0);
        for (int lane = 0; lane < 3; ++lane) {
            place(1 + lane, Personality::WalkGroup, side * (3.72f + lane * 0.30f),
                  crossingZ - z + (lane - 1) * 0.73f, 2.22f, static_cast<int>(-side));
            traffic[base + 1 + lane].controlled = true;
        }
        place(4, Personality::Leisure, 0, crossingZ - z - 6.5f, 4.4f);
        place(5, Personality::Delivery, side * laneWidth, crossingZ - z - 10.8f, 8.2f);
        break;
    }
    case Encounter::Parked:
    case Encounter::Narrow:
        place(0, Personality::Leisure, side * laneWidth, 3, 0);
        traffic[base].obstacle = true;
        place(1, Personality::Leisure, 0, 10, 4.15f);
        place(2, Personality::Racer, -side * laneWidth, 18, 6.0f, -1);
        break;
    default: break;
    }

    // Calm gaps of half a block alternate with packets of close-following riders.
    if (section % 4 != 3 && section > 0 && encounter != Encounter::CrossingControl &&
        encounter != Encounter::Destination && encounter != Encounter::Dining) {
        place(3, Personality::Leisure, side * laneWidth, -7.8f, 4.3f);
        place(4, Personality::Delivery, side * laneWidth, -12, 8.0f);
        place(5, Personality::Late, 0, -4, 7.5f);
        place(6, Personality::Racer, -side * laneWidth, 12, 6.1f, -1);
        place(7, Personality::Social, 0, 19, 4.9f);
        if (section > 2) place(8, Personality::Social, side * laneWidth, 19, 4.9f);
    }

}

void Simulation::placeJunction(int index, int cycle) {
    const bool firstApproach = junctionCycles_[index] < 0;
    junctionCycles_[index] = cycle;
    const JunctionLayout layout = campusJunctions[index].layout;
    const float z = junctionPositions_[index];
    const int base = groupCount * groupSize + index * junctionSlots;
    const float side = layout == JunctionLayout::Residential ? -1.0f : 1.0f;
    const auto place = [&](int slot, Personality type, float x, float offset, float speed) {
        Rider& rider = traffic[base + slot];
        rider = Rider{x, z + offset, speed};
        rider.homeX = x;
        rider.personality = type;
        rider.variant = slot;
        rider.id = nextRiderId_++;
        rider.spawnZ = rider.z;
    };
    // Spawn outside the corridor. Waiting riders only enter after the red signal.
    place(0, Personality::Controller, -side * 4.25f, 0, 0);
    place(1, Personality::Leisure, side * 5.55f, layout == JunctionLayout::Dining ? 0.55f : -0.85f, 3.85f);
    place(2, Personality::Delivery, (layout == JunctionLayout::Residential ? -side : side) * 6.15f,
          1.05f, 4.6f);
    traffic[base + 1].junctionMotion = layout == JunctionLayout::Library
        ? JunctionMotion::Turning : JunctionMotion::Crossing;
    traffic[base + 2].junctionMotion = layout == JunctionLayout::Residential
        ? JunctionMotion::Crossing : JunctionMotion::Turning;
    for (int i = 0; i < 3; ++i) {
        place(i + 3, Personality::WalkGroup, -side * (4.0f + 0.25f * i),
              3.1f + i * 0.56f, 2.45f);
        traffic[base + i + 3].junctionMotion = JunctionMotion::Crossing;
    }
    // These two queue slots are activated only on initial approach.
    // Releasing a new crossing cycle must not respawn riders behind the player.
    if (firstApproach && z - player.z > 20) {
        place(6, Personality::Leisure, 0, -9.1f, 3.75f);
        place(7, Personality::Delivery, 0, -13.2f, 8.1f);
    }
}

void Simulation::updateJunctions(float dt) {
    const float period = campusBlocks.size() * campusBlockMetres;
    for (int index = 0; index < static_cast<int>(campusJunctions.size()); ++index) {
        float& z = junctionPositions_[index];
        const int base = groupCount * groupSize + index * junctionSlots;
        if (mode_ == RideMode::Class && player.z > z + 28) continue;
        if (player.z > z + 21 && mode_ != RideMode::Class) {
            // Realign directly after an unusually large position jump.
            z += period * (1 + std::floor((player.z - z - 21) / period));
            junctionCycles_[index] = -1;
            for (int i = 0; i < junctionSlots; ++i) traffic[base + i].active = false;
        }
        if (z - player.z > 56) continue;
        const float phase = signalPhase(z);
        const int cycle = static_cast<int>((elapsed() + z * 0.021f + 13.0f) / 13.0f);
        if (junctionCycles_[index] < 0 ||
            (mode_ != RideMode::Class && junctionCycles_[index] != cycle && phase < 1.0f && z - player.z > 7))
            placeJunction(index, cycle);
        const bool stop = phase >= 7.0f;
        for (int i = 1; i <= 5; ++i) {
            Rider& rider = traffic[base + i];
            if (!rider.active || rider.junctionMotion == JunctionMotion::Road) continue;
            const float start = i <= 2 ? 7.48f + (i - 1) * 0.79f : 8.35f + (i - 3) * 0.22f;
            const float side = rider.homeX > 0 ? 1.0f : -1.0f;
            const float oldX = rider.x;
            const float oldZ = rider.z;
            rider.heading = -side * 90;
            rider.state = TrafficState::Waiting;
            // Riders already committed finish their crossing even if the signal changes.
            if (rider.age > 0 || (rider.age == 0 && stop && phase >= start && phase < start + 0.60f)) {
                rider.age += dt;
                rider.state = TrafficState::Crossing;
                if (rider.junctionMotion == JunctionMotion::Turning) {
                    const float progress = std::min(rider.age / 1.45f, 1.0f);
                    rider.x = side * (2.2f + (std::abs(rider.homeX) - 2.2f) * (1 - progress));
                    const float offset = i == 1 ? -0.85f : 1.05f;
                    rider.z = z + offset + progress * progress * 3.25f;
                    rider.heading *= 1 - progress;
                    if (progress >= 1) {
                        rider.junctionMotion = JunctionMotion::Road;
                        rider.homeX = rider.x;
                        rider.pace = rider.speed;
                    }
                } else {
                    rider.x -= side * rider.speed * dt;
                    if (onFoot(rider.personality) && side * rider.x < -4.45f) {
                        rider.x = -side * 4.45f;
                        rider.age = -1;
                        rider.state = TrafficState::Waiting;
                    } else if (side * rider.x < -crossingExitX) rider.active = false;
                }
                if (!rider.active) rider.removal = "crossing exit";
                const float travelled = std::hypot(rider.x - oldX, rider.z - oldZ);
                rider.wheel += travelled * (onFoot(rider.personality) ? 5.3f : 3.125f);
            }
        }
    }
}

void Simulation::updateTraffic(float dt) {
    protection_ = std::max(0.0f, protection_ - dt);
    if (mode_ == RideMode::Lunch) updateLunchTraffic();
    else if (mode_ != RideMode::Preview) updateJunctions(dt);
    const auto previous = traffic;
    std::array<int, groupCount * groupSize + campusJunctions.size() * junctionSlots> nearby{};
    int nearCount = 0;
    for (int i = 0; i < trafficCount(); ++i) {
        if (previous[i].active && std::abs(previous[i].z - player.z) <= 68) nearby[nearCount++] = i;
    }
    for (int i = 0; i < trafficCount(); ++i) {
        Rider& rider = traffic[i];
        if (!rider.active) continue;
        if ((mode_ == RideMode::Class || mode_ == RideMode::Lunch) &&
            rider.junctionMotion == JunctionMotion::Road &&
            rider.personality != Personality::Controller && rider.z < player.z - 32) {
            rider.active = false;
            rider.removal = "32 m behind camera";
            continue;
        }
        if (mode_ != RideMode::Preview && (rider.z - player.z > 52 || (mode_ != RideMode::Class && rider.z - player.z < -18))) continue;
        if (rider.z < player.z - 14 && mode_ == RideMode::Preview) {
            const int group = i == 4 || i == 10 ? i - 1 : i;
            rider.z = player.z + 100 + (group * 17) % 55;
            rider.x = rider.homeX;
            rider.age = 0;
            rider.overlapping = false;
        }
        rider.reaction = std::max(0.0f, rider.reaction - dt);
        const bool controller = rider.personality == Personality::Controller;
        const bool pedestrian = onFoot(rider.personality);
        if (controller) {
            const bool stop = crossingStop(rider.z);
            rider.protesting = stop && std::abs(player.z - rider.z) < 1.9f && player.speed > 3.5f;
            rider.state = stop ? TrafficState::Waiting : TrafficState::Cruise;
            continue;
        }
        const float gap = rider.z - player.z;
        const bool sideTraffic = rider.junctionMotion != JunctionMotion::Road;
        const bool waiting = pedestrian && gap >= 20 && rider.age == 0;
        if (!waiting && !sideTraffic) rider.age += dt;
        if (!sideTraffic) rider.state = TrafficState::Cruise;
        float targetX = rider.homeX;
        float wanted = rider.speed;
        if (!sideTraffic && pedestrian) {
            const bool inRoad = std::abs(rider.x) < 3.36f;
            const bool moving = rider.controlled
                ? (inRoad || (crossingStop(rider.z) && gap < 19 && rider.age > 0.25f))
                : rider.age > 1.0f && !(rider.age > 1.8f && rider.age < 2.35f);
            const float oldX = rider.x;
            if (moving) rider.x = std::clamp(rider.x + rider.direction * rider.speed * dt, -3.9f, 3.9f);
            rider.wheel += std::abs(rider.x - oldX) * 5.3f;
            rider.state = rider.x == oldX ? TrafficState::Waiting : TrafficState::Crossing;
        } else if (!sideTraffic && rider.speed > 0) {
            if (rider.personality == Personality::Distracted) {
                const float drift = 1.10f * (1 + std::sin(rider.age * 0.68f - 1.5f));
                targetX -= std::copysign(drift, rider.homeX == 0 ? 1 : rider.homeX);
                rider.state = TrafficState::Drifting;
            }
            if (rider.personality == Personality::Social)
                wanted += 0.55f * std::sin(rider.age * 0.7f);
            float closest = 14;
            float leaderPace = wanted;
            for (int k = 0; k < nearCount; ++k) {
                const int j = nearby[k];
                if (j == i) continue;
                const Rider& leader = previous[j];
                const float ahead = (leader.z - rider.z) * rider.direction;
                if (ahead <= 0 || ahead >= closest) continue;
                if (leader.personality == Personality::Controller) {
                    if (crossingStop(leader.z)) {
                        closest = ahead;
                        leaderPace = 0;
                    }
                    continue;
                }
                if (std::abs(leader.x - rider.x) > 0.86f) continue;
                if (leader.direction == rider.direction || onFoot(leader.personality) ||
                    leader.junctionMotion != JunctionMotion::Road) {
                    closest = ahead;
                    leaderPace = onFoot(leader.personality) || leader.junctionMotion != JunctionMotion::Road ? 0 :
                                 leader.pace < 0 ? leader.speed : leader.pace;
                }
            }
            if ((mode_ == RideMode::Class || mode_ == RideMode::Lunch) && rider.direction > 0) {
                const float playerAhead = player.z - rider.z;
                if (playerAhead > 0 && playerAhead < closest &&
                    std::abs(player.x - rider.x) < 0.88f) {
                    closest = playerAhead;
                    leaderPace = player.speed;
                }
            }
            if (closest < 14) {
                wanted = std::min(wanted, std::max(0.0f, leaderPace + (closest - 3.0f) * 0.78f));
                if (wanted < rider.speed - 0.35f) rider.state = TrafficState::Following;
                if (rider.personality == Personality::Delivery && closest < 7)
                    rider.state = TrafficState::Braking;
                if ((rider.personality == Personality::Late || rider.personality == Personality::Racer ||
                     rider.personality == Personality::Delivery) && closest < 9 && leaderPace < wanted) {
                    const float passingLane = rider.homeX == 0 ? laneWidth : 0;
                    bool clear = true;
                    for (int k = 0; k < nearCount; ++k) {
                        const Rider& other = previous[nearby[k]];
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

        const float dx = player.x - rider.x;
        const float dz = player.z - rider.z;
        bool overlap = std::abs(dx) < (pedestrian ? .62f : .63f) &&
                       std::abs(dz) < (pedestrian ? .67f : .99f);
        if (rider.vehicle != Vehicle::None) {
            const float heading = rider.heading * .0174532925f;
            const float sine = std::sin(heading), cosine = std::cos(heading);
            const float along = dx * sine + dz * cosine;
            const float across = dx * cosine - dz * sine;
            overlap = std::abs(along) < vehicleLength(rider.vehicle) / 2 + .29f &&
                      std::abs(across) < vehicleWidth / 2 + .32f;
        }
        if (overlap) rider.touched = true;
        if (overlap && !rider.overlapping && protection_ == 0) {
            ++collisions_;
            ImpactKind kind = rider.obstacle ? ImpactKind::Static : pedestrian ? ImpactKind::Walker :
                rider.personality == Personality::Delivery ? ImpactKind::Delivery :
                sideTraffic ? ImpactKind::Side : rider.direction < 0 ? ImpactKind::Oncoming :
                std::abs(rider.x - player.x) > 0.33f ? ImpactKind::Side : ImpactKind::Rear;
            impact_ = {collisions_, i, rider.x > player.x ? -1.0f : 1.0f, collisions_ == 3, kind};
            protection_ = 1.1f;
            player.speed *= 0.68f;
            rider.reaction = 0.75f;
        }
        rider.overlapping = overlap;
    }
    if (mode_ != RideMode::Preview && mode_ != RideMode::Class && mode_ != RideMode::Lunch) {
        for (int group = 0; group < groupCount; ++group) {
            const int section = groups_[group];
            if (player.z > (section + 1) * 36.0f + 32.0f) {
                int next = section + groupCount;
                // Skip stale packets after jumping to a different part of the route.
                while (next * 36.0f + 17 < player.z + 36.0f) next += groupCount;
                placeGroup(group, next);
            }
        }
    }
}

float Simulation::bumpLift() const {
    if (bumpTime_ <= 0) return 0;
    const float progress = 1 - bumpTime_ / bumpDuration;
    constexpr float landing = .68f;
    constexpr float pi = 3.14159265f;
    if (progress < landing) return bumpHeight_ * std::sin(pi * progress / landing);
    return bumpHeight_ * .20f * std::sin(pi * (progress - landing) / (1 - landing));
}

float Simulation::bumpLean() const {
    return bumpSeverity_ * .24f * (bumpTime_ / bumpDuration) * std::sin(bumpTime_ * 38.f);
}

bool Simulation::bumpSurprised() const {
    return bumpTime_ > .12f && bumpSeverity_ > 0;
}

Signal Simulation::lunchSignal(int startTick) const {
    if (startTick < 0) return Signal::Prepare;
    const float phase = std::fmod((routeTicks_ - startTick) / 120.f, lunchCycle);
    return phase < lunchGreen ? Signal::Stop : phase < lunchAmber ? Signal::Go : Signal::Prepare;
}

void Simulation::updateLunchTraffic() {
    static_assert(sizeof(lunchRoad) / sizeof(lunchRoad[0]) + 1 <= groupCount * groupSize,
                  "Authored road traffic must fit before the junction slots");
    int slot = 0;
    for (const LunchRider& entry : lunchRoad) {
        Rider& rider = traffic[slot++];
        if (rider.id || entry.z - player.z > lunchTrafficLead || entry.z < player.z - 5) continue;
        rider = Rider{entry.x, entry.z, entry.speed};
        rider.id = nextRiderId_++;
        rider.spawnZ = entry.z;
        rider.homeX = entry.x;
        rider.direction = entry.direction;
        rider.personality = entry.type;
        rider.obstacle = entry.speed == 0;
    }

    const auto moveAcross = [&](Rider& rider, const CrossingMove& move, float z,
                                float phase, unsigned id) {
        if (rider.id != id) {
            rider = {};
            rider.id = id;
            rider.spawnZ = z;
        }
        const float t = phase - move.delay;
        rider.active = t >= 0 && t < move.duration;
        rider.removal = "crossing exit";
        if (!rider.active) return;
        const float fraction = t / move.duration;
        rider.x = move.direction * crossingExitX * (2 * fraction - 1);
        rider.z = z + move.offset + move.bend * fraction * fraction;
        rider.heading = std::atan2(move.direction * 2 * crossingExitX, 2 * move.bend * fraction) * 57.29578f;
        rider.vehicle = move.vehicle;
        rider.personality = move.type;
        rider.state = TrafficState::Crossing;
        rider.junctionMotion = JunctionMotion::Crossing;
        rider.wheel = 2 * crossingExitX * fraction * 3.125f;
    };

    Rider& merge = traffic[slot];
    constexpr unsigned mergeId = 9000;
    if (!merge.id && player.z >= lunchMergeZ - 19.f) {
        merge = Rider{4.3f, lunchMergeZ - 3.5f, 5.8f};
        merge.id = mergeId;
        merge.spawnZ = lunchMergeZ;
        merge.personality = Personality::Delivery;
        merge.junctionMotion = JunctionMotion::Turning;
    }
    if (merge.active && merge.id == mergeId && merge.junctionMotion == JunctionMotion::Turning) {
        merge.age += static_cast<float>(stepTime);
        const float fraction = std::min(1.f, merge.age / 2.1f);
        merge.x = 2.2f + 2.1f * (1-fraction) * (1-fraction);
        merge.z = lunchMergeZ - 3.5f + 7.f * fraction;
        merge.heading = std::atan2(-4.2f * (1-fraction), 7.f) * 57.29578f;
        merge.wheel = fraction * 23.f;
        if (fraction >= 1) {
            merge.homeX = merge.x;
            merge.junctionMotion = JunctionMotion::Road;
        }
    }

    const auto cross = [&](float z, int& start, int base, bool final) {
        if (start < 0 && player.z >= z - lunchJunctionLead) start = routeTicks_;
        if (start < 0) return;
        if (player.z > z + 32.f) {
            for (int i = 0; i < (final ? 5 : 1); ++i) {
                traffic[base + i].active = false;
                traffic[base + i].removal = "32 m behind camera";
            }
            return;
        }
        const float seconds = (routeTicks_ - start) / 120.f;
        const int cycle = static_cast<int>(seconds / lunchCycle);
        const float phase = seconds - cycle * lunchCycle;
        if (final) {
            const auto& wave = lunchWaves[cycle % 3];
            for (int i = 0; i < 4; ++i)
                moveAcross(traffic[base + i], wave[i], z, phase, 10000u + cycle * 4u + i);

            // The pedestrian waits on the reached sidewalk between mixed waves.
            // Alternate direction to keep position continuous across all cycle boundaries.
            Rider& walker = traffic[base + 4];
            if (!walker.id) {
                walker.id = 19500;
                walker.spawnZ = z + 4.4f;
                walker.personality = Personality::WalkGroup;
                walker.junctionMotion = JunctionMotion::Crossing;
            }
            const int previousCrossings = cycle / 3;
            const float side = previousCrossings % 2 ? -1.f : 1.f;
            const float walk = cycle % 3 == 2 ? std::clamp((phase - .85f) / 5.6f,0.f,1.f) : 0;
            walker.active = true;
            walker.x = side * 5.1f * (1 - 2 * walk);
            walker.z = walker.spawnZ;
            walker.heading = -side * 90.f;
            walker.state = walk > 0 && walk < 1 ? TrafficState::Crossing : TrafficState::Waiting;
            walker.wheel = (previousCrossings + walk) * 54.f;
        } else {
            const CrossingMove car{Personality::Leisure, Vehicle::Car, .15f, 4.6f, 0, 0, 1};
            moveAcross(traffic[base], car, z, phase, 20000u + cycle);
        }
    };
    cross(lunchEarlyCrossing, lunchEarlyTick_, groupCount * groupSize + junctionSlots, false);
    cross(lunchJunction, lunchFinalTick_, groupCount * groupSize, true);
}
