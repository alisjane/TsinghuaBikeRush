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
    score_ = {};
    bumpTime_ = bumpHeight_ = 0;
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
                bumpTime_ = .48f;
                bumpHeight_ = .055f + .185f * excess;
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
    if (mode_ == RideMode::Lunch && std::abs(position-lunchJunction)<.025f) {
        const float phase=std::fmod(elapsed(),12.f);
        return phase < 8.f ? Signal::Stop : phase < 11.f ? Signal::Go : Signal::Prepare;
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
    else for (int group = 0; group < groupCount; ++group) placeGroup(group, group);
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
            onFoot(rider.personality) || rider.obstacle || rider.junctionMotion != JunctionMotion::Road) continue;
        const float gap = rider.z - player.z;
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
        if (crossingHits_ == collisions_) award(280, "CLEAN CROSSING!", true);
    }
    if (!hit && player.speed >= 9.15f) {
        fastTime_ += dt;
        if (fastTime_ >= 5) {
            award(90, "FULL SPEED!", false);
            fastTime_ = 0;
        }
    } else fastTime_ = 0;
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
    const Encounter encounter = encounterAt(section);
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
                    } else if (side * rider.x < -19.0f) rider.active = false;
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
    if (mode_ == RideMode::Lunch) updateLunchCrossing();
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
        if (mode_ == RideMode::Class && rider.junctionMotion == JunctionMotion::Road &&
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
            if (mode_ == RideMode::Class && rider.direction > 0) {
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

        const float vehicleHalfLength = rider.vehicle == Vehicle::Shuttle ? 2.55f : 1.62f;
        const bool overlap = rider.vehicle != Vehicle::None
            ? std::abs(rider.x-player.x) < vehicleHalfLength+.29f && std::abs(rider.z-player.z) < 1.08f
            : std::abs(rider.x - player.x) < (pedestrian ? 0.62f : 0.63f)
              && std::abs(rider.z - player.z) < (pedestrian ? 0.67f : 0.99f);
        if (overlap && !rider.overlapping && protection_ == 0) {
            rider.touched = true;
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
    if (mode_ != RideMode::Preview && mode_ != RideMode::Class) {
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
    return bumpHeight_ * std::sin((.48f - bumpTime_) * 3.14159265f / .48f) *
           (bumpTime_ > 0 ? 1.f : 0.f);
}

float Simulation::bumpLean() const {
    return bumpHeight_ * (bumpTime_ / .48f) * std::sin(bumpTime_ * 35.f);
}

void Simulation::updateLunchCrossing() {
    if (std::abs(player.z-lunchEarlyCrossing)<48.f) {
        Rider& early=traffic[groupCount*groupSize+junctionSlots];
        const int cycle=static_cast<int>(elapsed()/19.f);
        const unsigned id=20000u+cycle;
        if (early.id!=id) { early={}; early.id=id; early.spawnZ=lunchEarlyCrossing; }
        const float t=std::fmod(elapsed(),19.f)-2.f;
        early.active=t>=0 && t<4.8f;
        early.x=-21.f+42.f*std::clamp(t/4.8f,0.f,1.f);
        early.z=lunchEarlyCrossing;
        early.heading=90;
        early.junctionMotion=JunctionMotion::Crossing;
        early.vehicle=cycle%2 ? Vehicle::Shuttle : Vehicle::Car;
    }
    if (player.z < lunchJunction - 46 || player.z > lunchJunction + 25) return;
    // Start off-screen. Each twelve-second wave reserves the whole crossing
    // for the vehicle, then the following riders, then an unobstructed gap.
    const int base = groupCount * groupSize;
    const float elapsedSeconds = elapsed();
    const int sequence = static_cast<int>(elapsedSeconds / 12.f);
    const int wave = sequence % 3;
    const float phase = elapsedSeconds - sequence * 12.f;
    const float direction = wave == 1 ? -1.f : 1.f;
    for (int slot=0;slot<4;++slot) {
        Rider& rider=traffic[base+slot];
        const unsigned id=10000u+sequence*4u+slot;
        if (rider.id != id) {
            rider = {};
            rider.id = id;
            rider.spawnZ = lunchJunction;
        }
        const float t = phase - (slot == 0 ? 0.f : 3.4f + .72f * (slot-1));
        const float duration = slot == 0 ? 4.8f : 3.55f;
        rider.active = t >= 0 && t < duration;
        rider.junctionMotion = JunctionMotion::Crossing;
        const float fraction = std::clamp(t/duration,0.f,1.f);
        rider.x = direction * (-21.f + 42.f * fraction);
        rider.z = lunchJunction + (slot == 0 ? 0 : 1.5f + slot * .77f);
        if (wave >= 1 && slot == 1) rider.z += 3.f*fraction*fraction;
        if (wave == 1 && slot == 2) rider.z += 3.f*fraction*fraction;
        rider.heading = direction * 90.f;
        if (wave >= 1 && slot == 1) rider.heading -= direction * 11.f * fraction;
        rider.vehicle = slot == 0 ? (wave == 1 ? Vehicle::Car : Vehicle::Shuttle) : Vehicle::None;
        rider.personality = slot == 1 || (wave == 1 && slot == 2) ? Personality::Delivery
                          : wave == 2 && slot == 3 ? Personality::WalkGroup : Personality::Social;
        rider.wheel = t*22.f;
    }
}
