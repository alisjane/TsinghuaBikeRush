# Milestone 5.2 acceptance register

`NATIVE VERIFIED` refers to an observed standalone or isolated native scene. `TEST PASS` refers to a deterministic test. Subjective geometry, camera and physical play gates remain open for owner review. [Evidence index](README.md)

## Source and interface

| ID | Status | Source and evidence |
| --- | --- | --- |
| PRE-01 | TEST PASS | Clean `corrective/two-mission` started at the handoff SHA and matched the live remote ref. Captures used isolated saves. [Preflight](../../../build/m5.2-evidence/preflight/) |
| UI-00a | NATIVE VERIFIED | `ArcadeUi.h` shares the release state, expansion, focus ring and compressed cream inset. `main.cpp::choose` and `Handbook::update` use key edges and fixed hit regions. Native title hold, drag-out, locked selection and keyboard navigation captured. [Menus](../../../build/m5.2-evidence/final/menus-verified/) |
| UI-00b | NATIVE VERIFIED | `arcadeBody` uses 22 logical pixels; headings use Raylib display text. `beginArcadeCanvas` and `endArcadeCanvas` preserve letterboxing. [Menus and small windows](../../../build/m5.2-evidence/final/menus-verified/) |
| UI-01 | NATIVE VERIFIED · NEEDS OWNER REVIEW | `main` calls `Renderer::drawTitleLandmark` on Title. Inspected the dome, portico, entry steps and complete aligned sundial in the native window. [Title](../../../build/m5.2-evidence/final/algebra-culling/title.jpg) |
| UI-02 | NATIVE VERIFIED | `drawCarousel` uses `drawDestination` for both dioramas. Attempting to activate locked Lunch stays on the carousel. The unlocked card opens its briefing. [Algebra and lock](../../../build/m5.2-evidence/final/algebra-culling/) · [Lunch](../../../build/m5.2-evidence/final/lunch-final/) |
| UI-03 | NATIVE VERIFIED | `drawBrief` and `Renderer::drawStory` preserve each vignette, destination, deadline, three hearts and the Normal or Hard contact rule. [Both journeys](README.md) |
| UI-04a | NATIVE VERIFIED | `Handbook::update`, `select` and `draw` support all eight spreads, held E isolation, Q, Esc, page tabs, and independent rider and traffic arrows. [Handbook](../../../build/m5.2-evidence/final/menus-verified/) |
| UI-04b | NATIVE VERIFIED | `visitKeyboard`, `physicalKey` and `drawControls` display the seven bindings, synchronized modifiers and arrows, and the lever squeeze and speed drop. [Brake lever](../../../build/m5.2-evidence/final/menus-verified/21-brake-lever.jpg) |
| UI-04c | NATIVE VERIFIED | `drawExample` freezes the illustrated timer and road; `RideClock::advance` freezes the live ride. [Pause sequence](../../../build/m5.2-evidence/final/menus-verified/) |
| UI-04d | NATIVE VERIFIED | Clock illustration reads the 55/65 second route definitions and marks time compression. [Handbook and timeout](../../../build/m5.2-evidence/final/menus-verified/) |
| UI-04e | NATIVE VERIFIED | `drawExample` and `arcadeHeart` show first and third reactions and the separate Hard motor rule. [Handbook](../../../build/m5.2-evidence/final/menus-verified/) |
| UI-04f | NATIVE VERIFIED | `riderChoices`, `drawnHead`, `drawnRider` and `RiderArt.h` connect portraits, silhouettes and the six examples. [Roster](../../../build/m5.2-evidence/final/menus-verified/) |
| UI-04g | NATIVE VERIFIED | `drawnPerson` and `drawnMotor` distinguish the capped Controller, zebra walkers, red car and long shuttle. [All four examples](../../../build/m5.2-evidence/final/menus-verified/) |
| UI-04h | NATIVE VERIFIED | `resetExample` stages two approaches for `Simulation::updateScore`; the loop shows actual clean and close-pass awards and combo. [Scoring examples](../../../build/m5.2-evidence/final/menus-verified/) |
| UI-04i | NATIVE VERIFIED | Junction spread shows the overhead crossing, horizontal car path, pedestrian zebra and three phases. It illustrates a speed bump and describes selective bell yielding. [Junction spreads](../../../build/m5.2-evidence/final/menus-verified/) |
| UI-05 | NATIVE VERIFIED · TEST PASS | `drawRecords` animates high score and associated grade. `Records::update` handles independent time. Native reset cancellation, confirmation and relock exercised on an isolated save. [Records and reset](../../../build/m5.2-evidence/final/reset/) |
| UI-06 | NATIVE VERIFIED | `drawPause`, `choose`, `RideClock` cover frozen ride, new countdown on retry and active R ignored. [Pause and retry](../../../build/m5.2-evidence/final/menus-verified/) |
| UI-07a | NATIVE VERIFIED | `drawHud` renders the cream score and floating half arc. Needle uses `gaugeSpeed`; bars use `chargeIntensity`. [Mechanics](../../../build/m5.2-evidence/final/mechanics/) |
| UI-07b | NATIVE VERIFIED | `arcadeHeart`, `bellRings` and `localSignal` present collision fragments, actual bell recovery and the roadside timer. [Native journey](../../../build/m5.2-evidence/final/algebra-culling/) · [Mechanics](../../../build/m5.2-evidence/final/mechanics/) |
| UI-08 | NATIVE VERIFIED · TEST PASS | `drawCountdown` adds the diagonal ribbon. `RideClock::advance` gates movement until GO. [Standalone capture](../../../build/m5.2-evidence/final/menus-verified/) |
| UI-09 | NATIVE VERIFIED | `draw3D` provides each parking/walk transition. `RidePresentation::advance` and `drawPostcard` use the arrival, score and saved time. [Arrivals and postcards](README.md) |
| UI-10 | NATIVE VERIFIED · TEST PASS | `drawResult`, `resultDiamond` and `gradientRank` draw the single card and finite celebration. Actual scores and conditional record labels come from simulation and Records. `MissionResult::grade` thresholds are tested, and the native fixture renders S/A/B/C at validated totals. [Results](README.md) · [Rank fixtures](../../../build/m5.2-evidence/final/models/screens/validated-rank-fixtures.png) |
| UI-10-F | NATIVE VERIFIED · TEST PASS | `drawResult`, `drawImpactPose` and `crashScene` keep the three endings distinct. Hard car and shuttle use isolated native contact fixtures. [Ordinary failure](../../../build/m5.2-evidence/final/unattended/) · [Timeout](../../../build/m5.2-evidence/final/timeout-verified/) · [Motor rescue](../../../build/m5.2-evidence/final/scenes/) |
| UI-11 | NATIVE VERIFIED | `RidePresentation`, `drawUnlockCrowd` and `drawUnlock` use the actual first Algebra success, a staggered bottom-up swarm, and Continue to the selector. [Reveal](../../../build/m5.2-evidence/final/algebra-culling/) |

