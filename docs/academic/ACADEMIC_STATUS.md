# Course project materials

## Milestone 5.2 submission and defense

The supplied `Project2026C+++.pdf` confirms that classes, File I/O and corresponding headers and source files are mandatory. The grading split is 30 points for design, 20 for the manual and 50 for implementation. Test cases, a complete screen recording, the summary and detailed AI use are required. Submission is December 29 and individual demonstrations are December 31. Team member names, contributions and individual demonstrations require confirmation by the team.

The revised requirements analysis covers the timed 275 m Algebra mission from Zijing to Teaching Six and the unlockable 228 m Lunch return to Zijing Canteen. The player manages gaps with continuous steering, automatic cruise, acceleration, two braking controls and a silent bell. The game persists independent best times and scored ranks. A pair of authored routes and several reused campus landmarks provide the two playable missions. [User manual](../../README.md) · [Game rules](../specifications/GAME_RULES.md) · [Native test and recording index](../evidence/milestone-5.2/README.md)

```mermaid
classDiagram
    RidePresentation *-- RideClock
    RidePresentation *-- CollisionAnimation
    RidePresentation ..> Records
    RidePresentation ..> Simulation
    Simulation *-- Rider : player and fixed traffic array
    Simulation *-- CollisionEvent
    Simulation *-- ArcadeScore
    Simulation ..> Route
    Handbook *-- Simulation : isolated scoring lesson
    Renderer ..> Simulation : const state and signal readings
    Renderer ..> CollisionAnimation
    Renderer ..> Records
```

| Module | Members to explain | Functions to demonstrate |
| --- | --- | --- |
| `Simulation` and `Rider` | Fixed arrays of riders and effects, stable rider IDs, approach and rescue ticks, collision protection, `wheel`, independent `crank` and a pass target that can name the player or another rider | `void startRide(RideMode, std::uint32_t)` initializes the route. `float update(float, Input)` advances 120 Hz steps with a 250 ms cap. `SignalReading signalReading(float) const` reads the phase and transition time from the traffic clock. `Rider::roll(float)` advances both phases from distance. |
| `Renderer` and `CollisionAnimation` | Shared procedural meshes and render targets, display-side collision age and the contact snapshot | `prepareCampus()` builds the static geometry. `draw3D()` and `draw2D()` present simulation state. `drawHud()` reads current pace and charge. `releaseCampus()` frees the GPU resources. |
| `Handbook` | Active spread, example, focus, loop age and an isolated `Simulation` for real scoring examples | `open()` resets the spread. `update(float)` handles navigation and runs the loop. `draw(const Renderer&) const` presents illustrations on the logical canvas. |
| `Records` | Four legacy-compatible time, score and grade slots plus endless statistics | `RecordUpdate update(RideMode, bool, float, float, int, char)` accepts a successful performance. `load(const std::string&)` validates v1 and v2. `save(const std::string&) const` writes a temporary file and replaces the save. |
| `RidePresentation` and `RideClock` | Countdown, pause, impact animation, arrival timing, presentation and one-time record update flags | `RideClock::advance(float)` returns the active time after countdown. `RidePresentation::advance()` runs the ride, freezes the game clock at the ending, and offers the postcard or failure screen. |

The crank advances by `distance / wheelRadius * pedalGear` before its own wrap. Both shoes use their pedal endpoints, with half a revolution between pedals. Delivery scooters keep both shoes on the deck. The passing algorithm follows the nearest leader and checks the adjacent lane before committing. It tracks the same target until rear clearance and checks the original lane before returning. The signal capsule shares the approach and rescue clocks with the traffic. Score and mission time come from the simulation. The final score adds the success award, time bonus and conditional heart bonus to skill points.

Codex inspected the handoff and pinned branch, reproduced the player-targeting defect, implemented and iterated the C++ changes, verified native rendering and file I/O, drove scripted input, and drafted the acceptance and storage reports. The team can demonstrate its own contributions by tracing a fixed simulation step and safe pass, explaining the authored route and cached landmark geometry, and reproducing an independent high-score or best-time update and reload. Owners still need to confirm each teammate’s responsibilities and run the individual defense.

## Earlier checkpoints

