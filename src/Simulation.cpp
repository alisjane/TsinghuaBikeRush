// Runs movement, traffic, contact, scoring and mission clocks without Raylib.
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
constexpr float crossingExitX = lunchArmEndX;
constexpr float lunchCycle = 12.f;
constexpr float lunchGreen = 6.8f;
constexpr float lunchAmber = lunchCycle - 1.5f;
constexpr float normalCycle = 13.f;
constexpr float normalAmber = 5.8f;
constexpr float normalRed = normalAmber + 2.5f;
constexpr float fullTurn = 6.2831853f;
constexpr float impactProtection = 1.1f;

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
    {0, 72, 3.8f, Personality::Leisure}, {.84f, 91, 3.4f, Personality::Leisure},
    {-2.2f, 98, 5.1f, Personality::Late, -1},
    {0, 103, 3.5f, Personality::Leisure}, {2.2f, 113, 4.0f, Personality::Social},
    {0, 114, 4.0f, Personality::Social}, {-3.9f, 126, 1.85f, Personality::Pedestrian},
    {-2.2f, 144, 5.8f, Personality::Delivery, -1}, {0, 151, 3.2f, Personality::Leisure},
    {2.2f, 179, 5.1f, Personality::Delivery, -1}, {-2.2f, 189, 4.3f, Personality::Leisure, -1},
    {2.2f, 29, 4.0f, Personality::Leisure}, {2.2f, 17, 7.6f, Personality::Delivery},
    {-2.2f, 57, 4.2f, Personality::Late, -1}, {2.2f, 124, 4.0f, Personality::Social},
    {2.2f, 105, 7.2f, Personality::Delivery}, {0, 139, 3.6f, Personality::Leisure},
    {-2.2f, 193, 4.2f, Personality::Social}, {2.2f, 218, 4.1f, Personality::Social}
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
    {{Personality::Leisure,Vehicle::Shuttle,0,4.6f,-.95f,0,1},
     {Personality::Social,Vehicle::None,1.25f,4.9f,1.35f,0,-1},
     {Personality::Social,Vehicle::None,1.65f,4.9f,1.35f,0,-1},
     {Personality::Social,Vehicle::None,1.95f,4.8f,1.35f,0,-1}},
    {{Personality::Leisure,Vehicle::Car,0,4.15f,-.95f,0,-1},
     {Personality::Leisure,Vehicle::Car,1.05f,4.15f,.95f,0,1},
     {Personality::Delivery,Vehicle::None,1.25f,4.8f,-.95f,-.62f,-1},
     {Personality::Delivery,Vehicle::None,2.10f,4.55f,.95f,.66f,1}},
    {{Personality::Leisure,Vehicle::Shuttle,0,4.65f,-.95f,0,-1},
     {Personality::Delivery,Vehicle::None,.95f,4.9f,1.05f,.68f,1},
     {Personality::Social,Vehicle::None,1.55f,4.8f,1.32f,0,1},
     {Personality::Social,Vehicle::None,1.85f,4.8f,-1.20f,0,-1}}
};

// The amber queue uses the same actor and the same starting position as
// the red-phase path, so a car's lamps never become a phantom obstacle.
void sampleCrossing(Rider& rider,const CrossingMove& move,float z,float phase,unsigned id,bool amber) {
    if (rider.id!=id) {
        rider={};
        rider.id=id;
        rider.spawnZ=z;
    }
    const float t=(phase-move.delay)/move.duration;
    rider.flashingHeadlights=amber && move.vehicle!=Vehicle::None;
    rider.active=rider.flashingHeadlights || (t>=0 && t<1);
    rider.removal="crossing exit";
    if (!rider.active) return;
    const float progress=std::max(0.f,t);
    rider.x=move.direction*crossingExitX*(2*progress-1);
    rider.z=z+move.offset+move.bend*progress*progress;
    rider.heading=std::atan2(move.direction*2*crossingExitX,2*move.bend*progress)*57.29578f;
    rider.vehicle=move.vehicle;
    rider.personality=move.type;
    rider.state=rider.flashingHeadlights ? TrafficState::Waiting : TrafficState::Crossing;
    rider.junctionMotion=JunctionMotion::Crossing;
    rider.speed=rider.flashingHeadlights ? 0.f : 2*crossingExitX/move.duration;
    rider.setTravel(2 * crossingExitX * progress);
}

float nearestLane(float x) {
    return std::round(x / laneWidth) * laneWidth;
}

void advance(Rider& rider, float distance) {
    rider.z += distance;
    rider.roll(std::abs(distance));
}
}

// Distance divided by wheel radius gives radians. The crank turns more slowly through
// a fixed ratio. Wrapping the two angles separately avoids large inputs to the renderer.
void Rider::roll(float metres) {
    const float rotation = metres / wheelRadius;
    wheel = std::fmod(wheel + rotation, fullTurn);
    crank = std::fmod(crank + rotation * pedalGear, fullTurn);
}

// A sampled path starts at phase zero and derives the pose from total path distance.
void Rider::setTravel(float metres) {
    wheel = crank = 0;
    roll(metres);
}

Simulation::Simulation() {
    reset();
}

void Simulation::reset() {
    activeRoute_ = false;
    mode_ = RideMode::Preview;
    impact_ = {};
    score_ = {};
    bumpTime_ = bumpHeight_ = bumpSeverity_ = bumpZ_ = 0;
    lunchEarlyTick_ = lunchSecondTick_ = lunchFinalTick_ = -1;
    rescueTicks_ = 0;
    recovery_ = 0;
    trafficCalls_ = {};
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
    bellHeld_ = braking_ = charging_ = false;
    chargeIntensity_=0;
    bellRemaining_ = brakePuffDelay_ = 0;
    gaugeSpeed_ = startingSpeed;
    brakeDust_ = {};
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
        rider.id = nextRiderId_++;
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
    if (result_ != RouteResult::Riding && !rescuing()) return 0;
    // Catch up through ordinary hitches. Limit catch-up after a long stall.
    pendingTime_ += std::clamp(frameTime, 0.0f, maxFrameTime);
    float advanced = 0;
    while (pendingTime_ >= stepTime && (result_ == RouteResult::Riding || rescuing())) {
        if (rescuing()) {
            ++rescueTicks_;
            updateTraffic(static_cast<float>(stepTime));
        } else {
            step(static_cast<float>(stepTime), input);
        }
        pendingTime_ -= stepTime;
        advanced += static_cast<float>(stepTime);
    }
    return advanced;
}

