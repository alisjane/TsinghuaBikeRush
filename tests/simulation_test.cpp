#include "Simulation.h"
#include "Records.h"
#include "RideClock.h"

#include <algorithm>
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
    check(teachingSide == -1 && teachingDropOffX < -3.3f && teachingDropOffX > -5.2f &&
          teachingEntranceX < teachingDropOffX,
          "Teaching Six must have a right-side sidewalk stop and an entrance farther from the road");
    Simulation s, repeat;
    s.startRide(RideMode::Dinner, 42);
    repeat.startRide(RideMode::Dinner, 42);
    check(s.definition().seconds == 75 && s.definition().destination == Zone::Zijing,
          "Dinner mission should use its own countdown and destination");
    bool patterns[14]{};
    for (int section = 0; section < 100; ++section) {
        const Encounter generated = s.encounterAt(section);
        patterns[static_cast<int>(generated)] = true;
        check(generated == repeat.encounterAt(section), "Encounter generation must repeat by seed");
    }
    for (bool seen : patterns) check(seen, "Each encounter type should occur in the sequence");
    for (RideMode mode : {RideMode::Class, RideMode::Lunch, RideMode::Crossing, RideMode::Dinner}) {
        const Route& route = campusRoute(mode);
        check(route.seconds >= (mode == RideMode::Class ? 45 : 60) && route.seconds <= 90, "Missions should use short deadlines");
        for (int local = 0; local < 32; ++local) {
            if (mode == RideMode::Class && local >= static_cast<int>(algebraBlocks.size())) continue;
            const int block = worldBlock(mode,local);
            check(zoneAt(mode, local) == zoneAt(RideMode::Endless, block),
                  "Mission paths should address the same persistent campus blocks");
        }
        check(zoneAt(mode, route.metres / campusBlockMetres) == route.destination,
              "The arrival location should contain its destination");
    }
    check(zoneAt(RideMode::Endless, 10) == Zone::Auditorium, "Auditorium position should persist");

    s.player.speed = 0;
    for (Rider& rider : s.traffic) rider.active = false;
    s.traffic[3] = Rider{2.2f, 30, 0};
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
    bool futureTraffic = false;
    for (const Rider& rider : s.traffic) futureTraffic |= rider.active && rider.z > s.player.z + 20;
    check(futureTraffic, "Endless should generate new traffic beyond old sections");
    check(zoneAt(RideMode::Endless, 0) != zoneAt(RideMode::Endless, 4) &&
          zoneAt(RideMode::Endless, 0) == zoneAt(RideMode::Endless, 32),
          "Endless should continue through multiple recurring campus zones");
}

void crossingAndClockChecks() {
    RideClock clock;
    Simulation ride;
    ride.startRide(RideMode::Class);
    for (int i = 0; i < 11; ++i) ride.update(clock.advance(0.25f), {0, true, false});
    check(ride.elapsed() == 0 && ride.player.z == 0, "The countdown must freeze the world");
    clock.paused = true;
    check(clock.advance(0.25f) == 0 && near(clock.countdown, 0.25f), "Pause must freeze countdown");
    clock.paused = false;
    ride.update(clock.advance(0.25f), {});
    ride.update(clock.advance(0.125f), {});
    check(ride.elapsed() > 0.1f && ride.player.z > 0.5f, "Riding starts after GO");
    clock.paused = true;
    const float elapsed = ride.elapsed();
    ride.update(clock.advance(2), {});
    check(ride.elapsed() == elapsed, "Pause must freeze an active ride");

    ride.startRide(RideMode::Class);
    for (Rider& rider : ride.traffic) rider.active = false;
    ride.traffic[0] = Rider{4.0f, 3.0f, 0};
    ride.traffic[0].personality = Personality::Controller;
    ride.traffic[1] = Rider{-2.2f, 0, 5.0f};
    ride.traffic[1].homeX = -2.2f;
    check(ride.crossingStop(3), "Fixture should start on a stop phase");
    run(ride, 60, 35);
    check(ride.traffic[1].state == TrafficState::Following && ride.traffic[1].pace < 4.0f,
          "Cyclists should queue at the stop paddle");
    check(ride.player.z > 3.1f && ride.collisions() == 0 && ride.traffic[0].protesting,
          "Ignoring STOP should anger the controller while empty road remains passable");
    run(ride, 60, 180, {0, false, true});
    check(!ride.crossingStop(3), "Crossing should advance to a go phase");

    ride.startRide(RideMode::Class);
    for (Rider& rider : ride.traffic) rider.active = false;
    ride.player.speed = 0;
    ride.traffic[0] = Rider{0, 0, 0};
    ride.traffic[0].obstacle = true;
    run(ride, 60, 1);
    check(ride.impact().kind == ImpactKind::Static, "A parked bicycle should register a static impact");
}

