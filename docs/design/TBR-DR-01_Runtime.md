# TBR-DR-01 Revision 2.0 runtime register

Design authority is the unmodified [approved reference](TBR-DR-01_Final/DESIGN_REFERENCE.md). Earlier design and verification documents describe the baseline. The implementation is under review in the working tree on `corrective/two-mission`, based on `823f1ee431093cb2b707d416d6dd3042c13c9b2e`.

## Revision log

- **Audit.** Read the final handoff and its three companion documents, inspected all six approved images, and compared the source with pinned-era captures. The old selector used two equal cards. The guide omitted several actors. Failure treatment was shared, the canteen facade was shallow, road shade was sparse, and delivery effects and traffic lettering were gated to Lunch.
- **Interface.** Added a live title composition, fixed diorama carousel and separate briefings, common layered controls, complete six-page guide, compact pause, horizontal records, and four result compositions. Renderer previews use procedural geometry and cached textures.
- **Campus.** Rebuilt Zijing's rounded wings around a joint roof and curved glazed entrance. Retained its sign, the existing route and arrival walk. Cached shared avenue foliage. Removed artificial location labels and retained meaningful building letters and shuttle livery. The photographed pale facade bands and central sign informed the compressed model. [Tsinghua Dining Services exterior](https://www.tsinghua.edu.cn/__local/E/F2/39/31CF8CF6D736EEE08D7FC4D85F9_B14674D7_23CC0.png)
- **Effects.** Shared delivery passing cues and world-space dust. Added source-classified silent comic effects and hit-pose recovery in both missions. Preserved Lunch's motor-vehicle rescue and bumps. The ambulance now rolls a shorter distance after pickup so it stays in the result frame.
- **Tuning decision.** The existing Algebra delivery rider previously initialized near 79 m and passed outside the gameplay view in the tested policies. It now initializes at 10.6 m behind the existing 13 m Leisure rider. A centered Algebra delivery rider checks the other adjacent lane when its preferred passing lane is occupied. There is no new traffic slot. This changes early traffic spacing and can change replay times or scores.

## Runtime results

Platform is Intel macOS 14.8.9 on Intel UHD Graphics 617. Logical window was 1280×720 with a 2560×1440 framebuffer. The work is local on `corrective/two-mission` at the pinned base plus working-tree changes. Replay and menu captures use the opt-in `visual_review` executable built with the production simulation and renderer. The shipping `build/macos-v07-release/TsinghuaBikeRush` also opened successfully. [Capture manifest](../../artifacts/visual-review/final/MANIFEST.md) · [Binary hashes](../../artifacts/visual-review/final/tests/binary-sha256.txt)

- Debug graphics, Release graphics and graphics-free CTest each passed 1/1. The configurations used `cmake --preset macos`, `cmake -S . -B build/macos-v07-release -DCMAKE_BUILD_TYPE=Release -DBUILD_VISUAL_REVIEW=ON`, and `cmake --preset simulation`. The logs include the corresponding builds and tests. [Debug](../../artifacts/visual-review/final/tests/debug-ctest.log) · [Release](../../artifacts/visual-review/final/tests/release-ctest.log) · [Graphics-free](../../artifacts/visual-review/final/tests/simulation-ctest.log)
- The replay ran fixed-input cruise, fixed-input throttle, throttle with an initial lane change, a short-horizon follower and an attentive longer-horizon follower in each mission. Continuous route clips use the last strategy. Scripted pause, retry, menu, disabled selection and reset were exercised in the real window loop. The source-linked call tests cover both missions and all bicycle personalities. [Replay log](../../artifacts/visual-review/final/tests/final-rides.log) · [Fresh-menu log](../../artifacts/visual-review/final/tests/final-locked.log) · [Record-menu log](../../artifacts/visual-review/final/tests/final-unlocked.log)
- Rescue footage uses real authored vehicle contacts after positioning the rider at the junction. Other staged sequences drive the simulation through real contacts, timeouts or bump triggers. The raw numbered screenshots are in the local `build/tbr-v2-final/` review folders. The shorter clips and representative screenshots are stored with the manifest. [Scenario log](../../artifacts/visual-review/final/tests/final-scenes.log)
- Windows x64, Apple Silicon, physical-input playtesting and independent visual sign-off remain open. The historical 2.5D comparison view uses simplified scenery and actor geometry. The main reference checks use the selected 3D renderer. Raw campus photography stays outside the game.

