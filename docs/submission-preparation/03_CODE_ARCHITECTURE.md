# Code architecture

Source reference `a313b0bd8e8e217b6fa98360f9d2f5abc8b96f20`. `simulation` is a CMake library containing the headless simulation and records. The `TsinghuaBikeRush` executable adds application screens, drawing and the Raylib window. `simulation_test` links the headless library. Optional `visual_review` is a scripted evidence target that compiles the production drawing and UI code into its test translation unit. [Build definition](../../CMakeLists.txt), [visual runner](../../tests/visual_review.cpp)

## Complete production file map

| File | Responsibility and dependencies |
| --- | --- |
| [`src/main.cpp`](../../src/main.cpp) | Initializes the window and runtime objects, receives input, transitions screens, advances rides, saves results, handles reset and draws each frame. Uses `ArcadeUi`, `Handbook`, `Presentation`, `Records`, `RideClock` and `Renderer`. |
| [`src/Simulation.cpp`](../../src/Simulation.cpp), [`include/Simulation.h`](../../include/Simulation.h) | Runs the player and traffic, timing, collision and mission scoring, using route and junction definitions from `Campus.h`. No Raylib dependency. |
| [`src/Records.cpp`](../../src/Records.cpp), [`include/Records.h`](../../include/Records.h) | Validates, updates and saves time, score and rank data. Uses route enums, standard streams and `std::filesystem`. |
| [`include/Campus.h`](../../include/Campus.h) | Holds route tables, named blocks, junction geometry, landmarks and mapping functions used by simulation, records and rendering. |
| [`include/RideClock.h`](../../include/RideClock.h) | Inline countdown and pause gate, called by `RidePresentation`. Uses `std::clamp` and `std::min`. |
| [`include/Renderer.h`](../../include/Renderer.h) | Public renderer and collision-animation interfaces. Includes Raylib, simulation and records declarations. |
| [`src/Renderer.cpp`](../../src/Renderer.cpp) | 3D campus geometry, cached meshes/textures, procedural characters, pose/arrival rendering, visibility, 3D cameras, and collision presentation. |
| [`src/RendererProjected.cpp`](../../src/RendererProjected.cpp) | Alternative 2.5D projected world and pose rendering from the same simulation state. |
| [`src/RendererHud.cpp`](../../src/RendererHud.cpp) | Gauge, timer, hearts, score, callouts and results, plus shared comic burst drawing. |
| [`src/RenderDrawing.h`](../../src/RenderDrawing.h) | Shared projection, palette, interpolation, crank geometry and comic burst declaration. Uses `ArcadeUi.h` for logical size and drawing types. |
| [`include/Presentation.h`](../../include/Presentation.h), [`src/Presentation.cpp`](../../src/Presentation.cpp) | `Presentation` namespace of functions for menu/record/postcard drawing and logical click targets. It is a namespace, with no object or class hierarchy. |
| [`include/Handbook.h`](../../include/Handbook.h), [`src/Handbook.cpp`](../../src/Handbook.cpp) | Owns eight interactive lesson pages. Uses common UI drawing and a separate simulation for the scoring example. |
| [`include/ArcadeUi.h`](../../include/ArcadeUi.h) | Shared 1280×720 logical canvas, button hit testing, pointer mapping, key state, pixel hearts, labels and icons, using Raylib and `SoftText.h`. |
| [`include/SoftText.h`](../../include/SoftText.h) | Procedural rounded glyphs, text measurement and drawing through Raylib. |
| [`include/RiderArt.h`](../../include/RiderArt.h) | Shared actor size/color constants and `trafficColor`, mapped from the simulation personality. |

## Relationships