void Simulation::step(float dt, Input input) {
    // The two arcade missions steer continuously. Legacy modes retain their lane targets.
    const bool continuous = mode_ == RideMode::Class || mode_ == RideMode::Lunch;
    bumpTime_ = std::max(0.f,bumpTime_-dt);
    if (recovery_ > 0) {
        recovery_ = std::max(0.f, recovery_ - dt);
        if (recovery_ > .30f) return; // Brief impact stop before automatic recovery.
        input = {0, false, false, true};
    }
    updateSteering(dt,input.steer,continuous);

    const float previousZ = player.z;
    const int previousHits = collisions_;
    const float previousSpeed = player.speed;
    updatePace(dt,input,continuous);
    advance(player, (previousSpeed + player.speed) * 0.5f * dt);
    updatePlayerEffects(dt, input, previousSpeed);
    if (mode_ == RideMode::Lunch) {
        for (float bump : lunchBumps) {
            if (previousZ < bump && player.z >= bump) {
                const float excess = std::clamp((player.speed - 5.f) / 5.f,0.f,1.f);
                bumpTime_ = bumpDuration;
                bumpZ_ = bump;
                bumpSeverity_ = excess * excess * (3.f - 2.f * excess);
                bumpHeight_ = .065f + .63f * bumpSeverity_;
                player.speed *= 1 - .35f * bumpSeverity_;
            }
        }
    }

    if (activeRoute_) {
        updateTraffic(dt);
        gaugeSpeed_+=(player.speed-gaugeSpeed_)*(1-std::exp(-18*dt));
        ++routeTicks_;
        if (impact_.kind == ImpactKind::MotorVehicle || collisions_ >= 3) result_ = RouteResult::Collision;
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

// Move the steering target first. The rider, lean and camera approach it at different rates.
void Simulation::updateSteering(float dt,int requestedSteer,bool continuous) {
    const int steer = std::clamp(requestedSteer,-1,1);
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

    float offset = mode_ == RideMode::Lunch ? bumpLean() * .28f : 0.f;
    if (mode_ == RideMode::Class && impact_.serial && impact_.kind != ImpactKind::RecoverableMotor) {
        // An ordinary impact deflects the bicycle without choosing a new lane for the player.
        const float age = impactProtection - protection_;
        if (age < .36f) offset = impact_.direction * .59f * std::sin(age/.36f*(fullTurn*.5f));
    }
    const float dx = std::clamp(steeringTarget_ + offset,-steeringLimit,steeringLimit) - player.x;
    player.x += dx * (1 - std::exp(-12 * dt));
    const float leanTarget = std::clamp(dx * 0.22f, -0.35f, 0.35f);
    player.lean += (leanTarget - player.lean) * (1 - std::exp(-10 * dt));
    cameraX_ += (player.x - cameraX_) * (1 - std::exp(-5 * dt));
}

// Select the rider's speed for this tick. The caller integrates travel using the
// average of the previous and updated speeds.
void Simulation::updatePace(float dt,Input input,bool continuous) {
    constexpr float stopSeconds=.4f;
    constexpr float brakeDeceleration=3.f; // Metres per second squared.
    constexpr float pedalAcceleration=1.8f;
    const float previousSpeed=player.speed;
    if (input.emergencyBrake) {
        if (!emergencyHeld_) emergencyDeceleration_ = previousSpeed / stopSeconds;
        player.speed = std::max(0.0f, previousSpeed - emergencyDeceleration_ * dt);
        if (player.speed < 0.001f) player.speed = 0;
        resumeCruise_ = true;
    } else if (input.brake) {
        player.speed = std::max(0.0f, previousSpeed - brakeDeceleration * dt);
        resumeCruise_ = false;
    } else if (input.accelerate) {
        player.speed = std::min(maxSpeed, previousSpeed + pedalAcceleration * dt);
    } else if (resumeCruise_ || continuous) {
        player.speed = previousSpeed + std::clamp(startingSpeed - previousSpeed, -1.6f * dt, 3.0f * dt);
    }
    emergencyHeld_ = input.emergencyBrake;
    if (!emergencyHeld_ && player.speed >= startingSpeed) resumeCruise_ = false;
}

// Offer a sidestep only if the destination leaves room around the player and nearby traffic.
bool Simulation::safeBellStep(const Rider& rider, float target) const {
    const float nearEdge = std::min(rider.x, target);
    const float farEdge = std::max(rider.x, target);
    if (std::abs(player.x - target) < .8f) return false;
    return std::none_of(traffic.begin(), traffic.end(), [&](const Rider& other) {
        if (&other == &rider || !other.active) return false;
        const bool motor = other.vehicle != Vehicle::None;
        const float width = motor ? vehicleLength(other.vehicle) / 2 + .56f : .88f;
        const float length = motor ? width : 1.5f;
        const bool side=other.junctionMotion!=JunctionMotion::Road;
        const float angle=other.heading*.01745329252f;
        const float nextX=other.x+(side ? std::sin(angle)*other.speed*.28f : 0.f);
        const float nextZ=other.z+(side ? std::cos(angle) : other.direction)*other.speed*.28f;
        const float nextRiderZ = rider.z + rider.direction * rider.speed * .28f;
        const bool now=other.x>nearEdge-width && other.x<farEdge+width && std::abs(other.z-rider.z)<length;
        const bool soon=nextX>nearEdge-width && nextX<farEdge+width && std::abs(nextZ-nextRiderZ)<length;
        return now || soon;
    });
}

void Simulation::updatePlayerEffects(float dt, Input input, float previousSpeed) {
    charging_ = input.accelerate && !input.brake && !input.emergencyBrake;
    const float charge=charging_ ? std::clamp((player.speed-3.f)/7.f,0.f,1.f) : 0.f;
    chargeIntensity_+=(charge-chargeIntensity_)*(1-std::exp(-10*dt));
    braking_ = (input.brake || input.emergencyBrake) && previousSpeed > player.speed && previousSpeed > .08f;
    for (DeliveryDust& puff : brakeDust_) puff.remaining = std::max(0.f, puff.remaining - dt);
    brakePuffDelay_ = std::max(0.f, brakePuffDelay_ - dt);
    if (braking_ && brakePuffDelay_ == 0) {
        auto puff = std::find_if(brakeDust_.begin(), brakeDust_.end(),
                                 [](const DeliveryDust& p) { return p.remaining == 0; });
        if (puff != brakeDust_.end()) *puff = {player.x, player.z - .67f, brakeDustSeconds};
        brakePuffDelay_ = .045f;
    }

    bellRemaining_ = std::max(0.f, bellRemaining_ - dt);
    const bool ring = input.bell && !bellHeld_ && bellRemaining_ <= .0001f;
    bellHeld_ = input.bell;
    if (!ring) return;
    bellRemaining_ = playerBellSeconds;
    for (Rider& rider : traffic) {
        const bool walker = rider.personality == Personality::Pedestrian ||
                            rider.personality == Personality::WalkGroup;
        const bool slowBike = rider.personality == Personality::Leisure && rider.vehicle == Vehicle::None &&
                              rider.direction > 0 && (rider.pace < 0 ? rider.speed : rider.pace) < player.speed;
        const float ahead = rider.z - player.z;
        if (!rider.active || rider.obstacle || !(walker || slowBike) ||
            ahead < .65f || ahead > playerBellRange || std::abs(rider.x - player.x) > 1.35f) continue;
        const float side = rider.x < player.x ? -1.f : 1.f;
        const float edge = walker ? 4.48f : 2.61f;
        for (float sign : {side, -side}) {
            const float target = std::clamp(rider.x + sign * 1.18f, -edge, edge);
            if (std::abs(target - rider.x) < .48f || !safeBellStep(rider, target)) continue;
            rider.yieldX = target;
            rider.yieldTime = 1.05f;
            break;
        }
    }
}

// Read the same approach-triggered clock that places actors in each crossing.
float Simulation::signalPhase(float position) const {
    return std::fmod(elapsed() + position * .021f + normalCycle, normalCycle);
}

Signal Simulation::junctionSignal(float position) const {
    return signalReading(position).phase;
}

SignalReading Simulation::signalReading(float position) const {
    if (mode_ == RideMode::Lunch) {
        int start = -2;
        if (std::abs(position - lunchJunction) < .025f) start = lunchFinalTick_;
        if (std::abs(position - lunchEarlyCrossing) < .025f) start = lunchEarlyTick_;
        if (std::abs(position - lunchSecondCrossing) < .025f) start = lunchSecondTick_;
        if (start != -2) {
            if (start < 0) return {};
            const float phase = lunchPhase(start);
            if (phase < lunchGreen) return {Signal::Stop, lunchGreen - phase};
            if (phase < lunchAmber) return {Signal::Go, lunchAmber - phase};
            return {Signal::Prepare, lunchCycle - phase + lunchGreen};
        }
    }
    const float phase = signalPhase(position);
    if (phase < normalAmber) return {Signal::Go, normalAmber - phase};
    const Signal state = phase < (mode_ == RideMode::Class ? normalRed : 7.f) ? Signal::Prepare : Signal::Stop;
    return {state, normalCycle - phase};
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
        {10.6f, 0, 6.2f, Personality::Delivery, 1}, {94, -1, 4.1f, Personality::Racer, -1},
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
        // A pass must start behind this rider. Store the closest lateral gap while side by side.
        if (gap >= 1.5f) rider.ledPlayer = true;
        if (!rider.ledPlayer) continue;
        if (std::abs(gap) < 2.2f) rider.nearDistance = std::min(rider.nearDistance, std::abs(player.x - rider.x));
        // Mark the pass once even when contact or insufficient clearance disqualifies its points.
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
    // Work in 120 Hz ticks so an exact whole-point bonus stays whole.
    const int remainingTicks = std::max(0,definition().seconds * 120 - routeTicks_);
    return {1000,remainingTicks * 20 / 120,std::max(0,2-collisions_) * 300,score_.points};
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
    if (mode_ == RideMode::Class) {
        updateAlgebraJunction();
        return;
    }
    const float period = campusBlocks.size() * campusBlockMetres;
    for (int index = 0; index < static_cast<int>(campusJunctions.size()); ++index) {
        float& z = junctionPositions_[index];
        const int base = groupCount * groupSize + index * junctionSlots;
        if (player.z > z + 21) {
            // Realign directly after an unusually large position jump.
            z += period * (1 + std::floor((player.z - z - 21) / period));
            junctionCycles_[index] = -1;
            for (int i = 0; i < junctionSlots; ++i) traffic[base + i].active = false;
        }
        if (z - player.z > 56) continue;
        const float phase = signalPhase(z);
        const int cycle = static_cast<int>((elapsed() + z * 0.021f + 13.0f) / 13.0f);
        if (junctionCycles_[index] < 0 ||
            (junctionCycles_[index] != cycle && phase < 1.0f && z - player.z > 7))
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
                if (onFoot(rider.personality)) rider.wheel += travelled * 5.3f;
                else rider.roll(travelled);
            }
        }
    }
}

