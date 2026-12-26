# Algorithms and technical solutions

All excerpts are from `a313b0bd8e8e217b6fa98360f9d2f5abc8b96f20`. Ellipses in the surrounding explanations describe omitted steps. The course concepts, tradeoffs and evidence are listed for each algorithm.

## 1. Forward movement

The bicycle advances automatically. A tick saves the previous speed, chooses a new speed, then multiplies their average by elapsed time to estimate distance traveled. `advance` updates `z` and calls `Rider::roll`; wheel and crank angles use distance divided by wheel radius, with a 0.36 crank ratio. C++ concepts include functions, passing `Rider&`, local variables, units and floating-point arithmetic. This keeps speed changes smooth and allows wheels to stop while the rider is stationary. The model treats world units as metres and omits individual gear changes and pedaling physics. [Simulation.cpp · `step`, `advance`, `Rider::roll`](../../src/Simulation.cpp)

```cpp
updatePace(dt,input,continuous);
advance(player, (previousSpeed + player.speed) * 0.5f * dt);
```

## 2. Acceleration, ordinary braking and emergency braking

The control priority is emergency brake, ordinary brake, acceleration, then cruise if applicable. Throttle adds 1.8 m/s² up to 10 m/s (36 km/h). Ordinary brake applies 3 m/s² down to zero. On the first emergency tick the starting speed determines a deceleration that reaches zero after approximately 0.4 s. Releasing Space allows the bicycle to recover to 24 km/h at a bounded rate. Constants, conditional branches, `std::min`, `std::max` and `std::clamp` express these rules. Recomputing emergency deceleration every tick would reduce it as speed fell; the held-key state preserves it. Stopping does not pause normal route time. [Simulation.cpp · `updatePace`](../../src/Simulation.cpp), [emergency tests](../../tests/simulation_test.cpp)

```cpp
if (!emergencyHeld_) emergencyDeceleration_ = previousSpeed / stopSeconds;
player.speed = std::max(0.0f, previousSpeed - emergencyDeceleration_ * dt);
if (player.speed < 0.001f) player.speed = 0;
```

## 3. Steering

The ride updates a sideways target from held input and limits it to ±2.73 m. Position, lean and the camera approach the target at different rates, so releasing input settles at the chosen lateral position. Screen-right maps to world negative X because the camera looks along positive Z. Impacts and bumps can add a temporary offset. C++ concepts include signed input, bounds and interpolation. A separate target avoids abruptly jumping the actual position, while legacy modes retain lane-target logic. A single continuous corridor bounds lateral movement. [Simulation.cpp · `updateSteering`](../../src/Simulation.cpp)

```cpp
const float dx = std::clamp(steeringTarget_ + offset,-steeringLimit,steeringLimit) - player.x;
player.x += dx * (1 - std::exp(-12 * dt));
```

## 4. Fixed-step simulation

`RideClock` takes countdown time first and returns the active fraction of a frame. Every `Simulation::update` adds at most 0.25 s, runs whole 1/120 s ticks, and retains the fractional remainder for the next frame. During a fatal Lunch rescue, the loop advances only traffic and the rescue clock. Normal route time comes from integer ticks divided by 120; pause supplies no active time. C++ concepts include a `while` loop, a `double` accumulator, integer ticks and value-passed `Input`. It makes 30/60 Hz and ordinary hitch comparisons meaningful, although long stalls lose excess simulation time and input sampled once can be reused over several ticks. [RideClock.h · `advance`](../../include/RideClock.h), [Simulation.cpp · `update`](../../src/Simulation.cpp), [tick comparisons](../evidence/final-corrective/logs/tick-comparisons.log)

```cpp
pendingTime_ += std::clamp(frameTime, 0.0f, maxFrameTime);
float advanced = 0;
while (pendingTime_ >= stepTime && (result_ == RouteResult::Riding || rescuing())) {
```

## 5. Traffic generation

Algebra fills an authored sequence using seeded, small lateral orientation and spacing variations. Lunch activates fixed road entries as the player approaches, then runs a delivery turn-in and three junction routines in separate slots. Traffic IDs stay stable through an actor's lifetime. Other simulation modes use representative groups or the legacy preview. Arrays, range loops, structs, a seeded `std::mt19937` and `static_assert` fit the course concepts. Approach activation and delayed retirement address visible popping. Two native route traces observed zero visible removals. This does not establish the same across every possible path or seed. [Simulation.cpp · `startAlgebraTraffic`, `updateLunchTraffic`, `prepareTrafficSlot`](../../src/Simulation.cpp), [native comparison](../evidence/final-corrective/logs/native-regression.log)

```cpp
if (rider.id || entry.z - player.z > lunchTrafficLead || entry.z < player.z - 5) continue;
rider = Rider{entry.x, entry.z, entry.speed};
rider.id = nextRiderId_++;
rider.spawnZ = entry.z;
```