```mermaid
classDiagram
    class Simulation {
        +Rider player
        +std::array traffic
        +Simulation()
        +startRide(mode, seed)
        +update(frameTime, input) float
        +missionResult() MissionResult
        +definition() Route
        -step(dt, input)
        -updateTraffic(dt)
        -checkTrafficContact(rider, slot, pedestrian, sideTraffic)
    }
    class Rider {
        +float x
        +float z
        +float speed
        +Personality personality
        +roll(metres)
        +setTravel(metres)
    }
    class Records {
        +std::array missionSeconds
        +std::array missionScores
        +std::array missionGrades
        +load(path) Records
        +save(path) bool
        +update(mode, arrived, seconds, metres, finalScore, grade) RecordUpdate
        +clearPlayableMissions()
        +lunchUnlocked() bool
    }
    class Handbook {
        +open()
        +update(dt) bool
        +draw()
        -Page page_
        -Simulation passDemo_
        -resetExample()
    }
    class Renderer {
        +prepareCampus()
        +releaseCampus()
        +draw3D(simulation, cameraX, time, ...)
        +draw2D(simulation, cameraX, time, collision)
        +drawHud(simulation, collision, ...)
    }
    class RidePresentation {
        +RideClock clock
        +CollisionAnimation collision
        +RecordUpdate recordUpdate
        +advance(simulation, records, input, dt)
        +showsResults(simulation) bool
    }
    class RideClock {
        +float countdown
        +bool paused
        +advance(frameTime) float
    }
    class CollisionAnimation {
        +CollisionEvent event
        +float elapsed
        +update(next, dt)
        +reaction() float
        +finished() bool
    }
    class AppMain["main function"]
    Simulation *-- Rider : player and fixed traffic array
    Simulation *-- CollisionEvent : latest impact
    Simulation *-- ArcadeScore : live score
    Simulation ..> Route : reads shared route table
    Simulation ..> Input : per update
    Handbook *-- Simulation : isolated scoring lesson
    RidePresentation *-- RideClock
    RidePresentation *-- CollisionAnimation
    RidePresentation *-- RecordUpdate
    RidePresentation ..> Simulation : advances by reference
    RidePresentation ..> Records : evaluates and saves result
    CollisionAnimation *-- CollisionEvent
    Renderer ..> Simulation : reads live state
    Renderer ..> CollisionAnimation : reads pose
    Renderer ..> RecordUpdate : draws result badges
    AppMain ..> Simulation : owns local object
    AppMain ..> Renderer : owns local object
    AppMain ..> Handbook : owns local object
    AppMain ..> Records : owns local object
    AppMain ..> RidePresentation : owns local object
```

`*--` means a member is stored by value. An arrow with dots means the module receives, reads or calls the other type. `main` is a free function. `Renderer` has no data members in its class declaration. Its graphics caches are file-scope objects. There are no inheritance arrows because these types use composition, ordinary parameters and value data.

## Members and access