void Simulation::updateAlgebraJunction() {
    const float z = junctionPositions_[0];
    if (std::abs(z - player.z) > 54.f) return;
    const float phase = signalPhase(z) - normalRed;
    const auto cycle = static_cast<unsigned>((elapsed() + z * .021f + normalCycle) / normalCycle);
    const int base = groupCount * groupSize;
    Rider& controller = traffic[base];
    if (controller.personality != Personality::Controller) {
        controller = Rider{4.25f, z};
        controller.personality = Personality::Controller;
        controller.id = nextRiderId_++;
    }
    // The two motor lanes and the two zebra crossings have separate paths.
    // Bicycle followers start behind their lane's vehicle at a measured gap.
    const CrossingMove moves[]{
        {Personality::Leisure, Vehicle::Car, 0, 4.05f, -.93f, 0, 1},
        {Personality::Leisure, cycle % 2 ? Vehicle::Shuttle : Vehicle::Car, .30f, 4.05f, .93f, 0, -1},
        {Personality::Delivery, Vehicle::None, .52f, 4.05f, -.93f, -.25f, 1},
        {Personality::Late, Vehicle::None, .60f, 4.05f, .93f, .25f, -1},
    };
    for (int i=0;i<4;++i)
        sampleCrossing(traffic[base+i+1],moves[i],z,phase,30000u+cycle*8u+i,
                       phase>=-2.5f && phase<0);
    for (int i = 0; i < 3; ++i) {
        Rider& walker = traffic[base + 5 + i];
        if (walker.junctionMotion != JunctionMotion::Crossing) {
            walker.id = nextRiderId_++;
            walker.personality = Personality::WalkGroup;
            walker.variant = i;
            walker.junctionMotion = JunctionMotion::Crossing;
            walker.spawnZ = z + (i == 0 ? -4.25f : 4.2f + .6f * (i - 1));
        }
        const int side = (cycle + i) % 2 ? 1 : -1;
        const float t = std::clamp((phase - .23f - .23f * i) / 3.95f, 0.f, 1.f);
        walker.active = true;
        walker.x = side * 4.51f * (1 - 2 * t);
        walker.z = walker.spawnZ;
        walker.heading = -side * 90.f;
        walker.state = t > 0 && t < 1 ? TrafficState::Crossing : TrafficState::Waiting;
        walker.speed=walker.state==TrafficState::Crossing ? 9.02f/3.95f : 0.f;
        walker.wheel = (cycle + t) * 48.f;
    }
}