## 6. Traffic personalities

`Personality` tags set the movement branch for each `Rider`. Leisure holds a low pace with a small sway, Distracted drifts, and Social finds compatible partners and adjusts pace and spacing. Late, Racer and Delivery have different passing thresholds. Pedestrian and WalkGroup use crossing movement. Controller can signal/hold traffic in applicable scenes. Motor vehicles combine a `Vehicle` tag with crossing or turning paths. Enums, conditions and shared structs avoid a subtype tree. Staged formations and pace smoothing make behaviors recognizable at the camera distance. Behaviors are authored rules instead of general route planning. [Simulation.cpp · `updateTraffic`, `scanTraffic`, `updateRoadRider`](../../src/Simulation.cpp), [rider evidence](../evidence/final-corrective/after/handbook-riders.mp4)

```cpp
if (rider.personality == Personality::Leisure && rider.vehicle == Vehicle::None)
    targetX += .12f * std::sin(rider.age * 1.1f + rider.variant);
```

## 7. Overtaking and lane selection

`updateTraffic` takes a snapshot of nearby riders after junction placement. An eligible delivery, racer or late cyclist looks for a slower leader, including the player, chooses the center or neighboring lane and tests its clearance. A pass stores a stable ID or player flag and leaves enough separation before returning home. Arrays, const references, structured bindings, lambdas and short-lived pointers support the logic. Copying the snapshot removes decision bias from each neighbor's position changing partway through the tick. Thresholds and short-range checks cannot anticipate every possible interaction. [Simulation.cpp · `scanTraffic`, `passingLaneClear`, `updateRoadRider`](../../src/Simulation.cpp), [passing checks](../../tests/simulation_test.cpp)

```cpp
const float lane = std::abs(rider.homeX) < 1.f ? rider.direction * laneWidth : 0.f;
if (passingLaneClear(rider, slot, snapshot, lane, false)) {
    rider.passTarget = leader;
    rider.passLane = lane;
}
```

## 8. Collision detection

World `x` and `z` distances determine approximate rectangular overlap for riders and pedestrians. For a turning or crossing motor vehicle, relative position is projected onto the vehicle's heading, then tested against its length and width plus player clearance. `touched` also disqualifies a potential scoring pass. C++ concepts include booleans, absolute values, functions and simple trigonometry. Rotating the motor bounds stops long vehicles from using bicycle-sized distances. These are approximate ground-plane hitboxes sampled per tick, with no full 3D physical solver. [Simulation.cpp · `checkTrafficContact`](../../src/Simulation.cpp), [vehicle dimensions](../../include/Simulation.h)

```cpp
const float along = dx * sine + dz * cosine;
const float across = dx * cosine - dz * sine;
overlap = std::abs(along) < vehicleLength(rider.vehicle) / 2 + .29f &&
          std::abs(across) < vehicleWidth / 2 + .32f;
```

## 9. Hearts, damage and rescue

Ordinary damage requires a new overlap and expired 1.1 s protection. A counted hit costs one heart and leaves ordinary speed at 68%, while the third hit ends the ride. A recoverable Algebra motor hit leaves 45% speed and uses a stronger recoil/recovery. A Lunch motor hit is fatal even during protection. Its rescue runs for five seconds with simulation traffic continuing. C++ concepts include enum-valued impact types, timer conditions, and a snapshot used by `CollisionAnimation` once per serial. Remembering contact avoids repeatedly counting the same continuous overlap. Reactions and invulnerability are arcade rules. [Simulation.cpp · `checkTrafficContact`, `update`](../../src/Simulation.cpp), [Renderer.cpp · `CollisionAnimation::update`](../../src/Renderer.cpp)

```cpp
if (overlap && (fatalMotor || (!rider.overlapping && protection_ == 0))) {
    ++collisions_;
```

## 10. Traffic signals

Algebra uses a 13 s distance-offset signal cycle and a 2.5 s amber. A Lunch junction starts its 12 s cycle at a defined approach distance: red until 6.8 s, green until 10.5 s, then amber. Red/amber count to the next green and green counts to amber. The final junction rotates authored waves and shares time with the vehicle and pedestrian placement functions. Enums, clock arithmetic and `std::fmod` express the phases. Aligning the warning with the actors prevents misleading cues, while real gaps can still occur inside a phase. Riding through a light alone is not a penalty. [Simulation.cpp · `signalReading`, `updateAlgebraJunction`, `updateLunchTraffic`](../../src/Simulation.cpp)

```cpp
if (phase < lunchGreen) return {Signal::Stop, lunchGreen - phase};
if (phase < lunchAmber) return {Signal::Go, lunchAmber - phase};
return {Signal::Prepare, lunchCycle - phase + lunchGreen};
```

## 11. Bell interactions

