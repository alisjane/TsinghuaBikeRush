# Course project materials · V0.7 Checkpoint B revision

## Proposal and requirements analysis

Tsinghua Bike Rush is a C++ arcade cycling game. The player rides from Zijing Residence to Teaching Building Six while judging gaps in cyclist and pedestrian traffic. The current deliverable is one playable mission, procedural campus art and persistent best times. The mission target is arrival within 55 seconds and fewer than three distinct collisions.

The revision brief identifies four mandatory course requirements and a score cap if any are missed. The exact file `Project2026C+++.pdf` was unavailable in the supplied attachments and local project materials. Check the original assignment before submitting this document or certifying course compliance.

| Requirement from the revision brief | Current implementation |
| --- | --- |
| C++ classes | `Simulation`, `Renderer` and `Records` organize gameplay, rendering and persistence. |
| File I/O | `Records::load` and `Records::save` use C++ file streams. The CTest suite exercises missing data, malformed data and a valid write/read round trip. |
| Corresponding headers and sources | `Simulation.h/.cpp`, `Renderer.h/.cpp` and `Records.h/.cpp`. Small data and timing helpers have header implementations. |
| C++ core implementation | CMake enforces C++17. Simulation and records compile and run tests with graphics disabled. |

## Design specification

```mermaid
classDiagram
    Simulation *-- Rider : player and traffic slots
    Simulation *-- CollisionEvent : last impact
    Simulation *-- ArcadeScore : ride score
    Simulation ..> Route : campus definition
    Renderer ..> Simulation : reads world state
    Renderer ..> CollisionAnimation : impact pose
    CollisionAnimation *-- CollisionEvent
    Records ..> RideMode : best per mode
    RideClock ..> Simulation : active time passed by main
```

| Module | Data members and responsibility | Main entry points |
| --- | --- | --- |
| Simulation | Player and fixed traffic slots store position, speed, wheel phase and archetype. Private members track input, camera follow, junction cycles, collision protection, score and the mission clock. | `void startRide(RideMode, std::uint32_t)` initializes a seeded route. `float update(float, Input)` advances fixed steps. `RouteResult result() const` returns riding, arrival, timeout or collision failure. |
| Renderer | Scene geometry, render target, actor poses and screen projection. `CollisionAnimation` supplies a timed collision pose. | `void prepareCampus() const` and `void releaseCampus() const` bracket GPU resources. `draw3D`, `draw2D`, and `drawHud` render simulation state. See `include/Renderer.h` for full prototypes. |
| Records | Four mission times, endless distance and endless survival time. | `bool update(RideMode, bool, float, float)` applies a valid improvement. `bool save(const std::string&) const` writes a temporary file and renames it. `static Records load(const std::string&)` validates and loads version 1. |
| RideClock | Countdown and pause state. | `float advance(float)` returns the portion of frame time available to an active ride. |
| Main | Owns the window, menu state, input mapping, ride timing, record persistence and rendering dispatch. | `int main(int, char**)` initializes resources, runs the game loop and releases resources at exit. |

The current simulation represents traffic with a tagged `Rider` value. The approved eventual architecture describes `TrafficEntity`, `Cyclist` and `Pedestrian`. Those classes do not exist in this checkout. The class diagram describes the implementation as it stands.

Gameplay uses a 120 Hz fixed step. Traffic uses authored, seeded positions and stable IDs. Wheel phase comes from travel distance. In the renderer, each pedal and its shoe share one crank-phase calculation, so zero travel holds the pose. Procedural bodies vary the taper and upper posture of a single continuous surface. The court and crosswalk fixes separate overlapping surfaces by their intended construction layers.

## User manual and test record

[README.md](README.md) contains setup, launch, controls, route and file locations. [GAME_RULES.md](GAME_RULES.md) describes timing and failure. Play is on the main corridor. Steering is continuous, Space stops forward travel while the mission timer continues, and pause freezes gameplay.

CTest covers movement and braking, timer and pause, traffic, collision protection and failure, arrival and retry, and records. The matching Raylib replay logs and gameplay frames are in `build/macos-v07-release/evidence/b-revision/`. Use those together with the [verification record](PROGRESS.md). A scripted title-to-arrival-and-results recording is available at `build/macos-v07-release/evidence/b-revision/mission-demo.gif`. Team review and individual defenses remain pending.

## Summary and AI contributions

The revision targeted visual problems while preserving the accepted simulation. The main implementation challenges were keeping pedals and feet synchronized across archetypes, retaining comparable body envelopes, and tracking overlapping world surfaces. Codex implemented and tested the revision and drafted this record. Document actual student review, edits, responsibilities and individual demonstrations before submission.