RescuePosition Simulation::rescuePosition() const {
    const auto ease = [](float value) {
        const float t = std::clamp(value,0.f,1.f);
        return t*t*(3.f-2.f*t);
    };
    const float elapsed = rescueTime();
    const float fallenX = std::clamp(player.x+impact_.direction*.62f,-2.8f,2.8f);
    return {std::clamp(fallenX*.40f-impact_.direction*.82f,-1.9f,1.9f),
            player.z-17.f+15.6f*ease((elapsed-.55f)/1.55f)+4.8f*ease((elapsed-3.75f)/1.25f)};
}

void Simulation::updateTraffic(float dt) {
    protection_ = std::max(0.0f, protection_ - dt);
    for (TrafficCall& call : trafficCalls_) call.remaining = std::max(0.f, call.remaining - dt);
    if (mode_ == RideMode::Lunch) updateLunchTraffic();
    else if (mode_ != RideMode::Preview) updateJunctions(dt);
    // After advancing crossing placements, copy the riders. Passing decisions read this
    // snapshot so a neighbour in an earlier array slot cannot update before it is read.
    TrafficSnapshot snapshot{traffic};
    for (int slot = 0; slot < trafficCount(); ++slot) {
        const Rider& prior = snapshot.riders[slot];
        if (prior.active && std::abs(prior.z - player.z) <= 68)
            snapshot.nearby[snapshot.count++] = slot;
    }
    for (int slot = 0; slot < trafficCount(); ++slot) {
        Rider& rider = traffic[slot];
        if (!prepareTrafficSlot(rider, slot)) continue;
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
        rider.yieldTime = std::max(0.f, rider.yieldTime - dt);
        const float yieldBlend = std::clamp(rider.yieldTime * 4.f, 0.f, 1.f);
        const bool yielding = yieldBlend > 0 && safeBellStep(rider, rider.yieldX);
        const bool waiting = pedestrian && gap >= 20 && rider.age == 0;
        if (!waiting && !sideTraffic) rider.age += dt;
        if (!sideTraffic) rider.state = TrafficState::Cruise;
        if (!sideTraffic && pedestrian) {
            const bool inRoad = std::abs(rider.x) < 3.36f;
            const bool moving = rider.controlled
                ? (inRoad || (crossingStop(rider.z) && gap < 19 && rider.age > 0.25f))
                : rider.age > 1.0f && !(rider.age > 1.8f && rider.age < 2.35f);
            const float oldX = rider.x;
            if (moving) rider.x = std::clamp(rider.x + rider.direction * rider.speed * dt, -3.9f, 3.9f);
            if (yielding) rider.x += (rider.yieldX - rider.x) * std::min(1.f, dt * 6.f) * yieldBlend;
            rider.wheel += std::abs(rider.x - oldX) * 5.3f;
            rider.state = rider.x == oldX ? TrafficState::Waiting : TrafficState::Crossing;
        } else if (!sideTraffic && rider.speed > 0) {
            updateRoadRider(rider, slot, snapshot, dt, yielding, yieldBlend);
        }
        if (sideTraffic && pedestrian && yielding) {
            const float offset = std::clamp(rider.yieldX - rider.x, -.85f, .85f);
            rider.x += offset * std::min(yieldBlend, (1.05f - rider.yieldTime) * 4.f);
        }

        if (mode_==RideMode::Lunch || mode_==RideMode::Class) updateTrafficCall(rider,dt);
        if (rider.personality == Personality::Delivery) updateDeliveryDust(rider, dt, sideTraffic);
        checkTrafficContact(rider, slot, pedestrian, sideTraffic);
    }
    recycleLegacyTraffic();
}