A new E press with a recovered two-second cooldown can request a sidestep for an eligible walker or slower same-direction leisure rider ahead, within 9 m and a narrow lateral corridor. `safeBellStep` checks positions now and 0.28 s ahead and the plan is rechecked while yielding. C++ concepts are edge detection, iterating actor arrays, lambdas and `std::none_of`. This guards against moving a rider into another path. Bell graphics are silent, there is no score or immunity attached, and motor vehicles and assertive delivery riders do not yield to it. [Simulation.cpp · `updatePlayerEffects`, `safeBellStep`, `updateTrafficCall`](../../src/Simulation.cpp)

```cpp
const bool ring = input.bell && !bellHeld_ && bellRemaining_ <= .0001f;
bellHeld_ = input.bell;
if (!ring) return;
bellRemaining_ = playerBellSeconds;
```

## 12. Speed bumps

Lunch has bumps at 156 and 190 m. Detecting passage between the old and new `z` positions avoids missing a narrow marker. Above 5 m/s (18 km/h), a smoothstep function shapes progressively stronger effects. The bump can reduce speed by up to 35% and feeds timed lift, lean and landing animation. C++ concepts include array iteration, conditions, scalar arithmetic and interpolation. It handles different crossing speeds without additional damage. The two positions and motion envelope are authored. [Simulation.cpp · `step`, `bumpLift`, `bumpLean`, `bumpPitch`, `bumpLanding`](../../src/Simulation.cpp), [Campus.h · `lunchBumps`](../../include/Campus.h)

```cpp
bumpSeverity_ = excess * excess * (3.f - 2.f * excess);
bumpHeight_ = .065f + .63f * bumpSeverity_;
player.speed *= 1 - .35f * bumpSeverity_;
```

## 13. Mission progression

At each active tick the route checks collision, deadline and destination in that order. This makes the order deterministic at a boundary. `RidePresentation` displays the dismount and postcard, then results and the first Lunch reveal. Its `recorded` flag resolves an outcome once. C++ concepts include enum states, priority branches, `switch` and a guard. The timer freezes for the final presentation. A failure at the deadline takes precedence over arrival on the same tick, and some short collision recovery frames stop movement/time before the normal tick body runs. [Simulation.cpp · `step`](../../src/Simulation.cpp), [main.cpp · `RidePresentation::advance`, main](../../src/main.cpp)

```cpp
if (impact_.kind == ImpactKind::MotorVehicle || collisions_ >= 3) result_ = RouteResult::Collision;
else if (mode_ != RideMode::Endless && remaining() <= 0) result_ = RouteResult::Timeout;
else if (mode_ != RideMode::Endless && player.z >= definition().metres) result_ = RouteResult::Arrived;
```

## 14. Scoring and combo

A scoring pass starts behind a suitable rider, measures lateral separation while alongside, and awards one clean pass when clearing the actor. Clean/close passes are 100/160, the tracked clean crossing is 280, and five seconds of sustained high speed is 90 without a multiplier. On a counted impact the combo resets. On success difficulty-independent bonuses include 1,000 completion, 20 points per remaining second rounded down and 600/300 for three/two hearts. C++ concepts include loops, flags, `std::clamp`, integer division and grouped result values. Using remaining ticks for the time bonus avoids fractional boundary errors. The code tracks one crossing award and only qualifying actor types for passes. [Simulation.cpp · `award`, `updateScore`, `missionResult`](../../src/Simulation.cpp)

```cpp
if (combo) ++score_.combo;
const int multiplier = std::clamp(score_.combo, 1, 5);
score_.lastAward = points * (combo ? multiplier : 1);
score_.points += score_.lastAward;
```

## 15. Rank calculation

`MissionResult::grade` returns F when completion contributes zero. Otherwise S requires three hearts and 9,500 (Algebra) or 6,800 (Lunch) points, A needs at least two hearts and 6,800 or 4,200, and B requires 3,500 or 2,600. Other arrivals earn C. Thresholds, conditionals and a value-returning `const` member function make the rank directly testable. Conflating rank with best time would lose the high score's grade. This rank scheme is an authored rubric for the two playable routes. [Simulation.cpp · `MissionResult::grade`](../../src/Simulation.cpp), [Records.cpp · `update`](../../src/Records.cpp)

```cpp
if (remainingHearts == 3 && total() >= (lunch ? 6800 : 9500)) return 'S';
if (remainingHearts >= 2 && total() >= (lunch ? 4200 : 6800)) return 'A';
return total() >= (lunch ? 2600 : 3500) ? 'B' : 'C';
```

## 16. Mission unlocking