## Replay outcomes and frame times

| Mission | Strategy | Time | Hearts lost | Rank |
| --- | --- | ---: | ---: | --- |
| Algebra | Short-horizon follower | 40.09 s | 1 | A |
| Algebra | Attentive follower, full route capture | 42.50 s | 1 | A |
| Algebra | Supplemental clean ride | 43.78 s | 0 | A |
| Lunch | Short-horizon follower | 54.30 s | 0 | S |
| Lunch | Attentive follower, full route capture | 54.43 s | 0 | S |

All three fixed-input strategies failed in both missions. The final extra trace found 14 Algebra and 18 Lunch traffic removals with zero visible former poses at the check. Position and visibility use the production culling method. [Replay log](../../artifacts/visual-review/final/tests/final-rides.log) · [Supplemental run](../../artifacts/visual-review/final/tests/final-extras.log)

| Region | Release median | Release p95 | Samples |
| --- | ---: | ---: | ---: |
| Algebra ordinary | 15.87 ms | 48.99 ms | 100 |
| Algebra congested | 7.51 ms | 38.03 ms | 100 |
| Lunch ordinary | 11.07 ms | 55.48 ms | 100 |
| Lunch congested | 13.61 ms | 38.25 ms | 100 |

Measured uncapped through the 3D renderer, HUD and buffer swap at 1280×720 logical / 2560×1440 framebuffer. PNG encoding and readbacks sit outside the measurement intervals. The median target of 16.7 ms passed in all four groups, while p95 missed 20 ms in all four. Earlier pinned-era Lunch samples were 13.45/56.78 ms on the Avenue and 16.05/25.98 ms at the final junction. The revised Lunch medians improved and the congested tail worsened in these samples. This comparison is between separate replay runs and does not isolate the cause of the tail. [Final metrics](../../artifacts/visual-review/final/tests/final-rides.log) · [Baseline metrics](../../artifacts/visual-review/final/tests/baseline-render.log)

A capture-free diagnostic repeated the timing with 20 warm-up frames per location. Algebra met both targets at 12.17/19.69 ms ordinary and 8.30/17.09 ms congested. Lunch measured 10.09/21.06 ms ordinary and 17.14/26.74 ms congested. Lunch's congested p95 was 19.54 ms through command submission and 26.74 ms through presentation. Presentation adds to the tail, and congestion also raises submission time. [Capture-free timing breakdown](../../artifacts/visual-review/final/tests/final-timing-breakdown.log)

## Acceptance register

**Runtime** entries cite observed screenshots, sequences or execution. **Automated** entries cover nonvisual behavior. **Partial** and **Fail** identify open checks. Requirement wording remains in the [untouched checklist](TBR-DR-01_Final/ACCEPTANCE_CHECKLIST.md). Evidence names refer to the [manifest](../../artifacts/visual-review/final/MANIFEST.md).