| Type | Stored state and reason |
| --- | --- |
| `Simulation` | Public `player` and `traffic` let renderers read and regression/handbook fixtures place actors. Internally `pendingTime_`, `routeTicks_`, `activeRoute_`, `mode_`, `seed_` and `result_` control the tick/route lifecycle. `steeringTarget_`, `steeringHeld_`, `previousSteer_` and `cameraX_` hold steering and view interpolation. `emergencyDeceleration_`, `emergencyHeld_`, `resumeCruise_`, `braking_`, `charging_`, `chargeIntensity_`, `gaugeSpeed_`, `bellHeld_`, `bellRemaining_`, `brakePuffDelay_` and `brakeDust_` hold movement and its effects. `groups_`, junction position/cycle arrays, `lunchEarlyTick_`, `lunchSecondTick_`, `lunchFinalTick_`, `nextRiderId_` and `trafficCalls_` track authored encounters. `impact_`, `protection_`, `collisions_`, `recovery_` and `rescueTicks_` model hits. `bumpTime_`, `bumpHeight_`, `bumpSeverity_` and `bumpZ_` model bumps. `score_`, `cleanCrossings_`, `crossingHits_` and `fastTime_` aggregate skill data. The explicit constructor calls `reset()`. |
| `Rider` | Public value record. `x`, `z`, `speed`, `pace`, `lean`, `wheel`, `crank`, `heading` and `direction` describe pose/movement. `personality`, `vehicle`, `junctionMotion`, `state`, `homeX`, `age`, `variant`, `controlled`, `obstacle` and `protesting` describe roles. `id`, `spawnZ`, `active` and `removal` support lifecycle diagnostics. `overlapping`, `reaction`, `touched`, `ledPlayer`, `scored` and `nearDistance` support contact/score. `passTarget`, `passLane`, `deliveryBurst`, `deliveryHeading`, `bellCooldown`, `dustCooldown`, `dust`, `yieldX`, `yieldTime` and `flashingHeadlights` control interactions and effects. No explicit constructor, positions can use aggregate initialization. |
| `Records` and `RecordUpdate` | Public record fields store four timed best values, four high scores and four grades in separate `std::array`s. `endlessMetres` and `endlessSeconds` preserve separate legacy maxima. Returned flags `highScore`, `bestTime` and `endless` indicate which value improved. `Records` has implicit default construction with member initializers. |
| `Handbook` | Public `pageCount` is 8. Private `page_`, `focus_`, `example_`, `time_` track the selected lesson, controls, example and animation clock. Private `passDemo_` is a full `Simulation`. No explicit constructor. |
| `RideClock` and `RidePresentation` | `RideClock` exposes `countdown` (initially 3) and `paused`. Local `RidePresentation` stores `collision`, `clock`, `recordUpdate`, `recorded`, `saveFailed`, `pendingUnlock`, `unlockStarted`, `postcardSeen`, and times `time`, `go`, `arrival`, `failure`, `postcard`, `unlock`, `results`. These gate one-time writes and separate delivery of the final ride pose, postcard and reveal from simulation time. Structs have public members and default initialization. |
| `TrafficTrace` | Local diagnostic struct with public `observed` and `wasVisible` arrays of 128 entries and `next` sample time. Detects new IDs, visibility transitions, and removals. Its `update` writes only when a valid output stream is supplied. |
| `Renderer` and `CollisionAnimation` | `Renderer` has an implicit default constructor and draws through const methods. Explicit `prepareCampus()` and `releaseCampus()` bracket GPU-resource lifetime. `CollisionAnimation` holds the last `CollisionEvent` and effect age `elapsed` and uses the serial to detect a new impact. |
| `TrafficSnapshot` and `TrafficNeighbours` | Private `Simulation` structs. A per-tick snapshot copies rider values, stores nearby indices and their `count`. The neighbour record stores the distance and pace of the closest leader, stable `leader`, optional `partner` and `passRider` pointers into the live player or current snapshot, and an `oncoming` flag. These pointers do not outlive the tick. |

Other public data structs are `CollisionEvent` (serial, actor slot, displacement direction, impact type, final flag, player position and crank/wheel phase), `DeliveryDust` (position and time), `PassTarget` (stable rider ID or player flag), `SignalReading` (phase and seconds), `RescuePosition` (x/z), `TrafficCall` (position, time, ID, horn flag), `ArcadeScore` (points, combo, most recent award and feedback), `Input` (steering, acceleration, brake, emergency brake, bell), and `MissionResult` (completion, time, hearts and skill totals). `Route` contains title, destination, distance, deadline, starting block, and story/success text. `Junction` has layout, block, position and name, `Landmark` an ID and block, and `WorldPreview` candidate rendering switches. `RenderDrawing::Projection` maps depth to scale in the 2.5D view.

Key enums are `RideMode`, `Zone`, `JunctionLayout`, `Signal`, `LandmarkId` (campus data), `Personality`, `TrafficState`, `Encounter`, `JunctionMotion`, `ImpactKind`, `Vehicle`, `RouteResult` (simulation), `Screen` (application), private `Handbook::Page`, and `MochiPose`, `JunctionZoom`, `MascotShape`, `TitleLandmark`, `UiIcon` (presentation). Additional local drawing structs carry transient parameters, including `ScreenProjection`, `MountedBody`, `MountedStroke`, plus handbook `Key` and `Action`. Authored traffic tables use `LunchRider` and `CrossingMove`.