The [Revision 3.4 defense handoff](REVISION_3.4_HANDOFF.md) and [native evidence](../evidence/revision-3.4/MANIFEST.md) accompany the historical entries below.

## Revision 2.0 addendum

The current executable has two missions, distinct failures, persistent high scores with ranks, and independent best times. The earlier sections record the project checkpoints. For current requirements, procedures, captures and verification coverage, use the [design package](../design/TBR-DR-01_Final/README.md), [manual](../../README.md), and [runtime register](../design/TBR-DR-01_Runtime.md).

The implementation keeps the existing C++17 simulation, renderer and file-backed records modules. The renderer caches vertex-colored canopy geometry and fixed destination images. It draws tutorial and result character poses from the same procedural models as gameplay. The delivery pass retains a leader ID while the rider uses a checked adjacent lane. Visual effects emit on fixed steps and age independently of the wheel positions. Ordinary falls use the recorded contact location for their initial pose, then blend back to the simulated bicycle. Record migration reads version 1 times and writes version 2 scores, ranks and times.

Codex assisted with this implementation, authored the optional Raylib verification runner, and generated the runtime evidence. Teammates should confirm their own contributions, rehearse the ride and record workflows, and be prepared to explain the relevant algorithms. Individual defense and submission steps remain team responsibilities.



## Proposal and requirements analysis

Tsinghua Bike Rush is a C++ arcade cycling game. The player rides from Zijing Residence to Teaching Building Six while judging gaps in cyclist and pedestrian traffic. The current deliverable is one playable mission, procedural campus art and persistent best times. The mission target is arrival within 55 seconds and fewer than three distinct collisions.

The supplied course summary assigns 30% to the design specification, 20% to the manual and 50% to implementation. It identifies four mandatory technical requirements with a score cap of 60 if they are missed. Inheritance, polymorphism and templates are optional. The original `Project2026C+++.pdf` was unavailable in the project, attachments and local course folder, so the mapping below uses the supplied requirements. The brief lists submission on December 29 and the demonstration on December 31.

The functional requirements are continuous steering, automatic cruise, acceleration and two levels of braking, persistent seeded traffic, collisions with temporary protection, a timed arrival, an optional illustrated guide, and a persistent best time. The delivery platform is C++17 with Raylib 5.5 and CMake. The assets are made in code, and the game is silent. A successful clean scripted ride demonstrates that the route can be completed. Human difficulty and visual quality also require playtesting.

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
| Renderer | Scene geometry, actor poses and screen projection. Owns the lifetime of the module’s cached dorm meshes and render targets through its campus methods. `CollisionAnimation` supplies a timed collision pose. | `void prepareCampus() const` and `void releaseCampus() const` bracket GPU resources. `draw3D`, `draw2D`, `drawTrafficGuide`, and `drawHud` consume gameplay data. See `include/Renderer.h` for full prototypes. |
| Records | Four mission times, endless distance and endless survival time. | `bool update(RideMode, bool, float, float)` applies a valid improvement. `bool save(const std::string&) const` writes a temporary file and renames it. `static Records load(const std::string&)` validates and loads version 1. |
| RideClock | Countdown and pause state. | `float advance(float)` returns the portion of frame time available to an active ride. |
| Main | Owns the window, menu state, input mapping, ride timing, record persistence and rendering dispatch. | `int main(int, char**)` initializes resources, runs the game loop and releases resources at exit. |

The implemented structure uses three principal modules and shared value types. This differs from the earlier 16-class sketch. The simulation represents traffic with a tagged `Rider` value, so riders with different behavior use the same fixed-size array and update loop. Renderer reads simulation data. Records depends only on the route enumeration and standard-library file streams.

Gameplay uses a 120 Hz fixed step. Traffic uses authored, seeded positions and stable IDs. Leading and crossing actors change the space available for passing. Physical contact, temporary protection, and the overlap flag distinguish one incident from the next. A scored flag allows one pass award per rider. A normal pass is worth 100 points and a close safe pass is worth 160 before the multiplier. Clean crossings and sustained speed can also score. The existing arrival bonus is 500 points plus 25 per remaining second. A collision resets the combo.