void junctionLayoutChecks() {
    bool ids[campusLandmarks.size()]{};
    for (const Landmark& landmark : campusLandmarks) {
        const int id = static_cast<int>(landmark.id);
        check(!ids[id], "Campus landmark identifiers should be unique");
        ids[id] = true;
    }
    int libraries = 0;
    for (Zone zone : campusBlocks) libraries += zone == Zone::Library;
    check(libraries == 1 && campusBlocks[mainLibraryBlock] == Zone::Library,
          "The Main Library must occupy a single persistent academic block");
    for (RideMode mode : {RideMode::Class, RideMode::Lunch, RideMode::Crossing, RideMode::Dinner}) {
        int junctionsOnRoute = 0;
        for (const Junction& junction : campusJunctions) {
            const float z = firstJunctionPosition(mode, junction);
            if ((mode == RideMode::Class || mode == RideMode::Lunch) && z >= campusRoute(mode).metres) continue;
            check(worldBlock(mode, static_cast<int>(z / campusBlockMetres)) == (mode == RideMode::Lunch ? 1 : junction.block),
                  "Missions and endless must reuse physical junction locations");
            junctionsOnRoute += z < campusRoute(mode).metres;
        }
        check(junctionsOnRoute >= 1, "Each destination should have an intersection approach");
    }

    for (const Junction& junction : campusJunctions) {
        Simulation ride;
        ride.startRide(RideMode::Endless);
        const float centre = firstJunctionPosition(ride.mode(), junction);
        ride.player.z = centre - 22;
        ride.player.speed = 0;
        for (Rider& rider : ride.traffic) rider.active = false;
        bool phases[3]{};
        bool bikeCrossed = false, groupCrossed = false, turned = false;
        for (int tick = 0; tick < 60 * 19; ++tick) {
            run(ride, 60, 1);
            const Signal signal = ride.junctionSignal(centre);
            phases[static_cast<int>(signal)] = true;
            for (const Rider& rider : ride.traffic) {
                if (!rider.active || std::abs(rider.z - centre) > 6) continue;
                if (rider.junctionMotion == JunctionMotion::Crossing && std::abs(rider.x) < 1) {
                    bikeCrossed |= !onFoot(rider.personality);
                    groupCrossed |= onFoot(rider.personality);
                }
                turned |= rider.junctionMotion == JunctionMotion::Road && rider.homeX == 2.2f &&
                          (rider.personality == Personality::Delivery || rider.personality == Personality::Leisure) &&
                          rider.z > centre + 2 && rider.z < centre + 6;
            }
        }
        for (bool seen : phases) check(seen, "A junction should cycle through go, prepare and stop");
        if (junction.layout != JunctionLayout::Library)
            check(bikeCrossed, "Side-road bicycles should physically cross the corridor");
        check(groupCrossed, "A walking group should physically enter the crossing");
        if (junction.layout != JunctionLayout::Residential)
            check(turned, "A turning cyclist should merge onto the longitudinal road");
        check(ride.collisions() == 0, "Waiting at a safe distance should remain possible");
    }

    Simulation ride;
    ride.startRide(RideMode::Class);
    ride.player.speed = 0;
    for (Rider& rider : ride.traffic) rider.active = false;
    ride.traffic[0] = Rider{0, 0, 4};
    ride.traffic[0].junctionMotion = JunctionMotion::Crossing;
    run(ride, 60, 1);
    check(ride.collisions() == 1 && ride.impact().kind == ImpactKind::Side,
          "A physically overlapping side-road bicycle must register lateral contact");
}

