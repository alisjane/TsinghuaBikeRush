# Design specification

## Source layout and class relationships

```text
main (window loop and screen state)
  owns a Simulation, Renderer, Records, Handbook and RidePresentation
  reads player input and passes active time to Simulation::update
  sends completed results to Records and passes read-only state to Renderer
RidePresentation contains RideClock and CollisionAnimation
Simulation contains a player Rider, a fixed array of traffic Riders,
  route counters, a score state, junction timers and collision state
Handbook contains a separate practice Simulation for the passing lesson
Campus.h provides route, junction, zone and landmark tables used by both renderers
```

| Type or file | Data and role | Member or function |
|---|---|---|
| `Simulation.h` / `Simulation.cpp` | Stores mode and seed, player location, traffic slots, clocks, score and route state. | `void startRide(RideMode mode, std::uint32_t seed = 2026)` initializes a ride. `float update(float frameTime, Input input)` advances fixed steps. `MissionResult missionResult() const` produces the points breakdown. `junctionSignal(float distance) const` reads a crossing phase. |
| `Rider`, `Input`, `MissionResult` | Value types for a traffic participant, held controls and completed result. Rider fields include X, Z, speed, direction, behaviour and contact flags. | `Rider::roll(float)` advances wheel phase from travel. `MissionResult::total() const` adds the four score fields. `grade(int, RideMode) const` resolves rank. |
| `Records.h` / `Records.cpp` | Four timed slots with arrays for best times, high scores and rank, plus two legacy endless values. | `static Records load(const std::string& path)` parses V1 and V2. `bool save(const std::string& path) const` writes V2. `update(RideMode, bool, float, float, int, char)` reports which record improved. |
| `Renderer.h` and three renderer sources | Reads simulation state and draws 3D geometry, projected sprites or screen overlays. Reusable scenery meshes live in the 3D source. | `prepareCampus() const` and `releaseCampus() const` bracket mesh ownership. `draw3D()`, `draw2D()` and `drawHud()` draw the three parts of a ride view. |
| `Handbook.h` / `Handbook.cpp` | Holds the page, focus, illustration time and a practice simulation. | `open()` resets the guide. `bool update(float dt)` handles navigation. `draw() const` draws the current lesson. |
| `RideClock.h` / `Presentation.h` | Ride clock stores countdown and pause, with presentation state tracking collision, parked arrival and transition times. | `RideClock::advance(float)` returns the fraction of the frame available for active play. |
| `Campus.h` | A fixed array of 24 m block types, separate mission sequences and a landmark registry. | `worldBlock(RideMode, int)` maps the local ride block to the shared scenery index. `landmarkAt(LandmarkId, int)` tests a named placement. |

The team uses composition where a type owns smaller values. For example, a simulation contains Riders. The renderer takes the simulation by constant reference so it can read the current world without copying it or altering ride state.

## Core algorithms

1. Each rendered frame reads keyboard input. The countdown and pause decide how much time goes to the ride. The simulation adds that time to an accumulator and runs steps of 1/120 second so that changing the rendering speed has less effect on movement. It caps frame contribution at 250 ms.
2. The rider steers across world X and advances along Z. The change in distance uses the old and new speed within the tick. Traffic uses seeded placement and staged junction phases. A snapshot gives traffic a consistent view of nearby riders for that step.
3. A contact tests longitudinal and lateral overlap. An ordinary hit reduces pace and hearts and starts a short protection window. Passing and crossing rules award points only after the motion qualifies. The simulation resolves the deadline and arrival, then returns a result used by the UI and records.
4. Record loading checks the version and fields. Each eligible mission success updates best time independently of score and rank. The writer closes a sibling temporary file before renaming it over the previous save.
5. Native 3D draws the world from procedural geometry. Screens are drawn at a fixed logical layout and scaled to the window. The projected view uses screen-space approximation for road, repeating scenery and actors. Camera and scenery positions have no effect on the simulation rules.

## East Sports Field

The original model used a 35 × 27.6 foundation with its long side across the road. The new model draws the slab, turf, track, goals, pitch lines, seating and runners in field-local coordinates. A 90° turn around the vertical Y axis makes local X parallel to world Z. The track samples two bowed ends connected by straight sections. Insetting the samples produces each lane line. The runner travels between adjacent samples, and the line connecting them gives its heading before the same whole-model turn.

The pavement and fence are placed in road coordinates because the entrance has to cross the sidewalk edge. The path and gate line up with a gap in the near stand. The drawing code checks the full field box before it skips an offscreen field because the footprint extends beyond its 24 m block. The change shifts one nearby Lunch backdrop building to clear that footprint. F1 keeps its repeating scenery. An internal review option preserves the earlier five-lane field for historical comparison.

| Figure | Evidence |
|---|---|
| Field development | [C1, accepted, corrected and aerial comparison](../comparison-boards/05-sports-field.md) |
| Sports Field during a ride | [Algebra camera](../visuals/candidate/algebra-ride-96.png) · [Lunch camera](../visuals/candidate/lunch-ride-105.png) |
| Other procedural models | [Mascot](../comparison-boards/02-mascot.md) · [Bicycle](../comparison-boards/03-bicycle.md) · [Campus](../comparison-boards/04-campus.md) |

The layout is a compressed campus representation. The build includes no imported game art or soundtrack. Historical illustrations and photos serve as documentation.