## Gameplay, motion and world

| ID | Status | Source and evidence |
| --- | --- | --- |
| G-01a | TEST PASS · NATIVE VERIFIED | `Campus.h`, `RideClock` and `Simulation::update` preserve the authored distances, limits, speed, Space priority, 120 Hz stepping and long-delta cap. [Tests and routes](README.md) |
| G-01b | TEST PASS · NATIVE VERIFIED | `Simulation::updateTraffic` and `step` govern overlaps, protection, Normal recovery and fatal Hard vehicle contact. `rescuePosition` and `crashScene` follow the actual staged contact. [Rescue fixtures](../../../build/m5.2-evidence/final/scenes/) |
| G-01c | TEST PASS · NATIVE VERIFIED | `updateScore`, `missionResult`, `MissionResult::grade` and `Records` preserve score math, unlock, migration and save behavior. `RidePresentation::recorded` prevents repeated writes after the finish. [CTest](../../../build/m5.2-evidence/final/simulation-ctest.log) |
| G-01d | TEST PASS · NATIVE VERIFIED | `Simulation::step` and `bumpLift`, `bumpLean`, `bumpPitch` exercise low and high speeds at 156 and 190 m. [Bump fixtures](../../../build/m5.2-evidence/final/scenes/) |
| G-02 | TEST PASS · NATIVE VERIFIED | `updateLunchTraffic`, `updateAlgebraJunction`, `roadSection` and `drawJunction` keep the side arms, four-way junction and off-road parking. Seed trials and actual journey traces sample traffic, including projected visibility. [Routes and traces](README.md) |
| G-03a | TEST PASS | `signalReading`, `signalPhase` and `lunchPhase` read from the same fixed clock used for traffic. `pedalAndSignalChecks` covers phase boundaries and unstarted and paused readings. |
| G-03b | NATIVE VERIFIED | `localSignal` projects beside the applicable crossing. Its ceil display counts to the next green or amber and is absent before special activation. [Mechanics](../../../build/m5.2-evidence/final/mechanics/) |
| G-04 | TEST PASS · NATIVE VERIFIED | `safeBellStep`, `updatePlayerEffects`, `updateTrafficCall` and `drawTrafficCalls` link selective yielding and cooldown to the silent ring and honk displays. [Mechanics](../../../build/m5.2-evidence/final/mechanics/) |
| G-05a | TEST PASS · NATIVE VERIFIED | `updateTraffic` targets both sides continuously and leans toward the new target. `riderFormationChecks` measures both directions. [Native role and route views](README.md) |
| G-05b | TEST PASS · NATIVE VERIFIED | `PassTarget` distinguishes player from NPC and absent targets. Lane clearance precedes commitment and return. `playerOvertakeChecks` reproduces the old failure and covers a blocked lane; the prior NPC fixture verifies the pass, horn and world-space dust. [Failing baseline](../../../build/m5.2-evidence/preflight/player-overtake-before.log) |
| G-05c | TEST PASS | `updateTraffic` uses paired pace, lateral rhythm and bounded spacing correction. The native roster illustrates the formation. Human clearance judgments remain open. |
| G-06 | NATIVE VERIFIED | `updatePlayerEffects`, `trackRide`, `draw3D` and `drawTrafficCalls` use actual charge and braking state. Bounded streaks and dust age with simulation. [Mechanics](../../../build/m5.2-evidence/final/mechanics/) |
| G-07 | TEST PASS · NATIVE VERIFIED | `drawImpactPose` and `impactStars` use the event snapshot and wrap-aware phase blending. Ordinary Algebra recoil briefly deflects the bicycle and settles back toward the existing steering target. [Normal and Hard impact fixtures](../../../build/m5.2-evidence/final/scenes/) |
| G-08 | TEST PASS · NATIVE VERIFIED | `Rider::roll` stores two independent phases. `mountedPedal`, `cyclistFoot`, `commuter` and `sprite` share the crank endpoints. `pedalAndSignalChecks` covers multiple wraps, stops and restarts. [Model views](../../../build/m5.2-evidence/final/models/) |
| W-01a | NATIVE VERIFIED · NEEDS OWNER REVIEW | `mascot`, `mochiPebble` and `RiderArt.h` provide the wide bun, lavender dots, compact limbs and small Controller cap. [Model angles](../../../build/m5.2-evidence/final/models/) |
| W-01b | NATIVE VERIFIED · NEEDS OWNER REVIEW | `commuter`, `sprite`, `drawnRider` and `crossingVehicle` distinguish baskets, scooter deck, helmet, cargo, cars and shuttles. [Model and gameplay comparison](README.md) |
| W-02 | NATIVE VERIFIED · NEEDS OWNER REVIEW | `plantedFrontage`, `canteenDistrict` and `roadSection` keep the district and denser rear frontage outside the collision corridor. Surrounding footprints are stylized. [District](../../../build/m5.2-evidence/final/models/) |
| W-03 | NATIVE VERIFIED · NEEDS OWNER REVIEW | `compileCanteenShell`, `lunchCanteen` and `canteenSign` share the curved geometry across the world and destination previews. [Reference pairing](README.md) |
| W-04 | NEEDS OWNER REVIEW | `teachingSix` models the supported wings, gallery, pines and sunken plaza. The exact game-facing elevation is provisional. [Approach, plan and missing view](README.md) |
| W-05a | NATIVE VERIFIED · NEEDS OWNER REVIEW | `streetCamera` and `trackRide` compare nominal elevations and combined zoom at fixed scale. Production retains 60°. [Camera captures and measurements](../../../build/m5.2-evidence/final/models/) |
| W-05b | NATIVE VERIFIED · NEEDS OWNER REVIEW | `compileCanopy`, `avenueTree` and `contactShadow` use overlapping crowns and aligned cast/contact patches. Long physical review remains open. [Full routes and benchmark](README.md) |