Fixed containers include 87 traffic slots (7 groups of 9 plus 8 for each of 3 junctions), an equally sized traffic snapshot and nearby-slot array, 24 traffic call slots, 8 brake-dust slots, 5 dust slots per rider, and the 32-entry campus map with 12 Algebra and 10 Lunch block indices. Group and crossing position arrays are indexed by slot. Stable IDs, rather than reused array indices, identify pass targets. Renderer working memory includes cached graphics resources and dynamically sized collections while building/drawing geometry. Raylib types such as `Vector2`, `Vector3`, `Camera3D`, `Rectangle`, `Model` and `RenderTexture2D` belong to the dependency.

## Main program and File I/O

```mermaid
flowchart TD
    Start[main initializes window, renderer cache and records] --> Input[Read keyboard and pointer, clamp frame time]
    Input --> Screen{Current screen}
    Screen -->|Title, missions, brief| Navigation[Update focus and transitions]
    Screen -->|Handbook| Lessons[Handbook update with isolated pass demo]
    Screen -->|Records or reset| RecordsScreen[Read state or validate confirmed reset]
    Screen -->|Ride| Ride[RidePresentation advances countdown or ride]
    Ride --> Gate{Active time}
    Gate -->|Pause or countdown| Draw[Draw selected screen]
    Gate -->|Ride or rescue| Tick[Simulation updates fixed ticks]
    Tick --> Result{New terminal result}
    Result -->|Yes| Save[Compute result and save updates once]
    Result -->|No| Draw
    Save --> Draw
    Navigation --> Draw
    Lessons --> Draw
    RecordsScreen --> Draw
    Draw --> Test{Exit or window closed}
    Test -->|No| Input
    Test -->|Yes| Clean[Unload canvas and campus cache, close window]
```

`Records::load` reads the relative save path `bike-rush-algebra-v07.txt`. `Records::save` writes a sibling `.tmp` file, checks stream close, then calls `std::filesystem::rename` and returns success/failure. `main` uses a copied `Records` value when confirming reset and only installs the cleared copy after a successful save. When `--traffic-log PATH` is supplied, `TrafficTrace::update` writes text CSV through an `std::ofstream`. Headless regression files use the OS temporary directory. [Record implementation](../../src/Records.cpp), [application flow](../../src/main.cpp), [fixture](../../tests/simulation_test.cpp)

## Member function declarations

The class and struct declarations below reproduce the frozen headers so that access labels, default arguments and const qualifiers can be checked directly.

### `Simulation` · [Simulation.h](../../include/Simulation.h)

```cpp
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
```

### `Renderer` · [Renderer.h](../../include/Renderer.h)