bool Simulation::prepareTrafficSlot(Rider& rider, int slot) {
    if (!rider.active) return false;
    if (mode_ == RideMode::Lunch && rider.vehicle != Vehicle::None &&
        rider.junctionMotion == JunctionMotion::Road && rider.z - player.z > 36.f) {
        rider.active = false;
        rider.removal = "ahead of camera";
        return false;
    }
    if ((mode_ == RideMode::Class || mode_ == RideMode::Lunch) &&
        rider.junctionMotion == JunctionMotion::Road &&
        rider.personality != Personality::Controller && rider.z < player.z - 32) {
        rider.active = false;
        rider.removal = "32 m behind camera";
        return false;
    }
    if (mode_ != RideMode::Preview && (rider.z - player.z > 52 || (mode_ != RideMode::Class && rider.z - player.z < -18))) return false;
    if (rider.z < player.z - 14 && mode_ == RideMode::Preview) {
        const int group = slot == 4 || slot == 10 ? slot - 1 : slot;
        rider.z = player.z + 100 + (group * 17) % 55;
        rider.x = rider.homeX;
        rider.age = 0;
        rider.overlapping = false;
    }
    return true;
}

Simulation::TrafficNeighbours Simulation::scanTraffic(
    const Rider& rider, int slot, const TrafficSnapshot& snapshot) const {
    TrafficNeighbours neighbours;
    neighbours.leaderPace = rider.speed;
    neighbours.passRider = rider.passTarget.player ? &player : nullptr;
    for (int k = 0; k < snapshot.count; ++k) {
        const int j = snapshot.nearby[k];
        if (j == slot) continue;
        const Rider& other = snapshot.riders[j];
        if (rider.passTarget.riderId && other.id == rider.passTarget.riderId) neighbours.passRider = &other;
        if (rider.personality == Personality::Social && other.personality == Personality::Social &&
            other.junctionMotion == JunctionMotion::Road && other.direction == rider.direction &&
            std::abs(other.homeX - rider.homeX) > 1.f && std::abs(other.spawnZ - rider.spawnZ) <= 4.5f &&
            (!neighbours.partner || std::abs(other.spawnZ - rider.spawnZ) < std::abs(neighbours.partner->spawnZ - rider.spawnZ)))
            neighbours.partner = &other;
        const float ahead = (other.z - rider.z) * rider.direction;
        if (ahead <= 0) continue;
        if (mode_ == RideMode::Lunch && ahead < 11.f && other.junctionMotion == JunctionMotion::Road &&
            !onFoot(other.personality) && other.direction != rider.direction &&
            std::abs(other.homeX-rider.homeX) < .85f) neighbours.oncoming = true;
        if (ahead >= neighbours.closest) continue;
        if (other.personality == Personality::Controller) {
            if (crossingStop(other.z)) {
                neighbours.closest = ahead;
                neighbours.leaderPace = 0;
                neighbours.leader = {};
            }
            continue;
        }
        if (std::abs(other.x-rider.x) > (other.vehicle != Vehicle::None ? 1.25f : .86f)) continue;
        const bool crossing = onFoot(other.personality) || other.junctionMotion != JunctionMotion::Road;
        if (other.direction == rider.direction || crossing) {
            neighbours.closest = std::max(0.f,ahead-(other.vehicle != Vehicle::None ? vehicleLength(other.vehicle)*.45f : 0.f));
            neighbours.leader = crossing ? PassTarget{} : PassTarget{other.id, false};
            neighbours.leaderPace = crossing ? 0 : other.pace < 0 ? other.speed : other.pace;
        }
    }
    return neighbours;
}

bool Simulation::passingLaneClear(const Rider& rider, int slot, const TrafficSnapshot& snapshot,
                                  float lane, bool returning) const {
    const auto occupies = [&](const Rider& other) {
        const float separation = (other.z - rider.z) * rider.direction;
        const float width = other.vehicle == Vehicle::None ? 1.05f : 1.43f;
        const float reach = other.vehicle == Vehicle::None ? 0.f : vehicleLength(other.vehicle) * .5f;
        const float ahead = other.direction != rider.direction ? 26.f : returning ? 5.f : 14.f;
        return std::abs(other.x - lane) < width && separation > -(returning ? 2.9f : 5.f) - reach &&
               separation < ahead + reach;
    };
    if ((mode_ == RideMode::Class || mode_ == RideMode::Lunch) && occupies(player)) return false;
    for (int k = 0; k < snapshot.count; ++k) {
        const int j = snapshot.nearby[k];
        if (j != slot && occupies(snapshot.riders[j])) return false;
    }
    return true;
}

