// Replay the recorded controls and fingerprint every fixed-step state.
#include "Records.h"
#include "RideClock.h"
#include "Simulation.h"

#include <array>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

class StateFingerprint {
    // Compare fields, never raw structs. Padding and pointer addresses can vary between builds.
    std::uint64_t value_ = 14695981039346656037ull;

public:
    template <typename Number>
    void add(Number number) {
        if constexpr (std::is_floating_point_v<Number>) {
            static_assert(sizeof(Number) == sizeof(std::uint32_t));
            std::uint32_t bits;
            std::memcpy(&bits, &number, sizeof bits);
            add(bits);
        } else {
            value_ = (value_ ^ static_cast<std::uint64_t>(number)) * 1099511628211ull;
        }
    }

    void add(const char* label) {
        while (*label) add(*label++);
        add(0);
    }

    template <typename... Values>
    void fields(Values... values) { (add(values), ...); }

    std::uint64_t value() const { return value_; }
};

void addRider(StateFingerprint& state, const Rider& rider) {
    state.fields(rider.x, rider.z, rider.speed, rider.lean, rider.wheel, rider.crank, rider.personality,
                 rider.homeX, rider.age, rider.direction, rider.overlapping, rider.pace, rider.reaction,
                 rider.variant, rider.state, rider.active, rider.controlled, rider.obstacle, rider.protesting,
                 rider.junctionMotion, rider.heading, rider.id, rider.spawnZ, rider.ledPlayer, rider.scored,
                 rider.touched, rider.nearDistance, rider.vehicle, rider.passTarget.riderId,
                 rider.passTarget.player, rider.passLane, rider.deliveryBurst, rider.deliveryHeading,
                 rider.bellCooldown, rider.dustCooldown, rider.yieldX, rider.yieldTime,
                 rider.flashingHeadlights, rider.removal);
    for (const auto& dust : rider.dust) state.fields(dust.x, dust.z, dust.remaining);
}

void writeTick(const Simulation& sim, int frame, int step, const Input& input) {
    StateFingerprint actors;
    addRider(actors, sim.player);
    for (const Rider& rider : sim.traffic) addRider(actors, rider);

    StateFingerprint ride;
    const auto& event = sim.impact();
    const auto& score = sim.score();
    const auto result = sim.missionResult();
    const auto rescue = sim.rescuePosition();
    ride.fields(sim.elapsed(), sim.result(), sim.collisions(), sim.protection(), sim.cameraX(), sim.braking(),
                sim.charging(), sim.chargeIntensity(), sim.gaugeSpeed(), sim.bellRemaining(), sim.bumpLift(),
                sim.bumpLean(), sim.bumpPitch(), sim.bumpLanding(), sim.bumpSurprised(), sim.bumpPosition(),
                event.serial, event.rider, event.direction, event.final, event.kind, event.x, event.z,
                event.wheel, event.crank, sim.rescueTime(), rescue.x, rescue.z, score.points, score.combo,
                score.lastAward, score.feedback, score.pulse, result.completion, result.time, result.hearts,
                result.skill, result.grade(3 - sim.collisions(), sim.mode()));
    for (float position : {156.f, lunchEarlyCrossing, lunchSecondCrossing, lunchJunction}) {
        const auto signal = sim.signalReading(position);
        ride.fields(signal.phase, signal.seconds);
    }
    for (const auto& dust : sim.brakeDust()) ride.fields(dust.x, dust.z, dust.remaining);
    for (const auto& call : sim.trafficCalls())
        ride.fields(call.x, call.z, call.remaining, call.riderId, call.horn);

    std::cout << frame << ',' << step << ',' << input.steer << ',' << input.accelerate << ',' << input.brake
              << ',' << input.emergencyBrake << ',' << input.bell << ',' << std::hex << actors.value() << ','
              << ride.value() << std::dec << ',' << std::hexfloat << sim.elapsed() << ',' << sim.player.x
              << ',' << sim.player.z << ',' << sim.player.speed << std::defaultfloat << ',' << sim.collisions()
              << ',' << score.points << ',' << score.combo << ',' << int(sim.result()) << '\n';
}

std::vector<Input> loadPlan(const std::string& path) {
    std::ifstream file(path);
    std::vector<Input> plan;
    std::string row;
    int frame;
    int steer;
    int accelerate;
    int brake;
    int stop;
    int bell;
    char delimiter;
    while (std::getline(file, row)) {
        std::istringstream values(row);
        if (!(values >> frame >> delimiter >> steer >> delimiter >> accelerate >> delimiter >> brake
                     >> delimiter >> stop >> delimiter >> bell) || frame != static_cast<int>(plan.size()))
            throw std::runtime_error("invalid frame in " + path);
        plan.push_back({steer, accelerate != 0, brake != 0, stop != 0, bell != 0});
    }
    if (plan.empty()) throw std::runtime_error("missing plan " + path);
    return plan;
}

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const std::string fixtureDir = argv[1];
    struct Trial { RideMode mode; unsigned seed; const char* input; const char* title; };
    const std::array<Trial, 10> trials{{
        {RideMode::Class, 2026, "algebra-3clean.csv", "Algebra attentive"},
        {RideMode::Lunch, 2026, "lunch-4clean.csv", "Lunch attentive"},
        {RideMode::Class, 2026, "algebra-0.csv", "Algebra unattended"},
        {RideMode::Lunch, 2026, "lunch-0.csv", "Lunch unattended"},
        {RideMode::Class, 91, "algebra-4clean.csv", "Algebra alternate seed"},
        {RideMode::Lunch, 91, "lunch-3clean.csv", "Lunch alternate seed"},
        {RideMode::Preview, 2026, nullptr, "Preview"},
        {RideMode::Crossing, 42, nullptr, "Crossing"},
        {RideMode::Dinner, 42, nullptr, "Dinner"},
        {RideMode::Endless, 42, nullptr, "Endless"},
    }};
    constexpr float tick = 1.f / 120;
    Records records;
    for (const Trial& trial : trials) {
        Simulation sim;
        sim.startRide(trial.mode, trial.seed);
        RideClock clock;
        const auto plan = trial.input ? loadPlan(fixtureDir + '/' + trial.input) : std::vector<Input>{};
        const int frames = plan.empty() ? 3600 : static_cast<int>(plan.size());
        std::cout << trial.title << ',' << trial.seed << '\n';
        int totalTicks = 0;
        float pending = 0;
        for (int frame = 0; frame < frames; ++frame) {
            const Input input = !plan.empty() ? plan[frame] : Input{(frame / 180) % 3 - 1,
                                                                   frame % 160 < 57, frame % 160 > 139,
                                                                   frame % 400 < 25, frame % 200 == 0};
            pending += clock.advance(1.f / 60);
            for (int step = 0; pending >= tick; ++step) {
                pending -= tick;
                sim.update(tick, input);
                writeTick(sim, frame, step, input);
                ++totalTicks;
            }
        }
        const auto score = sim.missionResult();
        records.update(trial.mode, sim.result() == RouteResult::Arrived, sim.elapsed(), sim.player.z,
                       score.total(), score.grade(3 - sim.collisions(), trial.mode));
        std::cerr << trial.title << ",ticks=" << totalTicks << ",result=" << int(sim.result())
                  << ",time=" << std::fixed << std::setprecision(4) << sim.elapsed() << ",distance="
                  << sim.player.z << ",hits=" << sim.collisions() << ",score=" << score.total()
                  << ",grade=" << score.grade(3 - sim.collisions(), trial.mode) << '\n';
    }
    return records.save("trace-records-v2.txt") ? 0 : 1;
}