```cpp
class Renderer {
public:
    bool trafficVisible(const Simulation& s, const Rider& rider, float perspective = 0.4f) const;
    // Bracket the shared GPU cache between InitWindow and CloseWindow.
    void prepareCampus() const;
    void releaseCampus() const;
    Camera3D comparisonCamera(float cameraX, float elevation, float perspective = 0.4f) const;
    Camera3D reviewRideCamera(const Simulation& s, float elevation, JunctionZoom zoom,
                              bool rushZoom, float* heightChange = nullptr) const;
    void drawPlayerPreview(const Rider& rider, bool mounted) const;
    void drawMochi(Rectangle box,MochiPose pose,float time,WorldPreview preview = {}) const;
    void drawStory(RideMode mode, Rectangle box, float time) const;
    void drawGuideActor(Rectangle box, Personality type, Vehicle vehicle, float time, bool portrait = false) const;
    void drawPostcardPhoto(RideMode mode, Rectangle box) const;
    void drawUnlockCrowd(float time) const;
    void drawCanteenReview(Camera3D camera, bool rounder, bool baseline = false) const;
    void drawTitleLandmark(TitleLandmark landmark) const;
    void drawTeachingReview(Camera3D camera,bool courtyard) const;
    void drawCyclistReview(Camera3D camera,const Rider& rider,bool player,WorldPreview preview) const;
    void drawMenuCampus(float time, bool title) const;
    void drawDestination(RideMode mode, Rectangle box, bool locked = false) const;
    // Draw the world from the live or supplied camera. A negative arrival value is normal riding.
    void draw3D(const Simulation& s, float cameraX, float time, float perspective = 0.4f,
                const CollisionAnimation& collision = {}, float arrival = -1,
                const Camera3D* comparison = nullptr, bool showRiders = true,
                WorldPreview preview = {}) const;
    void draw2D(const Simulation& s, float cameraX, float time, const CollisionAnimation& collision = {}) const;
    void drawTrafficCalls(const Simulation& simulation, float perspective, bool projected,
                          const Camera3D* comparison = nullptr) const;
    void drawHud(const Simulation& s, const CollisionAnimation& collision = {},
                 RecordUpdate records = {}, bool saveFailed = false, float arrival = 3,
                 float resultTime = 0, bool showResults = true, int selected = 0,
                 bool offerUnlock = false) const;
};
```

### `Handbook` · [Handbook.h](../../include/Handbook.h)

```cpp
class Handbook {
public:
    static constexpr int pageCount = 8;
    void open();
    // Return true after the player chooses to leave the handbook.
    bool update(float dt);
    void draw() const;

private:
    enum Page { Controls, Pause, Clock, Hearts, Riders, Traffic, Passes, Junction };
    void select(Page next);
    void resetExample();
    void drawControls() const;
    void drawExample() const;

    Page page_ = Controls;
    int focus_ = 2;
    int example_ = 0;
    float time_ = 0;
    Simulation passDemo_;
};
```

### `Records` · [Records.h](../../include/Records.h)

```cpp
struct Records {
    std::array<float, 4> missionSeconds{};
    std::array<int, 4> missionScores{};
    std::array<char, 4> missionGrades{{'-', '-', '-', '-'}};
    float endlessMetres = 0;
    float endlessSeconds = 0;

    bool lunchUnlocked() const { return missionSeconds[0] > 0; }
    RecordUpdate update(RideMode mode, bool arrived, float seconds, float metres,
                        int finalScore = 0, char grade = '-');
    void clearPlayableMissions();
    bool save(const std::string& path) const;
    static Records load(const std::string& path);
};
```

### `RideClock` · [RideClock.h](../../include/RideClock.h)

```cpp
struct RideClock {
    float countdown = 3;
    bool paused = false;

    // Return the active part of this frame after taking time from the countdown. Pause takes none.
    float advance(float frameTime) {
        if (paused) return 0;
        const float dt = std::clamp(frameTime, 0.0f, 0.25f);
        const float waiting = std::min(countdown, dt);
        countdown -= waiting;
        return dt - waiting;
    }
};
```

Other function declarations used by the flow above are `void Rider::roll(float metres)`, `void Rider::setTravel(float metres)`, `int MissionResult::total() const`, `char MissionResult::grade(int remainingHearts, RideMode mode = RideMode::Class) const`, and `void CollisionAnimation::update(const CollisionEvent& next, float dt)`, `float CollisionAnimation::reaction() const`, `bool CollisionAnimation::finished() const`. Local `RidePresentation` exposes `bool lookingAtPostcard() const`, `bool unlocking() const`, `bool showsResults(const Simulation& s) const` and `void advance(Simulation& simulation, Records& records, Input input, float dt)`. `TrafficTrace::update` takes `std::ofstream&`, `const Simulation&`, `const Renderer&` and a `float perspective`. The public presentation free functions are declared verbatim in [Presentation.h](../../include/Presentation.h).