void Simulation::updateRoadRider(Rider& rider, int slot, const TrafficSnapshot& snapshot,
                                 float dt, bool yielding, float yieldBlend) {
    float targetX = rider.homeX;
    float wanted = rider.speed;
    if (rider.personality == Personality::Distracted) {
        const float phase = rider.age * .86f + rider.variant * .35f;
        targetX = rider.homeX * .34f + 1.62f * std::sin(phase - 1.2f);
        rider.state = TrafficState::Drifting;
    }
    if (rider.personality == Personality::Leisure && rider.vehicle == Vehicle::None)
        targetX += .12f * std::sin(rider.age * 1.1f + rider.variant);
    auto [closest, leaderPace, leader, partner, passRider, oncoming] =
        scanTraffic(rider, slot, snapshot);
    if (partner) {
        const float lead = std::clamp((partner->spawnZ - rider.spawnZ) * rider.direction, -1.55f, 1.55f);
        const float gapError = (partner->z - rider.z) * rider.direction - lead;
        const float rhythm = (rider.age + partner->age) * .5f;
        wanted = (rider.speed + partner->speed) * .5f + std::clamp(gapError * .38f, -.65f, .65f);
        const float center = (rider.homeX + partner->homeX) * .5f;
        targetX = center + (rider.homeX - center) * .82f + .55f * std::sin(rhythm * 1.15f);
    }
    if ((mode_ == RideMode::Class || mode_ == RideMode::Lunch) && rider.direction > 0) {
        const float playerAhead = player.z - rider.z;
        if (playerAhead > 0 && playerAhead < closest &&
            std::abs(player.x - rider.x) < 0.88f) {
            closest = playerAhead;
            leaderPace = player.speed;
            leader = {0, true};
        }
    }
    if (closest < 14) {
        wanted = std::min(wanted, std::max(0.0f, leaderPace + (closest - 3.0f) * 0.78f));
        if (wanted < rider.speed - 0.35f) rider.state = TrafficState::Following;
        if (rider.personality == Personality::Delivery && closest < 7)
            rider.state = TrafficState::Braking;
    }
    const bool delivery = rider.personality == Personality::Delivery;
    const bool racer = rider.personality == Personality::Racer;
    const bool late = rider.personality == Personality::Late;
    if (delivery || racer || late) {
        // Check both lanes against the same snapshot before committing or returning.
        if (rider.passTarget && (!passRider || (passRider->z - rider.z) * rider.direction <= -3.2f) &&
            passingLaneClear(rider, slot, snapshot, rider.homeX, true)) rider.passTarget = {};
        if (!rider.passTarget && leader && closest < (delivery ? 11.f : racer ? 9.f : 6.5f) &&
            rider.speed > leaderPace + (delivery ? .85f : 1.1f)) {
            const float lane = std::abs(rider.homeX) < 1.f ? rider.direction * laneWidth : 0.f;
            if (passingLaneClear(rider, slot, snapshot, lane, false)) {
                rider.passTarget = leader;
                rider.passLane = lane;
            }
        }
        if (rider.passTarget) {
            rider.state = TrafficState::Passing;
            targetX = rider.passLane;
            const bool inLane = std::abs(rider.x - rider.passLane) < .76f;
            if (inLane && closest >= 7.5f && delivery)
                wanted = std::min(maxSpeed, rider.speed + 1.1f);
            else if (closest >= 8.f) wanted = rider.speed;
        }
    }
    if (mode_ == RideMode::Lunch && rider.vehicle == Vehicle::None) {
        if (oncoming && !rider.passTarget)
            targetX = std::clamp(targetX-rider.direction*1.05f,-2.58f,2.58f);
    }
    if (mode_ == RideMode::Lunch && rider.direction > 0 && rider.z > lunchArrival-12.f) {
        // Divert campus traffic to the side walks before the pedestrian forecourt.
        if (rider.vehicle == Vehicle::None) {
            const float side = std::abs(rider.homeX) > .3f ? std::copysign(1.f,rider.homeX) :
                               (rider.id % 2 == 0 ? -1.f : 1.f);
            const float sidePath = 5.60f + .26f*(rider.id%3);
            const float stopZ = lunchArrival-5.9f-.55f*(rider.id%4);
            targetX = side * sidePath;
            wanted = std::min(wanted,std::max(0.f,(stopZ-rider.z)*1.35f));
            rider.deliveryBurst = 0;
        } else {
            wanted = std::min(wanted,std::max(0.f,(lunchArrival-6.8f-rider.z)*1.20f));
        }
    }
    if (rider.reaction > 0) {
        wanted *= 0.55f;
        rider.state = TrafficState::Recovering;
    }
    if (delivery) {
        const bool passing = rider.passTarget && rider.state == TrafficState::Passing &&
                             (mode_ != RideMode::Lunch || rider.z <= lunchArrival - 12.f);
        rider.deliveryBurst = passing ? .48f : std::max(0.f, rider.deliveryBurst - dt);
    }
    if (yielding) targetX += (rider.yieldX - targetX) * yieldBlend;
    if (rider.pace < 0) rider.pace = rider.speed;
    const float oldX = rider.x;
    rider.x += (targetX - rider.x) * std::min(1.0f, dt * 2.3f);
    const float anticipatedLean = (targetX - oldX) * (rider.personality == Personality::Distracted ? .86f : .51f);
    rider.lean += (std::clamp(anticipatedLean, -.32f, .32f) - rider.lean) * dt * 7;
    rider.pace += std::clamp(wanted - rider.pace, -4.8f * dt, 2.9f * dt);
    advance(rider, rider.direction * rider.pace * dt);
    if (rider.personality==Personality::Delivery)
        rider.deliveryHeading = std::atan2(rider.x-oldX,rider.direction*rider.pace*dt)*57.29578f;
}

void Simulation::updateDeliveryDust(Rider& rider, float dt, bool sideTraffic) {
    if (sideTraffic) rider.deliveryHeading = rider.heading;
    rider.dustCooldown = std::max(0.f,rider.dustCooldown-dt);
    for (DeliveryDust& puff : rider.dust) puff.remaining = std::max(0.f,puff.remaining-dt);
    if (rider.passTarget && rider.state == TrafficState::Passing && rider.deliveryBurst > .19f &&
        rider.dustCooldown == 0) {
        auto puff = std::find_if(rider.dust.begin(),rider.dust.end(),
                                 [](const DeliveryDust& dust) { return dust.remaining == 0; });
        if (puff != rider.dust.end()) {
            const float angle = rider.deliveryHeading*.0174532925f;
            *puff = {rider.x-std::sin(angle)*.72f,rider.z-std::cos(angle)*.72f,deliveryDustSeconds};
            rider.dustCooldown = .16f;
        }
    }
}

