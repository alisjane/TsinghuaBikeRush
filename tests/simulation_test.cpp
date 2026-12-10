#include "Simulation.h"
#include "Records.h"

#include <cmath>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <cstdlib>
#include <iostream>

namespace {
void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

bool near(float actual, float expected, float tolerance = 0.001f) {
    return std::abs(actual - expected) <= tolerance;
}

void run(Simulation& simulation, int fps, int frames, Input input = {}) {
    for (int frame = 0; frame < frames; ++frame) {
        simulation.update(1.0f / fps, input);
    }
}

Simulation replay(int fps, bool hitch) {
    Simulation simulation;
    if (hitch) {
        check(near(simulation.update(0.2f, {-1, true, false}), 0.2f),
              "200 ms hitch should retain all elapsed time");
        run(simulation, fps, fps - fps / 5, {-1, true, false});
    } else {
        run(simulation, fps, fps, {-1, true, false});
    }
    run(simulation, fps, fps / 2, {1, true, false});
    run(simulation, fps, fps * 3 / 2, {0, true, false});
    run(simulation, fps, fps * 4, {0, false, true});
    run(simulation, fps, fps * 3, {0, true, false});
    return simulation;
}

void compare(const Simulation& actual, const Simulation& expected) {
    check(near(actual.player.x, expected.player.x), "Replay lateral position differs");
    check(near(actual.player.z, expected.player.z), "Replay distance differs");
    check(near(actual.player.speed, expected.player.speed), "Replay speed differs");
    check(near(actual.player.lean, expected.player.lean), "Replay lean differs");
    check(near(actual.player.wheel, expected.player.wheel), "Replay wheel angle differs");
    check(near(actual.cameraX(), expected.cameraX()), "Replay camera position differs");
    for (std::size_t i = 0; i < actual.traffic.size(); ++i) {
        check(near(actual.traffic[i].z, expected.traffic[i].z), "Replay traffic differs");
    }
}

void routeChecks() {
    Simulation route;
    route.startRoute(42);
    Simulation sameSeed;
    sameSeed.startRoute(42);
    bool found[6]{};
    for (int i = 0; i < route.trafficCount(); ++i) {
        const auto& rider = route.traffic[i];
        found[static_cast<int>(rider.personality)] = true;
        check(near(rider.x, sameSeed.traffic[i].x) && near(rider.z, sameSeed.traffic[i].z),
              "Seeded traffic should repeat");
    }
    for (bool present : found) check(present, "Route should include all six personalities");

    // Put one stationary bicycle in the collision area and clear the other lanes.
    route.player.speed = 0;
    for (Rider& rider : route.traffic) rider = Rider{3.9f, 120, 0};
    route.traffic[0] = Rider{0.65f, 0, 0};
    run(route, 60, 1);
    check(route.collisions() == 0, "Near miss should not count");
    route.traffic[0].x = 0;
    run(route, 60, 110);
    check(route.collisions() == 1, "Continuous overlap should count once, even after protection");
    for (int hits = 2; hits <= 3; ++hits) {
        route.traffic[0].x = 1;
        run(route, 60, 1);
        route.traffic[0].x = 0;
        run(route, 60, 1);
        check(route.collisions() == hits, "Separated collision should count");
        if (hits == 2) run(route, 60, 110);
    }
    check(route.result() == RouteResult::Collision, "Third hit should end the route");

    route.startRoute();
    for (Rider& rider : route.traffic) rider = Rider{3.9f, 120, 0};
    route.player.speed = 10;
    route.traffic[0] = Rider{0, 2.8f, 6.4f};
    route.traffic[0].direction = -1;
    run(route, 30, 8, {0, true, false});
    check(route.collisions() == 1, "Maximum-speed oncoming contact should count");
    route.traffic[1] = Rider{route.player.x, route.player.z, 0};
    run(route, 60, 1);
    check(route.collisions() == 1, "A nearby second rider must respect collision protection");

    route.startRoute();
    route.player.speed = 0;
    for (Rider& rider : route.traffic) rider = Rider{3.9f, 120, 0};
    run(route, 60, 5399);
    check(route.result() == RouteResult::Riding && route.remaining() > 0,
          "Route should still be active before the deadline");
    run(route, 60, 1);
    check(route.result() == RouteResult::Timeout && near(route.remaining(), 0),
          "Route should time out at the deadline");

    route.startRoute();
    route.player.z = Simulation::routeDistance - 0.03f;
    run(route, 60, 2);
    check(route.result() == RouteResult::Arrived, "Reaching the destination should finish the route");
    const float finishedAt = route.player.z;
    run(route, 60, 60);
    check(near(route.player.z, finishedAt), "Movement must stop on the result screen");
}

void campusChecks() {
    Simulation s, repeat;
    s.startRide(RideMode::Dinner, 42);
    repeat.startRide(RideMode::Dinner, 42);
    check(s.definition().seconds == 100 && s.definition().destination == Zone::Zijing,
          "Dinner mission should use its own countdown and destination");
    bool patterns[7]{};
    for (int section = 0; section < 100; ++section) {
        const Encounter generated = s.encounterAt(section);
        patterns[static_cast<int>(generated)] = true;
        check(generated == repeat.encounterAt(section), "Encounter generation must repeat by seed");
    }
    for (bool seen : patterns) check(seen, "Each encounter type should occur in the sequence");

    s.player.speed = 0;
    s.traffic[0] = Rider{0, 30, 2.0f};
    s.traffic[1] = Rider{0, 25, 8.0f};
    s.traffic[1].personality = Personality::Delivery;
    run(s, 60, 3);
    check(s.traffic[1].state == TrafficState::Braking && s.traffic[1].pace < 8,
          "Delivery should brake while closing on a slower lead rider");

    s.traffic[2] = Rider{3.9f, 14, 1.8f};
    s.traffic[2].homeX = 3.9f;
    s.traffic[2].direction = -1;
    s.traffic[2].personality = Personality::Pedestrian;
    run(s, 60, 25);
    check(s.traffic[2].state == TrafficState::Waiting && near(s.traffic[2].x, 3.9f),
          "Pedestrian should hesitate before entering the road");
    run(s, 60, 47);
    check(s.traffic[2].state == TrafficState::Crossing && s.traffic[2].x < 3.9f,
          "Pedestrian should cross after the warning interval");

    s.traffic[0] = Rider{0, s.player.z, 0};
    run(s, 60, 1);
    check(s.impact().serial == 1 && s.impact().rider == 0 && !s.impact().final,
          "Impact should identify the involved character");
    run(s, 60, 80);
    check(s.protection() == 0 && s.traffic[0].reaction == 0 && s.collisions() == 1,
          "Recovery should expire without counting continuous contact again");

    s.startRide(RideMode::Class, 42);
    s.player.z = s.definition().metres - 0.02f;
    run(s, 60, 2);
    check(s.result() == RouteResult::Arrived, "Mission mode should finish at its own arrival distance");
    s.startRide(RideMode::Endless, 42);
    s.player.z = 810;
    s.player.speed = 0;
    for (int i = 0; i < 240; ++i) run(s, 60, 1);
    check(s.result() == RouteResult::Riding && s.elapsed() > 3.9f, "Endless should keep tracking survival");
    check(s.traffic[0].z > s.player.z + 20, "Endless should generate new traffic beyond old sections");
    check(zoneAt(RideMode::Endless, 0) != zoneAt(RideMode::Endless, 4) &&
          zoneAt(RideMode::Endless, 0) == zoneAt(RideMode::Endless, 20),
          "Endless should continue through multiple recurring campus zones");
}

void recordsChecks() {
    namespace fs = std::filesystem;
    const auto id = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto path = (fs::temp_directory_path() / ("bike-rush-test-" + std::to_string(id))).string();
    check(Records::load(path).endlessMetres == 0, "Missing record file should produce empty records");
    {
        std::ofstream bad(path);
        bad << "BIKERUSH 1\n10 invalid";
    }
    check(Records::load(path).missionSeconds[0] == 0, "Malformed record file should be rejected");
    Records records;
    check(!records.update(RideMode::Class, false, 60, 560), "Failed mission should not record a best");
    check(records.update(RideMode::Class, true, 71, 566), "First arrival should record a best");
    check(!records.update(RideMode::Class, true, 77, 566), "Slower arrival should preserve the best");
    check(records.update(RideMode::Endless, false, 120, 960), "Endless should track distance and survival");
    check(records.save(path), "Records should replace a malformed existing file");
    check(Records::load(path).missionSeconds[0] == 71 && Records::load(path).endlessSeconds == 120 &&
          Records::load(path).endlessMetres == 960, "Records should survive a plain-text round trip");
    fs::remove(path);
}
}