The single unlock test reads the first Algebra best-time slot. The selection gate checks it, and `RidePresentation` compares its value before and after updating a result to determine whether to show the reveal. `Records::load` retains a positive Version 1 best time. Arrays, const queries and state transitions avoid duplicated unlock flags across launches. Within a session, an earned unlock can remain in memory when a disk write fails. [Records.h · `lunchUnlocked`](../../include/Records.h), [main.cpp · `updateMissionSelection`, `RidePresentation::advance`](../../src/main.cpp)

```cpp
bool lunchUnlocked() const { return missionSeconds[0] > 0; }
```

## 17. Record loading and saving

`Records::load` checks the magic string and version, finite nonnegative parsed values, valid score/grade pairings and absence of extra tokens. Version 1 reads times and endless stats, leaving score fields empty. Version 2 adds four score/grade pairs. `save` finishes and checks a sibling `.tmp` file before replacing the save. `update` changes best time and high score/grade independently and accepts timed updates only after arrival. C++ concepts are stream I/O, arrays, filesystem functions and error codes. A bad read defaults to an empty profile. Simultaneous writers are outside the single-session design, and Windows replacement behavior still needs a run. [Records.cpp · `load`, `update`, `save`](../../src/Records.cpp)

```cpp
output.close();
if (!output) return false;
std::error_code error;
std::filesystem::rename(temporary, path, error);
if (!error) return true;
```

## 18. Record reset

The reset screen requires a deliberate confirmation. The app makes a copy, clears only the two playable time, score and rank slots, and installs the copy after a successful save. Cancel never calls the reset writer. This uses value copying, indexed array writes, return-value checking and a small screen state machine. Delaying installation on failure preserves the session's original records. The operation is immediate after successful confirmation. Legacy slots are retained. [main.cpp · reset confirmation branch](../../src/main.cpp), [Records.cpp · `clearPlayableMissions`](../../src/Records.cpp)

```cpp
Records cleared=records;
cleared.clearPlayableMissions();
resetFailed=!cleared.save(recordPath);
if (!resetFailed) records=cleared;
```

## 19. Procedural rendering

`worldBlock` maps distance-derived local block numbers to authored campus IDs. Rendering draws surfaces, characters, signage and shadows from geometric dimensions, repeated primitives and reused models/textures. At the end, the HUD adds UI in logical 1280×720 coordinates. F1 uses the alternative projected world with depth-based scaling. Raylib calls, arrays, vector projection, trigonometry, transformations and resource lifetime are relevant. Caches avoid rebuilding every piece of scenery each frame. Shading and models remain stylized and dense Lunch views can exceed the frame budget. [Campus.h · `worldBlock`](../../include/Campus.h), [Renderer.cpp · `prepareCampus`, `draw3D`, `drawRideScenery`](../../src/Renderer.cpp), [RendererProjected.cpp · `draw2D`](../../src/RendererProjected.cpp)

```cpp
const int current = static_cast<int>(std::floor(s.player.z / 24));
const float finish = s.definition().metres - s.player.z;
drawRideScenery(s, time, comparison != nullptr, current, finish, projection);
```

## 20. Camera motion

Simulation camera X follows the rider at a slower rate than the body. The renderer uses the approximately 60° ride perspective, preserves subject scale across lens choices, raises the view up to 2 m near junctions and reduces FOV slightly while charging. Near Teaching Six the target shifts toward the entrance; arrival and rescue use dedicated scene cameras. C++ concepts include `Camera3D`, vector coordinates, trigonometry and eased interpolation. Combining zoom and pullback required predictable transitions so crossings stayed visible. This is an authored viewpoint rather than a freely navigable camera. [Simulation.cpp · `updateSteering`](../../src/Simulation.cpp), [Renderer.cpp · `streetCamera`, `trackRide`, `activeRideCamera`, `rideSceneCamera`](../../src/Renderer.cpp)

```cpp
const float lift=2*proximity;
if (heightChange) *heightChange=lift;
const float pullback=lift/(camera.position.y-camera.target.y);
```

## 21. Character animation

Distance drives distinct wheel and crank phases. Each pedal is evaluated in local coordinates with a half-turn offset between the feet. Both gameplay renderers share `pedalPosition`. The corrective pass made the top of the pedal stroke move forward and decoupled the seated body from crank frequency with a slower sway. Lean, braking, bumps, impact and the dismount contribute other poses. `Rider::roll`, shared inline helpers, sin/cos and composition of local transforms illustrate C++. Separating travel from body sway reduced a measured head-position oscillation. Exact ground contact and deformable dynamics are outside the procedural pose model. [RenderDrawing.h · `pedalPosition`](../../src/RenderDrawing.h), [Renderer.cpp · `cyclistFoot`, `drawRidePlayer`](../../src/Renderer.cpp), [comparison](../evidence/final-corrective/after/pedaling-comparison.jpg)

```cpp
return {side * pedalHalfWidth, crankCenterHeight - crankRadius * std::sin(angle),
        crankCenterZ + crankRadius * std::cos(angle)};
```