void algebraSliceChecks() {
    const Route& route = campusRoute(RideMode::Class);
    check(route.seconds >= 45 && route.seconds <= 60, "Algebra slice deadline should be short");
    check(worldBlock(RideMode::Class, route.metres / campusBlockMetres) == 22,
          "The finish should remain at the actual Teaching Six landmark");
    bool visited[campusBlocks.size()]{};
    for (int block : algebraBlocks) {
        check(!visited[block], "The selected route should not repeat a campus block");
        visited[block] = true;
    }
    check(visited[4] && visited[7] && visited[19] && visited[22], "The route must pass its sports, crossroads, library and teaching sites");

    Simulation ride;
    ride.startRide(RideMode::Class);
    const unsigned first = ride.traffic[0].id;
    check(first != 0 && ride.traffic[0].spawnZ == 13, "Route actors need traceable placements");
    ride.player.z = 59;
    ride.update(0.025f, {});
    check(ride.traffic[0].id == first && !ride.traffic[0].active,
          "An actor clears the route without replacing its identity");
    check(std::string(ride.traffic[0].removal) == "32 m behind camera", "Traffic retirement should be traceable");

    ride.startRide(RideMode::Class);
    for (Rider& rider : ride.traffic) rider.active = false;
    ride.traffic[0] = Rider{1.1f, 4, 0};
    ride.traffic[0].id = 101;
    run(ride, 60, 65);
    check(ride.score().points == 160 && ride.score().combo == 1, "A close clean pass should award once");
    run(ride, 60, 15);
    check(ride.score().points == 160, "The same rider should never award twice");
    ride.traffic[1] = Rider{0, ride.player.z, 0};
    ride.traffic[1].id = 102;
    run(ride, 60, 1);
    check(ride.collisions() == 1 && ride.score().combo == 0 && ride.score().points == 160,
          "Contact should break the combo without awarding points");
    ride.player.z = route.metres - 0.015f;
    run(ride, 60, 2);
    check(ride.result() == RouteResult::Arrived && ride.score().points == 160 && ride.missionResult().total() > 1900,
          "Arrival should add completion and remaining-time bonuses");
    ride.startRide(RideMode::Class);
    check(ride.player.z == 0 && ride.score().points == 0 && ride.collisions() == 0 &&
          ride.traffic[0].id == first, "Retry should reset the complete authored ride");
}

void emergencyBrakeChecks() {
    for (float starting : {24.0f / 3.6f, 10.0f}) {
        Simulation ride;
        ride.startRide(RideMode::Class);
        for (auto& rider : ride.traffic) rider.active = false;
        ride.player.speed = starting;
        run(ride, 60, 23, {0, true, false, true});
        check(ride.player.speed > 0, "Emergency braking should decelerate rather than snap");
        run(ride, 60, 1, {0, true, false, true});
        check(ride.player.speed == 0, "Space should stop either starting speed in 0.4 seconds");
        const float stopped = ride.player.z;
        const float wheel = ride.player.wheel;
        run(ride, 60, 60, {0, true, false, true});
        check(ride.player.z == stopped && ride.player.wheel == wheel &&
              near(ride.elapsed(), 1.4f), "Space holds position and wheel while time advances");
        run(ride, 60, 30);
        check(ride.player.speed > 1.4f && ride.player.speed < 1.6f, "Release should resume cruising smoothly");
        run(ride, 60, 120);
        check(near(ride.player.speed, 24.0f / 3.6f), "Recovery should settle at cruising speed");
    }
    Simulation ride;
    ride.startRide(RideMode::Class);
    for (auto& rider : ride.traffic) rider.active = false;
    ride.traffic[0] = Rider{0, 0, 0};
    run(ride, 60, 1, {0, false, false, true});
    check(ride.collisions() == 1 && ride.protection() > 0, "Collision recovery should coexist with Space");
    run(ride, 60, 28, {1, true, false, true});
    check(ride.player.speed == 0 && ride.player.x < -0.5f, "A braking rider can steer out of the encounter");
    check(ride.collisions() == 1, "Emergency braking must preserve collision protection");
}

