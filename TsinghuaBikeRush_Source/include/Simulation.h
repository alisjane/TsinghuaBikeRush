#pragma once

#include "Campus.h"

#include <array>
#include <cstdint>

// Gameplay state in metres, seconds and radians unless a field specifies another unit.
enum class Personality { Leisure, Late, Distracted, Social, Pedestrian, Delivery, Racer, Controller, WalkGroup };
enum class TrafficState { Cruise, Following, Passing, Drifting, Waiting, Crossing, Braking, Recovering };
enum class Encounter { Blocked, Distracted, Social, Crossing, Delivery, Mixed, Chain,
                       Race, CrossingControl, Parked, Narrow, Dining, Academic, Destination };
enum class JunctionMotion { Road, Crossing, Turning };
enum class ImpactKind { Rear, Side, Oncoming, Walker, Delivery, Static, RecoverableMotor, MotorVehicle };

inline bool onFoot(Personality type) {
    return type == Personality::Pedestrian || type == Personality::WalkGroup ||
           type == Personality::Controller;
}

// Snapshot at contact. The serial lets presentation start each reaction exactly once.
struct CollisionEvent {
    int serial = 0;
    int rider = -1;
    float direction = 1;
    bool final = false;
    ImpactKind kind = ImpactKind::Rear;
    float x = 0, z = 0, wheel = 0;
    float crank = 0;
};

enum class Vehicle { None, Car, Shuttle };

inline constexpr float vehicleLength(Vehicle vehicle) {
    return vehicle == Vehicle::Shuttle ? 5.1f : 3.24f;
}
inline constexpr float vehicleWidth = 1.52f;

enum class RouteResult { Riding, Arrived, Timeout, Collision };

inline constexpr float deliveryDustSeconds = .77f;
struct DeliveryDust {
    float x = 0, z = 0;
    float remaining = 0;
};

inline constexpr float brakeDustSeconds = .30f;
inline constexpr float playerBellSeconds = 2.f;
inline constexpr float playerBellRange = 9.f;
inline constexpr float wheelRadius = .32f;
inline constexpr float pedalGear = .36f;

// A pass can follow the player or a stable rider ID. Zero with player=false means no target.
struct PassTarget {
    unsigned riderId = 0;
    bool player = false;
    explicit operator bool() const { return player || riderId != 0; }
};

struct SignalReading {
    Signal phase = Signal::Prepare;
    // Negative until the approach starts. In red and amber, count to green.
    float seconds = -1;
};

// Shared actor state for the player, cyclists and other traffic. The person/vehicle
// tags select the applicable motion and contact rules.
struct Rider {
    float x = 0;
    float z = 0;
    float speed = 0; // World units per second.
    float lean = 0;
    // Wheel phase in radians. For a pedestrian this field instead tracks the stride phase.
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
    bool active = true;
    bool controlled = false;
    bool obstacle = false;
    bool protesting = false;
    JunctionMotion junctionMotion = JunctionMotion::Road;
    // Heading in degrees for movements that are not parallel to the main road.
    float heading = 0;
    unsigned id = 0;
    float spawnZ = 0;
    bool ledPlayer = false;
    bool scored = false;
    bool touched = false;
    float nearDistance = 100;
    Vehicle vehicle = Vehicle::None;
    PassTarget passTarget{};
    float passLane = 0;
    float deliveryBurst = 0;
    float deliveryHeading = 0;
    float bellCooldown = 0;
    float dustCooldown = 0;
    std::array<DeliveryDust, 5> dust{};
    float yieldX = 0;
    float yieldTime = 0;
    bool flashingHeadlights = false;
    const char* removal = "";
    // Independent crank angle in radians. It advances with bicycle travel.
    float crank = 0;

    void roll(float metres);
    void setTravel(float metres);
};

struct RescuePosition {
    float x, z;
};

struct TrafficCall {
    float x = 0, z = 0;
    float remaining = 0;
    unsigned riderId = 0;
    bool horn = false;
};
inline constexpr float trafficCallSeconds = 2.5f;
inline constexpr float algebraTrafficCallSeconds = 1.15f;
inline constexpr float rescueSeconds = 5.f;

struct ArcadeScore {
    int points = 0;
    int combo = 0;
    int lastAward = 0;
    const char* feedback = "";
    float pulse = 0;
};

struct Input {
    int steer = 0; // Negative for screen-left, positive for screen-right.
    bool accelerate = false;
    bool brake = false;
    bool emergencyBrake = false;
    bool bell = false;
};

struct MissionResult {
    int completion, time, hearts, skill;
    int total() const { return completion + time + hearts + skill; }
    char grade(int remainingHearts, RideMode mode = RideMode::Class) const;
};

class Simulation {
    double pendingTime_ = 0;
    float steeringTarget_ = 0;
    float steeringHeld_ = 0;
    int previousSteer_ = 0;
    float cameraX_ = 0;
    float emergencyDeceleration_ = 0;
    bool emergencyHeld_ = false;
    bool resumeCruise_ = false;
    bool bellHeld_ = false;
    bool braking_ = false;
    bool charging_ = false;
    float chargeIntensity_ = 0;
    float gaugeSpeed_ = 0;
    float bellRemaining_ = 0;
    float brakePuffDelay_ = 0;
    std::array<DeliveryDust, 8> brakeDust_{};
    void updateSteering(float dt,int steer,bool continuous);
    void updatePace(float dt,Input input,bool continuous);
    void updatePlayerEffects(float dt, Input input, float previousSpeed);
    bool safeBellStep(const Rider& rider, float target) const;