| ID | Status | Source and evidence |
| --- | --- | --- |
| ID-01 | PASS — runtime verified | Native title, both route films, and no audio initialization. [Title](../../src/main.cpp#L68). |
| ID-02 | PASS — runtime verified | Title, locked/unlocked, briefings, pause, guide, results and records show shared colors. [Controls](../../include/ArcadeUi.h#L9). |
| ID-03 | PASS — runtime verified | Current screen captures use the original Raylib angular type. [Layered wordmark](../../include/ArcadeUi.h#L29). |
| ID-04 | PASS — runtime verified | Title, carousel, guide and all result portraits reuse gameplay geometry. [Mochi renderer](../../src/Renderer.cpp#L1941). |
| ID-05 | PASS — runtime verified | Both route and arrival films show the original gameplay and arrival cameras. [Camera dispatch](../../src/Renderer.cpp#L2159). |
| UI-01a | PASS — runtime verified | Title hover, press and default focus plus locked Lunch selection show distinct states and shared pointer bounds. [Controls](../../include/ArcadeUi.h#L145). |
| UI-01b | PASS — runtime verified | Menu loop exercised keyboard, pointer, disabled selection, Back, Menu and guide page changes. [Input loop](../../src/main.cpp#L298). |
| UI-02 | PARTIAL | The fixed 1280×720 logical layout was exercised on Retina. Other displays and Windows remain untested. |
| S01 | PASS — runtime verified | Title and interaction frames show four controls, layered logo, tagline, foreground rider and living campus. [Live campus](../../src/Renderer.cpp#L1896). |
| S02a | PASS — runtime verified | Both destination screens show a fixed dominant diorama, side preview, and Mochi and basket bicycle. [Carousel](../../src/main.cpp#L129). |
| S02b | PASS — runtime verified | Both selections show active ribbon, heading, directions, dots, time, difficulty and Back. [Carousel](../../src/main.cpp#L129). |
| S02c | PASS — runtime verified | Scripted keys and pointer navigate from title through selection and briefing. Countdown begins on the explicit Start Ride action. [Mission navigation](../../src/main.cpp#L426). |
| S03 | PASS — runtime verified | Fresh launch, attempted disabled activation and reset relock captured. [Mission navigation](../../src/main.cpp#L426). |
| S04 | PASS — runtime verified | Both distinct briefing stills show authored story, destination, timer and rules. [Briefing](../../src/main.cpp#L169). |
| S05a | PASS — runtime verified | All six pages captured through the real menu loop. [Guide](../../src/main.cpp#L205). |
| S05b | PASS — runtime verified | Both rider rows and the crossing panel show the existing six bike personalities, controller and walkers. [Actor staging](../../src/Renderer.cpp#L1990). |
| S05c | PASS — runtime verified | Guide pages capture shared delivery streaks, dust and lettering, signal paddle, actual crossing vehicles, visual overtaking and slow/fast bump poses. The guide loops scripted demonstrations. [Guide renderer](../../src/Renderer.cpp#L1990). |
| S06a | PASS — runtime verified | Both pause captures, retry countdown, and existing clock tests. [Pause loop](../../src/main.cpp#L352). |
| S06b | PASS — runtime verified | Both ride films show progress, timer, noninteractive score, combo, speed, hearts and pause. [HUD](../../src/Renderer.cpp#L2495). |
| S07a | PASS — runtime verified | Empty and populated records captures show independent time and score/rank values in both rows. [Records screen](../../src/main.cpp#L90). |
| S07b | PASS — runtime verified | Confirmation, cancel and relock captures plus zeroed isolated save. [Reset flow](../../src/main.cpp#L483). |
| S08 | PASS — runtime verified | Both success captures show actual statistics, score breakdown, original rendered Mochi and rank. [Results](../../src/Renderer.cpp#L2432). |
| S08b | PASS — runtime verified | Both missions show Perfect Ride and new high score on actual successes. The isolated time-only improvement shows its separate banner with the previous score retained. [Clean Algebra](../../artifacts/visual-review/final/screens/S08b-algebra-perfect.png) · [Time-only](../../artifacts/visual-review/final/screens/S08b-time-only.png). |
| S09a | PASS — runtime verified | Both third-hit sequences and result stills show the fallen rider, bicycle and zero hearts. [Impact pose](../../src/Renderer.cpp#L586). |
| S09b | PASS — runtime verified | Both timeout results show 0:00, exhausted Mochi and actual stats. [Results](../../src/Renderer.cpp#L2432). |
| S09c | PASS — runtime verified | Both rescue result stills retain the ambulance in the same location. [Crash scene](../../src/Renderer.cpp#L1622). |
| CH-01 | PASS — runtime verified | Page 3 and 4 lineups and both gameplay films use the actual actor variants. [Shared rendering](../../src/Renderer.cpp#L489). |
| CH-02 | PASS — runtime verified | Both full route films show shared motion and model materials. The supplemental culling audit observed 14 and 18 removals with no visible former poses. [Visibility log](../../artifacts/visual-review/final/tests/final-extras.log). |
| ENV-01a | PASS — runtime verified | Route and arrival captures are supplemented by direct render captures of the [Auditorium](../../artifacts/visual-review/final/screens/ENV-landmark-10.png), [Second Gate](../../artifacts/visual-review/final/screens/ENV-landmark-16.png), [library](../../artifacts/visual-review/final/screens/ENV-landmark-19.png) and [Qingfen](../../artifacts/visual-review/final/screens/ENV-landmark-31.png). |
| ENV-01b | PASS — runtime verified | Lunch route captures show the rider-right courts, dormitory blocks, sidewalks, curbs, bay and road markings. [Campus](../../src/Renderer.cpp#L1689). |
| ENV-02a | PASS — runtime verified | Approach, isometric and arrival stills show rounded wings, joined roof and curved entrance. Exterior photo used as reference. [Model](../../src/Renderer.cpp#L1464). |
| ENV-02b | PASS — runtime verified | The stroke-built sign is legible in the late [approach](../../artifacts/visual-review/final/screens/ENV-lunch-223.png), and the arrival sequence shows the original parking and a sparse plaza. Menus reuse the same building. [Canteen model](../../src/Renderer.cpp#L1464). |
| ENV-03a | PASS — runtime verified | Both matched gameplay stills and moving route samples show taller, wider overlapping crowns and road shade. [Shared canopy](../../src/Renderer.cpp#L1342). |
| ENV-03b | PARTIAL | Roads and crossings remain visible in selected frames. Render-time targets were not met in all measured samples. |
| ENV-04 | PASS — runtime verified | Both full route captures and the supplemental legacy scenery stills show the removal of artificial labels. The canteen sign, Teaching Six identifiers and shuttle livery remain. [Campus](../../src/Renderer.cpp#L1689). |
| G-01a | PASS — automated/code verified | Existing emergency stop, cruise, max speed and recovery regressions pass. [Tests](../../tests/simulation_test.cpp#L350). |
| G-01b | PASS — automated/code verified | Fixed-step, stall-cap and countdown/pause regressions pass. Route replays use normal coordinate signs. [Tests](../../tests/simulation_test.cpp#L198). |
| G-01c | PASS — automated/code verified | Actual overlapping contacts and protection covered, along with both three-hit and surviving-hit sequences. [Simulation](../../src/Simulation.cpp#L866). |
| G-02a | PASS — automated/code verified | Route constants and successful-only records covered. A legacy positive Algebra time still unlocks Lunch. [Tests](../../tests/simulation_test.cpp#L635). |
| G-02b | PASS — runtime verified | Both arrivals are rendered through parking, dismount, walk and the established cameras. The timer freezes and both distances match. [Arrival renderer](../../src/Renderer.cpp#L2279). |
| G-03a | PASS — runtime verified | Route screenshots and replay cover merge, bay, two bumps, all three junctions and straight arrival. [Route constants](../../include/Campus.h#L53). |
| G-03b | PASS — runtime verified | Junction approach captures and completed rides show the two side arms, four-way and separate recessed bay. [Route constants](../../include/Campus.h#L53). |
| G-04a | PASS — automated/code verified | Deterministic positions and repeating 12-second waves preserve approach triggers and the 6.8–11.25 s opening. [Tests](../../tests/simulation_test.cpp#L381). |
| G-04b | PASS — runtime verified | Two Lunch policies arrive without a hit, and CTest crosses in the active final wave before green. The route film shows no escape markings. [Tests](../../tests/simulation_test.cpp#L584). |
| G-04c | PARTIAL | Algebra preserves its route and distinct pacing. Moving one existing delivery rider changed the early hazard and replay results. The one-to-three-attempt human target remains untested. |
| R-01 | PASS — automated/code verified | Scoring, combo, overtaking eligibility and bonuses covered by the simulation suite, with real totals printed in the route log. [Scoring](../../src/Simulation.cpp#L352). |
| R-02a | PASS — automated/code verified | Rank and hearts thresholds, failure F and no-hit bonus pass. [Rank logic](../../src/Simulation.cpp#L403). |
| R-02b | PASS — automated/code verified | Temporary-file tests validate both formats, pairing, time-only improvement, ties and failure rejection. [Tests](../../tests/simulation_test.cpp#L635). |
| R-02c | PASS — runtime verified | Scripted record confirmation, cancel and saved relock in an isolated directory. [Reset handling](../../src/main.cpp#L483). |
| FX-01a | PASS — runtime verified | An authored Algebra delivery pass visibly emits both tapered streaks and loose dust. [Emission](../../src/Simulation.cpp#L845). |
| FX-01b | PASS — runtime verified | The original Lunch merge rider does the same in a real-route pass. [Renderer](../../src/Renderer.cpp#L565). |
| FX-02a | PASS — automated/code verified | Source tests exercise every bicycle personality and walkers/controllers in both missions. Authored motor cases cover traffic and the shuttle's live call. [Call tests](../../tests/simulation_test.cpp#L605). |
| FX-02b | PASS — runtime verified | In-window Lunch calls overlap independently. The 2.5 s lifetime and source cooldown appear in the simulation. [Calls](../../src/Simulation.cpp#L944). |
| FX-02c | PASS — runtime verified | The Algebra delivery clip shows the shared call style with one active source at readable cadence. [Calls](../../src/Renderer.cpp#L2613). |
| FX-03 | PASS — runtime verified | The ride, collision and bump sequences show layered gold, mint and pink lettering with rays and jagged outlines. [Comic drawing](../../src/Renderer.cpp#L13). |
| FX-04a | PASS — runtime verified | Algebra contact clip shows stopped impact pose, sideways motion, tipped bicycle, dust and recovery. [Impact pose](../../src/Renderer.cpp#L586). |
| FX-04b | PASS — runtime verified | Lunch contact clips show matching motion, automatic recovery and a distinct third-hit fall. [Impact pose](../../src/Renderer.cpp#L586). |
| FX-05a | PASS — runtime verified | Authored car and shuttle contacts at 85 m and 205 m end the run immediately. Both filmed rescues last five seconds. CTest verifies frozen rider/time and moving traffic. [Rescue](../../src/Simulation.cpp#L623). |
| FX-05b | PASS — runtime verified | Both results keep the scene and ambulance in view. [Crash result](../../src/Renderer.cpp#L2432). |
| FX-06a | PASS — automated/code verified | Slow crossing retains 5.000 m/s in the fixture. Fast crossing drops to 6.500 m/s from 10.000 m/s at both markers. No hearts lost. [Bump simulation](../../src/Simulation.cpp#L911). |
| FX-06b | PASS — runtime verified | Four clips show end-to-end slow and fast motion, with a substantially larger fast arc, pitch, landing dust and nearby lettering. [Bump rendering](../../src/Renderer.cpp#L2359). |
| FX-06c | PASS — automated/code verified | Both route replays and fixed-step tests preserve the Lunch-only bump and motor-impact branches. [Simulation](../../src/Simulation.cpp#L218). |
| ENG-01 | PARTIAL | Debug, Release, graphics-free builds and Intel macOS execution are covered. Windows x64 and Apple Silicon have no runtime evidence. |
| ENG-02 | PASS — runtime verified | Five deterministic strategies per mission, separate physical-contact failure scenarios, complete in-engine route samples, and scripted retry/menu. Physical input and human difficulty remain open. [Replay log](../../artifacts/visual-review/final/tests/final-rides.log). |
| ENG-03 | FAIL | The capture-free diagnostic clears both thresholds in Algebra. Lunch misses p95 in both regions (21.06 and 26.74 ms), and its congested median is 17.14 ms. Full-replay samples show higher p95. See both timing runs above. |
| ENG-04 | PARTIAL | All six references were inspected and compared to the actual 3D screen family, with differences tracked here. The procedural model, sparse effects and 2.5D alternative have a visibly different level of detail from concept art. |
| ENG-05 | PASS — automated/code verified | Approved package retained byte for byte. The repo carries a revision log, this register, the manual, academic addendum and capture tooling. |