void lunchDeltaChecks() {
    check(campusRoute(RideMode::Lunch).destination == Zone::Zijing &&
          worldBlock(RideMode::Lunch, 4) == 5 && worldBlock(RideMode::Lunch, 9) == 14,
          "Lunch should go back through the sports district to Zijing");
    check(!Records{}.lunchUnlocked(), "A new record should leave Lunch locked");
    check(MissionResult{0,0,0,3000}.grade(0) == 'F' &&
          MissionResult{1000,300,600,7600}.grade(3) == 'S' &&
          MissionResult{1000,300,300,5200}.grade(2) == 'A' &&
          MissionResult{1000,260,0,2240}.grade(1) == 'B' &&
          MissionResult{1000,100,0,0}.grade(1) == 'C',
          "Grades should use the highest eligible result");
    for (float speed : {4.f,10.f}) {
        Simulation s;
        s.startRide(RideMode::Lunch);
        for (auto& rider : s.traffic) rider.active=false;
        s.player.z=lunchBumps[0]-.04f;
        s.player.speed=speed;
        run(s,60,8);
        check(s.bumpLift() > 0 && s.collisions() == 0, "Bumps should lift the bike without losing a heart");
        if (speed > 5) check(s.player.speed < 8, "Fast bump crossing should briefly slow the bike");
        else check(s.player.speed >= speed, "Controlled bump crossing should retain speed");
    }
    Simulation s;
    s.startRide(RideMode::Lunch);
    for(auto& rider:s.traffic) rider.active=false;
    s.player.z = lunchJunction-6.f;
    s.player.speed = 0;
    int shuttles = 0, cars = 0, consecutiveGreen = 0, longestGreen = 0, greenWindows = 0;
    for (int frame = 0; frame < 49 * 60; ++frame) {
        s.update(1.f/60,{0,false,false,true});
        const Signal signal = s.junctionSignal(lunchJunction);
        for (const Rider& rider : s.traffic) {
            if (!rider.active || std::abs(rider.x) > 6.f ||
                rider.junctionMotion == JunctionMotion::Road) continue;
            const float halfReach = rider.vehicle == Vehicle::None ? .63f : vehicleLength(rider.vehicle)/2 + .29f;
            if (std::abs(rider.x) > 2.73f + halfReach) continue;
            if (rider.vehicle == Vehicle::Shuttle) ++shuttles;
            if (rider.vehicle == Vehicle::Car) ++cars;
            check(signal != Signal::Go, "Green must clear the full steering corridor");
        }
        if (signal == Signal::Go) {
            if (consecutiveGreen == 0) ++greenWindows;
            longestGreen = std::max(longestGreen,++consecutiveGreen);
        } else consecutiveGreen = 0;
    }
    check(shuttles > 0 && cars > 0 && greenWindows == 4 && longestGreen > 240 && s.collisions() == 0,
          "Waiting must reveal the three waves and recurring multi-second gaps without losing hearts");

    s.startRide(RideMode::Lunch);
    Simulation retry;
    retry.startRide(RideMode::Lunch,42);
    for (int frame = 0; frame < 11 * 60; ++frame) {
        const Input input{frame < 24 ? 1 : 0, false, false, frame >= 75 && frame < 145};
        s.update(1.f/60,input);
        retry.update(1.f/60,input);
        for (int i = 0; i < s.trafficCount(); ++i) {
            const Rider& a = s.traffic[i];
            const Rider& b = retry.traffic[i];
            check(a.id == b.id && a.active == b.active && a.personality == b.personality &&
                  near(a.x,b.x) && near(a.z,b.z) && near(a.heading,b.heading),
                  "Lunch retries must reproduce positions and motion regardless of seed");
        }
    }

    // Approach the earlier crossing late, then put the rider in the crossing body.
    s.startRide(RideMode::Lunch);
    s.player.speed = 0;
    run(s,60,24*60,{0,false,false,true});
    check(s.junctionSignal(lunchEarlyCrossing) == Signal::Prepare,
          "Waiting far away must not consume the earlier car's wave");
    s.player.z = lunchEarlyCrossing;
    for (int frame = 0; frame < 4*60 && s.collisions() == 0; ++frame)
        s.update(1.f/60,{0,false,false,true});
    check(s.collisions() == 1 && s.traffic[s.impact().rider].vehicle == Vehicle::Car,
          "A car entering after an arbitrarily late approach must collide in the rendered path");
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
    {
        std::ofstream legacy(path);
        legacy << "BIKERUSH 1\n41.25\n49.5\n0\n0\n960\n120\n";
    }
    Records records = Records::load(path);
    check(records.lunchUnlocked() && records.missionSeconds[0] == 41.25f &&
          records.missionSeconds[1] == 49.5f && records.missionScores[0] == 0 && records.missionGrades[0] == '-',
          "Legacy times and unlock must migrate without an inferred score");
    check(!records.update(RideMode::Class, false, 30, 270, 15000, 'S'),
          "Failed missions should not alter either record");
    const auto slower = records.update(RideMode::Class, true, 44, 275, 8300, 'A');
    check(slower.highScore && !slower.bestTime, "A slower run can still improve the score");
    const auto faster = records.update(RideMode::Class, true, 40, 275, 4900, 'B');
    check(faster.bestTime && !faster.highScore && records.missionGrades[0] == 'A',
          "A faster, lower score must preserve the high-scoring run's grade");
    check(!records.update(RideMode::Class, true, 40, 275, 8300, 'S'),
          "Ties must preserve both records and the associated grade");
    const auto lunch = records.update(RideMode::Lunch,true,47,228,5600,'A');
    check(lunch.bestTime && lunch.highScore, "A Lunch run can independently set both records");
    check(records.save(path), "Version 2 should replace a version 1 file");
    records = Records::load(path);
    check(records.missionSeconds[0] == 40 && records.missionScores[0] == 8300 &&
          records.missionGrades[0] == 'A' && records.endlessSeconds == 120 &&
          records.endlessMetres == 960 && records.lunchUnlocked() &&
          records.missionSeconds[1] == 47 && records.missionScores[1] == 5600 && records.missionGrades[1] == 'A',
          "Version 2 should round-trip independent values and old slots");
    {
        std::ofstream malformed(path);
        malformed << "BIKERUSH 2\n41.25\n49.5\n0\n0\n0\n0\n9000 F\n0 -\n0 -\n0 -\n";
    }
    check(!Records::load(path).lunchUnlocked(), "A failed grade must be rejected in a saved high score");
    fs::remove(path);
}
}

int main() {
    for (const Landmark& location : campusLandmarks) {
        int identities = 0;
        for (const Landmark& candidate : campusLandmarks)
            if (candidate.id == location.id) ++identities;
        check(identities == 1, "Each campus landmark needs one registry entry");
    }
    check(landmarkAt(LandmarkId::TeachingSix, worldBlock(RideMode::Class, algebraArrival / campusBlockMetres)) &&
          algebraArrival % campusBlockMetres == teachingEntranceOffset, "Teaching Six entrance must match mission arrival");
    check(landmarkAt(LandmarkId::Sports, worldBlock(RideMode::Class, 3)) &&
          landmarkAt(LandmarkId::ZijingField, worldBlock(RideMode::Class, 4)), "Sports sites must be adjacent on the Algebra route");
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
    crossingAndClockChecks();
    junctionLayoutChecks();
    algebraSliceChecks();
    lunchDeltaChecks();
    emergencyBrakeChecks();
    recordsChecks();
    std::cout << "Controls, speed, replay, hitch, traffic, collision and route checks passed.\n";
}