    bool activeRoute_ = false;
    RideMode mode_ = RideMode::Preview;
    std::uint32_t seed_ = 2026;
    static constexpr int groupCount = 7;
    static constexpr int groupSize = 9;
    std::array<int, groupCount> groups_{};
    static constexpr int junctionSlots = 8;
    static constexpr auto riderSlots = groupCount * groupSize + campusJunctions.size() * junctionSlots;

    // Keep slot indices separate from stable rider IDs used when choosing a pass.
    struct TrafficSnapshot {
        std::array<Rider, riderSlots> riders;
        std::array<int, riderSlots> nearby{};
        int count = 0;
    };

    struct TrafficNeighbours {
        float closest = 14;
        float leaderPace = 0;
        PassTarget leader;
        const Rider* partner = nullptr;
        const Rider* passRider = nullptr;
        bool oncoming = false;
    };
    std::array<float, campusJunctions.size()> junctionPositions_{};
    std::array<int, campusJunctions.size()> junctionCycles_{};
    void placeJunction(int index, int cycle);
    void updateJunctions(float dt);
    void updateAlgebraJunction();
    int lunchEarlyTick_ = -1;
    int lunchSecondTick_ = -1;
    int lunchFinalTick_ = -1;
    void updateLunchTraffic();
    float lunchPhase(int startTick) const;
    float bumpTime_ = 0;
    float bumpHeight_ = 0;
    float bumpSeverity_ = 0;
    float bumpZ_ = 0;
    float signalPhase(float position) const;
    CollisionEvent impact_;
    int rescueTicks_ = 0;
    float recovery_ = 0;
    std::array<TrafficCall, 24> trafficCalls_{};
    void updateTrafficCall(Rider& rider, float dt);
    void placeGroup(int slot, int section);
    ArcadeScore score_;
    unsigned nextRiderId_ = 1;
    int cleanCrossings_ = 0;
    int crossingHits_ = 0;
    float fastTime_ = 0;
    void startAlgebraTraffic();
    void updateScore(float previousZ, int previousHits, float dt);
    void award(int points, const char* feedback, bool combo);
    int routeTicks_ = 0;
    float protection_ = 0;
    int collisions_ = 0;
    RouteResult result_ = RouteResult::Riding;

    void step(float dt, Input input);
    void updateTraffic(float dt);
    bool prepareTrafficSlot(Rider& rider, int slot);
    TrafficNeighbours scanTraffic(const Rider& rider, int slot, const TrafficSnapshot& snapshot) const;
    bool passingLaneClear(const Rider& rider, int slot, const TrafficSnapshot& snapshot,
                          float lane, bool returning) const;
    void updateRoadRider(Rider& rider, int slot, const TrafficSnapshot& snapshot,
                         float dt, bool yielding, float yieldBlend);
    void updateDeliveryDust(Rider& rider, float dt, bool sideTraffic);
    void checkTrafficContact(Rider& rider, int slot, bool pedestrian, bool sideTraffic);
    void recycleLegacyTraffic();

public:
    // Rendering reads these values; isolated handbook and regression fixtures can
    // place actors directly. Simulation advances the state during a live ride.
    Rider player;
    // Fixed slots keep the representative route deterministic and inexpensive.
    std::array<Rider, riderSlots> traffic;
    static constexpr float routeDistance = 540;
    static constexpr float routeSeconds = 90;
    int trafficCount() const { return !activeRoute_ ? 2 : mode_ == RideMode::Preview ? 12 : static_cast<int>(traffic.size()); }
    float elapsed() const { return routeTicks_ / 120.0f; }
    float remaining() const { return definition().seconds - elapsed(); }
    RideMode mode() const { return mode_; }
    const Route& definition() const { return campusRoute(mode_); }
    float bumpLift() const;
    float bumpLean() const;
    bool bumpSurprised() const;
    float bumpPitch() const;
    float bumpLanding() const;
    float bumpPosition() const { return bumpZ_; }
    MissionResult missionResult() const;
    const ArcadeScore& score() const { return score_; }
    const CollisionEvent& impact() const { return impact_; }
    bool crossingStop(float localZ) const;
    Signal junctionSignal(float position) const;
    SignalReading signalReading(float position) const;
    Encounter encounterAt(int section) const;
    void startRide(RideMode mode, std::uint32_t seed = 2026);
    float protection() const { return protection_; }
    bool braking() const { return braking_; }
    bool charging() const { return charging_; }
    float chargeIntensity() const { return chargeIntensity_; }
    float gaugeSpeed() const { return gaugeSpeed_; }
    float bellRemaining() const { return bellRemaining_; }
    const auto& brakeDust() const { return brakeDust_; }
    float rescueTime() const { return rescueTicks_ / 120.f; }
    RescuePosition rescuePosition() const;
    bool rescuing() const { return impact_.kind == ImpactKind::MotorVehicle && rescueTime() < rescueSeconds; }
    const std::array<TrafficCall, 24>& trafficCalls() const { return trafficCalls_; }
    int collisions() const { return collisions_; }
    RouteResult result() const { return result_; }

    Simulation();
    void reset();
    void startRoute(std::uint32_t seed = 2026);
    // Accumulate bounded frame time and process 120 Hz ticks. During rescue only
    // traffic and the rescue clock advance.
    // Return the time advanced, for presentation animation.
    float update(float frameTime, Input input);
    float cameraX() const { return cameraX_; }
};