int main() {
    Simulation simulation;
    check(near(simulation.player.speed, 24.0f / 3.6f), "Initial cruising speed should be 24 km/h");
    run(simulation, 60, 60);
    check(near(simulation.player.z, 24.0f / 3.6f), "Cruising should advance about 6.67 units in one second");

    run(simulation, 60, 1, {1, false, false});
    check(simulation.player.x < 0, "A right tap should begin moving screen-right");
    run(simulation, 60, 30);
    check(near(simulation.player.x, -2.2f, 0.1f), "A tap should settle one lane over");

    run(simulation, 60, 15, {-1, false, false});
    const float halfway = simulation.player.x;
    run(simulation, 60, 15, {-1, false, false});
    check(simulation.player.x > halfway && simulation.player.x <= 2.2f,
          "Holding should continue bounded movement toward the opposite lane");
    run(simulation, 60, 30);
    check(near(simulation.player.x, 2.2f, 0.1f), "Release should align to the nearest lane");

    run(simulation, 60, 60, {0, true, false});
    check(near(simulation.player.speed, 24.0f / 3.6f + 1.8f), "Acceleration should add 1.8 units/s per second");
    run(simulation, 60, 120, {0, true, false});
    check(near(simulation.player.speed, 10.0f), "Acceleration should respect the speed cap");
    run(simulation, 60, 60, {0, true, true});
    check(near(simulation.player.speed, 7.0f), "Brakes should take priority");
    run(simulation, 60, 180, {0, false, true});
    check(near(simulation.player.speed, 0), "Braking should stop the rider");
    const float stoppedAt = simulation.player.z;
    run(simulation, 60, 30);
    check(near(simulation.player.z, stoppedAt), "The rider should remain stopped");
    run(simulation, 60, 30, {0, true, false});
    check(near(simulation.player.speed, 0.9f) && simulation.player.z > stoppedAt,
          "Acceleration should recover from a full stop");

    check(near(simulation.update(1.0f, {}), 0.25f), "Long stalls should cap catch-up");
    simulation.reset();
    compare(simulation, Simulation{});

    const Simulation at60 = replay(60, false);
    compare(replay(30, false), at60);
    compare(replay(60, true), at60);
    compare(replay(30, true), at60);
    routeChecks();
    campusChecks();
    recordsChecks();
    std::cout << "Controls, speed, replay, hitch, traffic, collision and route checks passed.\n";
}