void Simulation::checkTrafficContact(Rider& rider, int slot, bool pedestrian, bool sideTraffic) {
    if (result_ != RouteResult::Riding) return;
    const float dx = player.x - rider.x;
    const float dz = player.z - rider.z;
    bool overlap = std::abs(dx) < (pedestrian ? .62f : .63f) &&
                   std::abs(dz) < (pedestrian ? .67f : .99f);
    // Motor bodies are longer than bikes. Measure overlap along their current heading.
    if (rider.vehicle != Vehicle::None) {
        const float heading = rider.heading * .0174532925f;
        const float sine = std::sin(heading), cosine = std::cos(heading);
        const float along = dx * sine + dz * cosine;
        const float across = dx * cosine - dz * sine;
        overlap = std::abs(along) < vehicleLength(rider.vehicle) / 2 + .29f &&
                  std::abs(across) < vehicleWidth / 2 + .32f;
    }
    if (overlap) rider.touched = true;
    const bool motor = rider.vehicle != Vehicle::None;
    const bool fatalMotor = mode_ == RideMode::Lunch && motor;
    // Ordinary damage requires a new overlap and expired protection. A Lunch motor
    // impact is fatal even inside the protection window.
    if (overlap && (fatalMotor || (!rider.overlapping && protection_ == 0))) {
        ++collisions_;
        ImpactKind kind = fatalMotor ? ImpactKind::MotorVehicle : motor ? ImpactKind::RecoverableMotor :
            rider.obstacle ? ImpactKind::Static : pedestrian ? ImpactKind::Walker :
            rider.personality == Personality::Delivery ? ImpactKind::Delivery :
            sideTraffic ? ImpactKind::Side : rider.direction < 0 ? ImpactKind::Oncoming :
            std::abs(rider.x - player.x) > 0.33f ? ImpactKind::Side : ImpactKind::Rear;
        impact_ = {collisions_, slot, rider.x > player.x ? -1.0f : 1.0f,
                   fatalMotor || collisions_ == 3, kind, player.x, player.z, player.wheel, player.crank};
        protection_ = impactProtection;
        if (fatalMotor) {
            result_ = RouteResult::Collision;
            player.speed = 0;
        } else {
            player.speed *= motor ? .45f : .68f;
            rider.reaction = .75f;
            if ((mode_ == RideMode::Lunch || motor) && collisions_ < 3) {
                recovery_ = motor ? .53f : .42f;
                const float recoil = motor ? .76f : .42f;
                steeringTarget_ = std::clamp(player.x + impact_.direction * recoil, -2.73f, 2.73f);
            }
        }
    }
    rider.overlapping = overlap;
}