Wheel phase comes from travel distance. Each pedal and shoe shares one crank-phase calculation, so zero travel holds the pose. The class route runs along positive Z. Teaching Six faces the road from negative X, and the lateral animation uses the same sidewalk and entrance coordinates as the model. The 275 m arrival marker freezes the clock before the scripted park and walk. Stadium railings and planting follow the boundaries of the original sports geometry.

## User manual and test record

[README.md](../../README.md) contains setup, launch, controls, route and file locations. [GAME_RULES.md](../specifications/GAME_RULES.md) describes timing and failure. Play is on the main corridor. Steering is continuous, Space stops forward travel while the mission timer continues, and pause freezes gameplay.

CTest covers movement and braking, timer and pause, traffic, collision protection and failure, arrival and retry, and records. See the [submission screenshots](../../submission/evidence/), [scripted screen recording](../../submission/evidence/software-demo.gif), and [verification record](../specifications/PROGRESS.md). The local build also contains the [full-resolution captures and replay logs](../../build/macos-v07-release/evidence/submission/verified/). Team review and individual defenses remain pending.

## Summary and AI contributions

The completion passes restored the Space input path, joined procedural streets into planted frontages, and added optional tutorial cards and clear ride controls. The main implementation challenges were keeping pedals and feet synchronized, keeping tall scenery away from the hazard corridor, and aligning the roadway, building and arrival in the camera’s coordinate system. Codex assisted with code inspection, implementation, test execution, capture scripting, and this documentation. Actual student responsibilities, edits and reviews await confirmation from the team.

### Test cases and evidence

| Workflow | Verification |
| --- | --- |
| Menu and optional guide | Title, five guide cards and mission panel captures are in the evidence directory. The demo drives the game's keyboard and mouse input queries with deterministic values. |
| Ride, emergency stop and arrival | CTest exercises the simulation. The demo enters the ride through the actual menu loop and captures braking, the entrance approach, the dismount, results, retry and pause. It writes the best time to an initially empty record file in the evidence directory. |
| Failure branches and records | CTest passed timeout, third-impact, temporary-protection and record round-trip checks. The demo captures the broken-heart animation on retry. |
| Architecture and presentation | The final views show a planted residential street and avenue, sports and Teaching Six. The C1 inspection stills show the full field, four courts and building massing. |
| Performance | The seed-42 render benchmark reports ordinary and congested frame times at 1280×720 logical and 2560×1440 framebuffer resolution. See the current run in the [verification record](../specifications/PROGRESS.md). |

Each teammate can use one of these defense prompts aligned to their actual contribution.

- Explain the fixed step and steering sign, then show the emergency stop and a safe crossing.
- Explain the cached dorm mesh and the Teaching Six coordinate change, then show the dismount route.
- Explain how the record file is validated and replaced, then demonstrate a new record and a relaunch.

Intel macOS Debug and Release builds are covered by CTest. Windows x64 build and runtime remain unverified.

## Two-mission delta

`Campus.h` holds the two authored traversals, the arrival markers and the locations of the Lunch bumps and crossings. The Lunch sequence descends through shared block identities before connecting to Zijing Canteen. Player travel remains along positive Z. The field already occupies the rider-right side in the shared coordinates, and the Lunch renderer puts the C Building across the road on rider-left. No global mirroring or steering sign changes are used.

The Lunch crossing reuses inactive junction slots in the fixed traffic array. The phase is a function of simulation time, with timed vehicle and follower paths and a recurring gap. The crossing body uses travel-axis dimensions for contact. The bump triggers only when the player's longitudinal movement crosses its location, independently of the collision system. MissionResult separates skill points from completion, time and hearts bonuses. Records version 1 still has four best-time slots. Lunch uses the second and reads unlock eligibility from the first.