## Build, performance and handoff

| ID | Status | Evidence |
| --- | --- | --- |
| E-01 | TEST PASS · NATIVE VERIFIED | Intel macOS Release, graphical Debug and graphics-free Debug build and CTest logs. [Builds, IDs and commands](README.md) |
| E-02 | NATIVE VERIFIED · OPEN | Standalone scripted key and pointer input, both journeys and persistence. Physical human play, timing under real input and focus behavior across OS interruption remain open. |
| E-03 | TEST PASS · OPEN | Thirty default/seed cases per route completed in at most two attentive test policies. Three unattended policies failed all 30 per route. Human attempts remain open. [Trial CSV](../../../build/m5.2-evidence/final/seed-results.csv) |
| E-04 | MEASURED · OPEN | Ordinary scenes met both targets. Algebra congestion p95 was 20.75 and 21.92 ms. Lunch congestion improved, with p95 of 31.94 and 18.48 ms across the two final runs. Congested frame pacing still misses the target in repeat testing. [Timing summary](README.md) |
| E-05 | NATIVE VERIFIED · OPEN | Intel macOS x86_64 only. Windows x64 and Apple Silicon are unverified. |
| E-06 | TEST PASS | Game uses C++17 classes, corresponding sources, standard-library File I/O and procedural art. Apple Release uses linker dead stripping; Raylib is pinned and static. [Design and responsibilities](../../academic/ACADEMIC_STATUS.md) |
| E-07 | REVIEWED | Callers, tests and save compatibility are recorded for retained route and preview paths. [Code audit](STORAGE_AND_CODE_AUDIT.md) |
| E-08 | PREVIEW ONLY | Local archive and removable candidates are measured separately from the executable. [Storage preview](STORAGE_AND_CODE_AUDIT.md) |
| E-09 | IMPLEMENTED · OPEN | Manual, requirements, classes, algorithms, tests and native screen recording are available. Actual teammate roles and individual defenses still require team confirmation. [Academic materials](../../academic/ACADEMIC_STATUS.md) |
| E-10 | REVIEWED · NEEDS OWNER REVIEW | Standalone and isolated native scenes were inspected against the approved references, and the sundial framing and result spacing were corrected. Final visual rating, physical play and provisional choices remain for the owner. |
