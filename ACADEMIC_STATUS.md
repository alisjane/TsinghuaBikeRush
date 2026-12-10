# Course project materials · V0.7 final completion pass

## Proposal and requirements analysis

Tsinghua Bike Rush is a C++ arcade cycling game. The player rides from Zijing Residence to Teaching Building Six while judging gaps in cyclist and pedestrian traffic. The current deliverable is one playable mission, procedural campus art and persistent best times. The mission target is arrival within 55 seconds and fewer than three distinct collisions.

The final brief assigns 30% to the design specification, 20% to the manual and 50% to implementation. It identifies four mandatory technical requirements with a score cap of 60 if they are missed. Inheritance, polymorphism and templates are optional. The exact file `Project2026C+++.pdf` was unavailable in the supplied attachments and local project materials. Check the original assignment before submitting this document or certifying course compliance.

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

The current simulation represents traffic with a tagged `Rider` value. The class diagram documents the implemented ownership and dependencies.

Gameplay uses a 120 Hz fixed step. Traffic uses authored, seeded positions and stable IDs. Wheel phase comes from travel distance. In the renderer, each pedal and its shoe share one crank-phase calculation, so zero travel holds the pose. Procedural bodies vary the taper and upper posture of a single continuous surface. The court and crosswalk fixes separate overlapping surfaces by their intended construction layers.

## User manual and test record

[README.md](README.md) contains setup, launch, controls, route and file locations. [GAME_RULES.md](GAME_RULES.md) describes timing and failure. Play is on the main corridor. Steering is continuous, Space stops forward travel while the mission timer continues, and pause freezes gameplay.

CTest covers movement and braking, timer and pause, traffic, collision protection and failure, arrival and retry, and records. The matching Raylib replay logs and gameplay frames are in `build/macos-v07-release/evidence/final/`. Use those together with the [verification record](PROGRESS.md). A scripted title-to-arrival-and-results recording is available at `build/macos-v07-release/evidence/final/software-demo.gif`. Team review and individual defenses remain pending.

## Summary and AI contributions

The completion pass restores the Space input path, joins procedural streets into planted frontages, and adds optional tutorial cards and clear ride controls. The main implementation challenges were keeping pedals and feet synchronized across archetypes, retaining comparable body envelopes, and tracking overlapping world surfaces. Codex implemented and tested the revision and drafted this record. Document actual student review, edits, responsibilities and individual demonstrations before submission.

### Test cases and evidence

| Workflow | Verification |
| --- | --- |
| Menu and optional guide | Title, guide and mission panel captures are in the final evidence directory. The demo drives the game's keyboard and mouse input queries with deterministic values. |
| Ride, emergency stop and arrival | CTest exercises the simulation. The demo enters the ride through the actual menu loop and captures braking, the result, retry and pause. It writes the best time to a record file in the evidence directory. |
| Failure branches and records | CTest covers timeout, third impact, protection and record loading and saving. |
| Architecture and presentation | The final views show a planted residential street and avenue, sports and Teaching Six. The C1 inspection stills show the full field, four courts and building massing. |
| Performance | The seed-42 render benchmark reports ordinary and congested frame times at 1280×720 logical resolution. |

For an individual demonstration, each teammate should describe the code they actually contributed or reviewed, reproduce one test, and show one relevant workflow in the running game.

The Intel macOS build passed Debug and Release CTest. The C1 release replay serves as the performance comparison. Median/p95 went from 11.68/18.74 ms to 11.85/37.67 ms in ordinary traffic and from 11.91/19.71 ms to 10.75/18.06 ms in congestion. The final ordinary p95 remains above 20 ms. The game uses procedural art, cached dorm geometry and a fixed-resolution world render target on Retina displays.