Architectural references include the [Tsinghua student guide identifying C Building west of the field](https://www.is.tsinghua.edu.cn/guojixueshengshenghuozhinanzhongwen8.23.pdf#page=7), [the campus field article](https://www.tsinghua.edu.cn/info/1182/46846.htm), [Tsinghua Dining Services](https://www.tsinghua.edu.cn/ysfwzx/info/1004/1007.htm), and [the photographed Zijing Canteen entrance](https://www.amap.com/place/B0FFF4NS7W). The road connection, crossing and approach distances are compressed adaptations. The field retains its documented rectangular circuit with rounded corners. The C Building and canteen models show verified silhouettes and glazing cues, with simplified floor and window treatment. A measured architectural survey was unavailable.

Lunch test evidence is in `build/macos-v07-release/evidence/lunch/`. `input-check.log` records a scripted keyboard and mouse pass through both missions and reloading both times from disk. `balance.log` compares six careful and six maximum-throttle attempts. `performance.log` records the final Intel Release renderer route replay. Manual difficulty and Windows remain unverified.


## Corrective pass engineering notes

The fixed 120 Hz simulation remains the source of truth for position and time. In Lunch, an authored roadside list sets each rider's starting position, direction and pace. Mutable state stays in the fixed traffic array. The two crossing clocks start on approach. Each movement definition supplies direction, delay, duration and lateral-to-longitudinal turn curvature. Vehicle collision projects the player offset onto the vehicle heading, and the renderer projects the same vehicle dimensions for culling. The mixed-wave pedestrian remains on the sidewalk between crossings.

Bump lift is a bounded takeoff arc followed by a smaller landing bounce. Speed loss and wobble scale with entry speed above 18 km/h. The simulation applies the penalty once when the player crosses the bump location. Presentation uses the same lift for both bicycle and rider.

The version 2 records file extends the version 1 time slots with score/rank pairs. The UI saves on a strict improvement, displays separate outcomes for score and time, and uses actual in-game destination meshes cached as two small textures.

The C Building uses a curved footprint opening toward the field, with a central plaza. Zijing Canteen is framed with existing procedural five-storey dormitory geometry. Courtyard spacing, the T-junction and the route are compressed for playability. The campus references establish the district layout and visible building forms. A measured survey remains unavailable. [Tsinghua student guide and C Building photograph](https://is.tsinghua.edu.cn/guojixueshengshenghuozhinanzhongwen8.23.pdf#page=7), [Tsinghua athletics map](https://qiyuan.tsinghua.edu.cn/intro/2018/11032/01%E6%B8%85%E5%8D%8E%E5%A4%A7%E5%AD%A6%E4%BD%93%E8%82%B2%E9%83%A8%E7%94%BB%E5%86%8C.pdf#page=41), [Zijing apartment district](https://www.tsinghua.edu.cn/info/1360/1399.htm), [Zijing Canteen facade photo](https://aos-comment.amap.com/B0FFF4NS7W/comment/content_media_external_file_23739_ss__1755764776261_20265383.jpg).

AI assistance covered traffic diagnosis and implementation, render and UI edits, record migration, test additions and scripted replay verification. For the individual defense, the traffic contributor can trace approach distance to crossing pose, the rendering contributor can show which transforms place the courts and cached landmarks, and the record contributor can demonstrate an independent time improvement loaded from disk. Team responsibilities should reflect the team's actual contributions.

## Relentless Challenge implementation

The approved Lunch design adds two one-sided junctions and a final four-way junction. Deterministic approach timers and authored turning paths keep traffic reproducible. The existing simulation owns collision state and the mission clock. A separate rescue tick count advances traffic while preserving the impact location and the recorded result. Delivery overtaking chooses a clear lane and remains committed until the rider passes its leader. Each comic effect holds a rider ID and lifetime, and the renderer projects it after the HUD.

AI assistance covered the route and traffic changes, procedural landmark and rescue art, Records confirmation, test coverage, and verification. During the individual defense, a teammate can explain the turning-path tangent and collision heading, the rescue clock, or how canceled and committed record resets affect the save. Detailed results and architectural sources are in the [verification record](../design/VERIFICATION.md).


## Visual Milestone 4

AI assistance covered the procedural handbook illustrations, shared interface drawing,
crank and contact-shadow adjustments, district geometry, candidate rendering and
scripted evidence. Team members should be able to explain the separation between the
fixed-step simulation, elapsed presentation timelines, renderer and records. For the
demo, show how game-state values drive the speed readout and the handbook's pass
awards, how the opposing crank angles are computed, and how the reveal shares a
single native rider atlas while positioning each rider independently. Existing
team assignments and the earlier submission recording are in the
[Revision 3.4 defense handoff](REVISION_3.4_HANDOFF.md). The
[Milestone 4 review](../evidence/milestone-4/README.md) documents the revised build and
scripted Intel Mac evidence.