void Simulation::recycleLegacyTraffic() {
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

float Simulation::bumpPitch() const {
    const float phase = 1-bumpTime_/bumpDuration;
    if (phase >= .80f) return 0;
    return -(6.f+19.f*bumpSeverity_)*std::sin(phase/.80f*6.2831853f);
}

float Simulation::bumpLanding() const {
    return std::clamp((.34f*bumpDuration-bumpTime_)/(.34f*bumpDuration),0.f,1.f);
}

bool Simulation::bumpSurprised() const {
    return bumpTime_ > .12f && bumpSeverity_ > .18f;
}

float Simulation::lunchPhase(int startTick) const {
    constexpr int cycleTicks = static_cast<int>(lunchCycle * 120);
    return ((routeTicks_ + rescueTicks_ - startTick) % cycleTicks) / 120.f;
}

void Simulation::updateTrafficCall(Rider& rider, float dt) {
    rider.bellCooldown = std::max(0.f, rider.bellCooldown - dt);
    if (rider.bellCooldown > 0 || rider.obstacle || onFoot(rider.personality)) return;
    const bool horn = rider.vehicle != Vehicle::None || rider.personality==Personality::Delivery;
    const bool dense = mode_==RideMode::Lunch;
    const float ahead = rider.z-player.z;
    const float range = rider.vehicle!=Vehicle::None ? 10.f : dense ? 2.7f : 2.25f;
    if (ahead < -1.4f || ahead > (dense ? 13.f : 10.f) || std::abs(rider.x-player.x)>range) return;
    const bool passing = rider.state==TrafficState::Passing || rider.state==TrafficState::Following ||
                         rider.junctionMotion==JunctionMotion::Turning;
    const bool headOn = ahead<=4.5f && rider.direction==-1;
    if (rider.vehicle!=Vehicle::None && rider.state!=TrafficState::Crossing &&
        !(ahead <= 5.f && std::abs(rider.x-player.x) <= 1.25f && rider.pace > .8f)) return;
    if (rider.vehicle==Vehicle::None && !passing && !headOn &&
        !(rider.personality==Personality::Delivery && rider.deliveryBurst>.24f)) return;
    if (!dense && std::any_of(trafficCalls_.begin(),trafficCalls_.end(),
                             [](const TrafficCall& call) { return call.remaining > 0; })) return;
    auto call = std::find_if(trafficCalls_.begin(), trafficCalls_.end(),
                             [](const TrafficCall& entry) { return entry.remaining == 0; });
    if (call == trafficCalls_.end()) return;
    *call = {rider.x,rider.z,dense ? trafficCallSeconds : algebraTrafficCallSeconds,rider.id,horn};
    rider.bellCooldown = 5.5f;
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

    const auto walkAcross = [](Rider& walker, float z, float phase, int cycle, int side,
                               unsigned id, float delay, float duration) {
        if (!walker.id) {
            walker.id = id;
            walker.spawnZ = z;
            walker.personality = Personality::WalkGroup;
            walker.junctionMotion = JunctionMotion::Crossing;
        }
        const float progress = std::clamp((phase - delay) / duration, 0.f, 1.f);
        walker.active = true;
        walker.x = side * 4.55f * (1 - 2 * progress);
        walker.z = walker.spawnZ;
        walker.heading = -side * 90.f;
        walker.state = progress > 0 && progress < 1 ? TrafficState::Crossing : TrafficState::Waiting;
        walker.speed=walker.state==TrafficState::Crossing ? 9.10f/duration : 0.f;
        walker.wheel = (cycle + progress) * 48.f;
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
        merge.setTravel(fraction * 7.36f);
        if (fraction >= 1) {
            merge.homeX = merge.x;
            merge.junctionMotion = JunctionMotion::Road;
        }
    }

    const auto cross = [&](float z, int& start, int base, int arm) {
        if (start < 0 && player.z >= z - lunchJunctionLead) start = routeTicks_ + rescueTicks_;
        if (start < 0) return;
        if (player.z > z + 32.f) {
            for (int i = 0; i < (arm == 0 ? 6 : 4); ++i) {
                if (traffic[base+i].junctionMotion == JunctionMotion::Road) continue;
                traffic[base + i].active = false;
                traffic[base + i].removal = "32 m behind camera";
            }
            return;
        }
        const int cycle = (routeTicks_ + rescueTicks_ - start) / static_cast<int>(lunchCycle * 120);
        const float phase = lunchPhase(start);
        const bool amber=phase>=lunchAmber;
        const int upcoming=cycle+int(amber);
        if (arm == 0) {
            const auto& wave = lunchWaves[upcoming % 3];
            for (int i = 0; i < 4; ++i)
                sampleCrossing(traffic[base+i],wave[i],z,amber ? phase-lunchCycle : phase,
                               10000u+upcoming*4u+i,amber);

            // The pedestrian waits on the reached sidewalk between mixed waves.
            // Alternate direction to keep position continuous across all cycle boundaries.
            const int previousCrossings = cycle / 3;
            const int side = previousCrossings % 2 ? -1 : 1;
            if (cycle % 3 == 2 || traffic[base + 4].id)
                walkAcross(traffic[base + 4],z + 4.25f,cycle % 3 == 2 ? phase : 0.f,
                           previousCrossings,side,19500,.85f,5.6f);
            // Opposite zebra stages a second group outside the motor lanes.
            if (cycle % 3 != 0 || traffic[base + 5].id)
                walkAcross(traffic[base + 5],z - 4.25f,cycle % 3 == 0 ? 0.f : phase,
                           cycle - (cycle + 2) / 3,cycle % 3 == 2 ? 1 : -1,19501,1.65f,4.7f);
        } else {
            // Follow the only side arm into a quarter-circle turn and straighten in the near lane.
            const bool early = arm == lunchFirstArm;
            const float zLane = z - arm * .90f;
            const auto turn = [&](Rider& rider, float startDelay, float speed, Vehicle vehicle, unsigned id) {
                // Once straightened, turn-in traffic joins the same following and yielding rules.
                if (rider.junctionMotion == JunctionMotion::Road && rider.id &&
                    (rider.active || rider.id == id)) return;
                if (rider.id != id) {
                    rider = {};
                    rider.id = id;
                    rider.spawnZ = z;
                    rider.vehicle = vehicle;
                    rider.personality = vehicle == Vehicle::None ? Personality::Delivery : Personality::Leisure;
                    rider.junctionMotion = JunctionMotion::Turning;
                }
                const float distance = (phase - int(amber)*lunchCycle - startDelay) * speed;
                constexpr float radius = 3.8f;
                constexpr float entryX = 6.f;
                constexpr float entryLength = crossingExitX - entryX;
                constexpr float curveLength = radius * 1.5707963f;
                rider.flashingHeadlights=amber && vehicle!=Vehicle::None;
                rider.active=rider.flashingHeadlights || (distance>=0 && distance<entryLength+curveLength+41.f);
                rider.removal = "side arm exit";
                if (!rider.active) return;
                const float turnDistance = std::max(0.f, distance - entryLength);
                const float angle = std::min(1.5707963f, turnDistance / radius);
                rider.x = arm * (entryX-radius*std::sin(angle)+std::max(0.f,entryLength-std::max(0.f,distance)));
                rider.z = zLane + radius * (1 - std::cos(angle)) + std::max(0.f, turnDistance - curveLength);
                rider.heading = -arm * (90.f - angle * 57.29578f);
                rider.junctionMotion = JunctionMotion::Turning;
                rider.state=rider.flashingHeadlights ? TrafficState::Waiting : TrafficState::Crossing;
                rider.speed=rider.flashingHeadlights ? 0.f : speed;
                rider.setTravel(std::max(0.f, distance));
                if (angle >= 1.5707963f) {
                    rider.junctionMotion = JunctionMotion::Road;
                    rider.homeX = rider.x;
                    rider.speed = vehicle == Vehicle::Car ? 8.1f : 6.2f;
                    rider.pace = rider.speed;
                }
            };
            const unsigned id = (early ? 20000u : 21000u) + upcoming * 3u;
            const Vehicle leadVehicle = early ? Vehicle::Car : upcoming % 2 ? Vehicle::Shuttle : Vehicle::None;
            turn(traffic[base], 0.f, early ? 8.4f : 7.8f, leadVehicle, id);
            if (early) turn(traffic[base + 1], 1.35f, 7.6f, Vehicle::None, id + 1);
            const int side = cycle % 2 == 0 ? arm : -arm;
            // The first crossing clears the turning lane before the second party starts.
            walkAcross(traffic[base + 2],z + 3.65f,phase,cycle,side,early ? 22000u : 22001u,1.f,4.9f);
            walkAcross(traffic[base + 3],z - 4.25f,phase,cycle,-side,early ? 22002u : 22003u,2.2f,4.2f);
        }
    };
    cross(lunchEarlyCrossing, lunchEarlyTick_, groupCount * groupSize + junctionSlots, lunchFirstArm);
    cross(lunchSecondCrossing, lunchSecondTick_, groupCount * groupSize + 2 * junctionSlots, lunchSecondArm);
    cross(lunchJunction, lunchFinalTick_, groupCount * groupSize, 0);
}
