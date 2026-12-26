# V0.7 recovery status

## Milestone 5.2

The consolidated December 17 handoff authorizes the two-mission corrective revision. The current verification register records native evidence, individual gates, Intel performance, and the remaining physical, platform and visual approval work. The course PDF also arrived with this handoff. [Native review](../evidence/milestone-5.2/README.md) · [Acceptance register](../evidence/milestone-5.2/ACCEPTANCE.md)

## Checkpoints

- V0.6 reference is local commit `eedddb8`. The interrupted V0.7 state is saved in local commit `aa4ab1a`.
- A has user gameplay acceptance. B covered the player model, bicycle animation, lighting and camera comparison. C1 is authorized for architecture and the sports compound. Later stages await separate approval.

## Recovered

- V0.7 built and had scripted arrival evidence. Its 323 m route, lane-snapping controls and absence of a true emergency brake conflicted with the current lock. Its archived run showed zero visible retirements on one replay. Human playability remained unverified.
- The historical disappearing-traffic mechanisms in V0.6 were whole-packet recycling and longitudinal culling. V0.7 already replaced those on the primary route with stable IDs and projected bounds. Recovery discovered a remaining 18 m rear simulation freeze before the 24 m retirement. A keeps integrating past riders until retirement and moves that boundary to 32 m. Junction walkers reach the curb. Side-road cycles use individual trajectories.
- Master visual direction is documented separately from the current implementation. The current mascot, camera, menu, HUD, scoring values and scenery still reflect the inherited slice.

## Changes for A

- Space brakes to zero in 0.4 simulated seconds from the current speed, takes priority over acceleration and holds zero. Release recovers toward 24 km/h with neither accelerator nor normal brake held. Steering is continuous across the current road.
- The primary route is 275 m in 55 s. The shortened route retains its controlled crossing and Teaching Six arrival. Existing landmarks and other modes remain in the source.
- Removed repeating rider tags, pulsing countdown punctuation and floating score popups. Kept physical traffic signal cues, collision and arrival feedback and the existing score counter.
- Run `./build/macos-v07-release/TsinghuaBikeRush --traffic-log PATH` for 3D visibility events, archetype, velocity, placements and retirement reasons.

## Verification and review

- Raylib-free Debug and Intel macOS Release CTest runs passed. The standalone Intel Release executable initialized Raylib 5.5 and its gameplay framebuffer on the macOS desktop.
- Six-seed replays completed 6/6 times with attentive riding and 6/6 with capable avoidance. Fixed cruise, fixed maximum speed and fixed conservative speed each completed 0/6. The recorded clean run took 42.56 s with 12.44 s left and zero collisions. Its 3D replay trace showed zero visible retirements.
- The 1280×720 Intel macOS replay measured 9.50 ms median and 16.34 ms p95 across 2,493 frames. Congestion frames measured 9.74 ms median and 15.94 ms p95. Replay, capture, frame-time and traffic logs are in `build/macos-v07-release/evidence/checkpoint-a/`.
- The user subsequently reported PASS on all ten A criteria after personal playtesting. Windows verification remains pending.


## Checkpoint B

- Preserved the accepted source tree and Intel executable in `build/checkpoint-a-accepted/` before editing. The sandbox denied writing to the Git index, so the recovery baseline is a source archive and executable.
- B preserves the 275 m / 55 s mission, 24 km/h cruise, 36 km/h cap, 0.4 s Space stop, 120 Hz simulation, all traffic, three-collision failure and the Teaching Six arrival. Only presentation code changed.
- Replaced the player with a continuous procedural lavender body, circular eyes, rounded limbs and travel-driven feet sharing pedal coordinates with the commuter bike. Reused the existing directional shading and added wheel contact shadows. The normal gameplay camera still uses the accepted 75° view pending user review.
- The Raylib capture source, PNGs and measurement log are in `build/macos-v07-release/evidence/checkpoint-b/`. Camera captures use one deterministic simulation state and an extended scenery draw range for all three views. The three angles use the same lens and projected body width. Road measurements describe the projected centerline before geometry occlusion.
- The comparison showed 13.2 m, 20.3 m and 34.0 m of projected forward road at about 75°, 50° and 35°. At the matched scale, all views show the lavender silhouette, while the lower two expose more of the bicycle and more traffic ahead. The eyes face forward and were hidden in the matched trailing views. The comparison missed the provisional p95 frame-time target. A full normal-camera performance run was not performed for B.

## Checkpoint B revision

- The accepted gameplay camera and controls were used for the revision. Mission selection now proceeds directly to the countdown. Start Game, How to Play and Exit remain in the title menu.
- All six moving cyclist archetypes use the same crank coordinates for the pedals and shoes. Body widths sampled from the procedural surface are approximately 1.07–1.09 m at a common 0.79 m height. The player's body is approximately 1.13 × 0.79 m. Taper, posture and accessories distinguish the archetypes within that envelope.
- The steering pose now leans farther in proportion to existing simulation lean. Regular cream dashes give a continuous road reference. Crosswalk paint stays below the ground-shadow plane. The court slab no longer shares a height with the approach paving, and the sports landscaping on the court footprint was removed.
- Intel macOS Debug and Release CTest passed, including the plain-text records round trip. The before-and-after Raylib mission replay arrived in 42.56 s with zero collisions on seed 42. See `build/macos-v07-release/evidence/b-revision/` for timing logs and gameplay captures.
- [Academic status](../academic/ACADEMIC_STATUS.md) describes the verified source structure, records, test coverage and current ownership model. The original assignment PDF and team-reviewed submission materials remain open.
- In the screenshot-free timing comparison, the whole-route median/p95 went from 15.25/25.86 ms to 14.58/32.79 ms. Congestion went from 15.42/21.41 ms to 15.12/28.49 ms. Tail latency remains above the 20 ms target. The captures used the same Intel Release configuration, 1280×720 logical resolution, 2560×1440 framebuffer and route seed.

## Checkpoint C1

- Public GitHub `main` and local HEAD both resolve to `aa4ab1a`. The working tree already contained newer A and B changes. The pre-C1 tracked and untracked sources and Intel binary are archived in `build/checkpoint-b-c1-baseline/`.
- Teaching Six is a single site tied to the mission entrance. It has two differently sized academic wings, a quarter-circle C wing, a central plaza, a gallery, five stylized pines, bicycle parking and pedestrians. Other academic blocks use smaller supporting buildings. The named canteens, library, auditorium and gate use fixed registry entries.
- The C1 draft used a rectangular red running circuit with rounded corners and a green marked field. The December 26 review identified the modeled venue as East Sports Field and documented the current oval and the four purple courts. Sports users follow procedural decorative motion. Generic area badges and projected route labels were removed. Physical traffic lights and their STOP/WAIT cues remain. [Corrective review](../evidence/final-corrective/REPORT.md)
- Architectural references are [Tsinghua’s Sixth Teaching Building description](https://www.tsinghua.edu.cn/info/1360/1410.htm), [campus architectural photos](https://beijingcitylab.org/tsinghuafinder/place-sixth-teaching-court.html), [Qiuzhen College’s sports guide](https://qzc.tsinghua.edu.cn/info/1038/7533.htm) and [Tsinghua Sports Facilities](https://www.thsports.tsinghua.edu.cn/en/Facilities.htm). Dimensions, placements, program details and sports activity are compressed for play. The academic site does not reproduce the full sunken plaza, facades or every circulation level. The course assignment PDF remains unavailable in the local project materials.
- C1 evidence is in `build/macos-v07-release/evidence/c1/`. The six architectural stills use inspection viewpoints. C2 awaits user review.
- Intel macOS Debug and Release builds and CTest passed. The new checks cover unique landmark identities, adjacent sports compounds and entrance alignment with mission arrival. The unchanged simulation completed the final C1 seed-42 replay in 42.56 s with zero collisions.
- The uncapped, screenshot-free density run at 1280×720 logical and 2560×1440 framebuffer measured 11.68/18.74 ms median/p95 in ordinary traffic and 11.91/19.71 ms in congestion. A separate final-build run taken while development processes were active measured 35.20 ms route p95 and 61.83 ms congestion p95. The results show machine-load sensitivity.

## Final completion pass

- Base commit `6825d66` was clean at handoff. The delta preserved the accepted mission, simulation, score calculations, landmark placements and record format.
- Reconnected the Space key to the existing emergency-brake input. Added procedural planting strips, path breaks and infill on avenue frontages without placing vegetation on the riding corridor. Selected the 65° camera after a matched comparison, retaining the existing perspective lens and approximately 51 px projected rider width.
- Repaired the short mission brief, removed the title illustration, and added five optional mouse- and keyboard-navigable tutorial cards, pixel hearts, a Pause button, bounded score feedback and clickable results controls.
- Final evidence and test notes are in [ACADEMIC_STATUS.md](../academic/ACADEMIC_STATUS.md). The original course PDF, Windows verification and team-level review of contributions remain open.
- Final Intel macOS Debug and Release builds and CTest passed. The seed-42 Release renderer replay reached the destination in 42.56 s with no hits. At 1280×720 logical resolution and a 2560×1440 framebuffer, ordinary traffic measured 11.85/37.67 ms median/p95 and congestion measured 10.75/18.06 ms. C1 measured 11.68/18.74 ms ordinary and 11.91/19.71 ms congested. Ordinary-frame tail latency remains above target in this run.
- The final scripted keyboard/mouse run drove the actual game loop from title and tutorial through mission brief, a successful ride, results, clickable retry and pause. It saved 41.78 s with zero hits to an initially empty records location. The full recording is `build/macos-v07-release/evidence/final/software-demo.gif`. Physical keyboard and mouse input were not manually tested in this pass.

## Submission revision

- Teaching Six is on the rider’s right at world negative X. Its road-facing door, curb opening, plaza, bike rack and arrival walk share the same approach. The 275 m trigger and mission clock behave as before. The gameplay camera stays at 65°, which showed 15.1 m of forward centerline at the matched comparison state, versus 13.4 m at 75° and 16.4 m at 60°. The arrival camera pans toward the entrance once the clock is frozen.
- Avenue crowns overlap along the planting strips. Courtyards, low hedges, paths and sports gates fill the foreground between the road and buildings. The title hides the riding characters. The guide uses actual procedural rider models and keycaps, and the HUD shows heart loss and score events without covering the approaching traffic for a sustained period.
- Intel macOS Debug and Release CTest passed. The seed-42 replay arrived in 42.56 s with no collisions. At 1280×720 logical and 2560×1440 framebuffer resolution, the uncapped comparison measured **8.86/16.27 ms before and 11.28/18.31 ms after** in ordinary traffic (median/p95, 743 frames each). Congestion measured **8.81/13.81 ms before and 10.77/16.94 ms after** (503 frames each). Both final samples met the 16.7 ms median and 20 ms p95 targets on this host.
- The scripted game-loop run visited all five tutorial cards, rode the mission in 41.78 s with zero hits, reloaded that saved time, and exercised clickable retry and pause. On retry it captured a collision after resuming. Its traffic trace recorded one labelled crossing exit within the conservative visibility margin, at lateral X = −18.805 m. See the [screen recording and screenshots](../../submission/evidence/). The comparison logs, full-resolution captures, and trace are in `build/macos-v07-release/evidence/submission/verified/`.
- The original course PDF was unavailable in local materials and connected Drive search. The course mapping uses the supplied requirements. Windows x64 build and runtime, physical input for this revision, and team responsibilities and defenses await verification.

## Two-mission delta

- Started from clean `5d4c00e`. The mission picker reuses the saved Algebra best as its gate, has a one-time skippable reveal, and shows independent records. The result breakdown calculates mission bonuses once. The Algebra HUD adds only SCORE.
- Lunch uses a 228 m authored return through campus blocks, the field on rider-right, a C Building frontage, two speed bumps and a separate canteen arrival. The final crossing cycles through shuttle-led, car-and-courier, and mixed waves. The compressed canteen connection and traffic sequence are game adaptations.
- Sources and design details are in [ACADEMIC_STATUS.md](../academic/ACADEMIC_STATUS.md). The Intel macOS Debug and Release builds and CTest passed. The original course assignment PDF and Windows verification remain pending.
- The scripted UI run tried keyboard and mouse activation on the locked card, finished Algebra in 41.78 s, displayed the one-time reveal, then finished Lunch in 38.44 s with zero hits. The test used an isolated record file and verified both times after reopening it.
- Six deterministic Lunch balancing seeds all completed under careful control in 38.38 s, with 5.78–6.08 s stopped, five S grades and one A. All six straight-line maximum-throttle runs failed on collisions in 15.88–21.93 s. The 65 s setting provides roughly two extra 12 s crossing cycles beyond the tested successful line. The tests also cover low- and high-speed bumps, failure grades, and safe gaps across all three waves.
- Final Lunch Release replay at 1280×720 logical and 2560×1440 framebuffer measured 13.53/27.64 ms median/p95 in ordinary traffic and 16.36/31.49 ms in congestion (80 samples). Frame-time spikes remain above 20 ms.

## Corrective pass on corrective/two-mission

- The branch starts at backup commit `eb022b8`. A separate build of the committed snapshot passed. The local working copy initially failed to compile because the in-progress edits in `main.cpp` left two stray braces. The corrective branch carries those local edits forward with the corrected screen flow.
- The old Lunch schedules used elapsed mission time for short vehicle windows and only placed a crossing once the player came within a separate activation range. As a result, waves could clear before the ride camera reached them. Generic rider packets also skipped junction-adjacent sections. The renderer used a rider-sized visibility margin for full-size vehicles. The new authored Lunch route stages encounters by progress, starts each crossing clock on approach, and projects full vehicle bounds. It cycles through three final waves with a 4.45-second green in each 12-second cycle.
- Records write `BIKERUSH 2`, preserve legacy times and track score, associated rank and time independently. The score audit excludes car and shuttle passes and riders touched during protection. Score thresholds are based on replay totals in each mission.
- Automated cases cover retry determinism, later approach to the first car, vehicle collision, recurring full-width safe gaps, bump penalties, grading, migration and failed-run record protection. The clean Lunch simulation replay completed in 48.21 s with all three hearts and 7,915 points. It slowed for both bumps. A straight-line full-throttle run failed on three collisions at 8.58 s.
- Scripted keyboard and mouse input through the Raylib game loop completed Algebra in 41.78 s with no hits and Lunch in 47.58 s with two hits. The replay attempted the locked mission, visited the tutorial, displayed the first unlock, captured both vehicle types and the airborne bump, saved both results, opened Records, and ran the collision failure branch. It read the two records back from the isolated save file.
- Intel macOS Debug, Release and graphics-free CTest passed. Physical-input playtesting, Windows, and a measured architectural survey remain open. The local evidence directory is `build/corrective-evidence/`. Its captures use the 1280×720 game layout and the 2560×1440 Retina framebuffer.
- Additional scripted UI checks confirmed title hover and press, drag-out cancellation, locked-card keyboard skipping, and pause and resume with both mouse and keyboard. Renderer checks captured TIME'S UP and NEW BEST TIME. The Lunch trace recorded both vehicles entering view and zero visible removals for authored crossing actors. A separate Algebra replay verified the extended crossing exit with zero visible removals.

## Relentless Challenge

Implemented the approved consolidated design and the additional visual requirements. The Lunch route retains its length and arrival sequence while adding the opposite-side T-junctions, a four-way final intersection, deterministic avenue congestion, curbside parking, smoother bumps, and a five-second vehicle rescue. High-score records use horizontal cards and a confirmed reset. See the [requirement-by-requirement verification](../design/VERIFICATION.md).

## Source and evidence audit

Inspected the consolidated specification, approved addendum, and visual follow-ups against the working code. Rebuilt Zijing Canteen’s connected curved surfaces and enlarged the gold sign. Reworked the forecourt and arrival camera, and removed the rendered road behind the canteen. Delivery dust now persists at actual rear-wheel positions and the guide shows a moving pass and two bump speeds. Junction paths stay within the paved arms, merging riders join regular traffic, and road cyclists yield near the ambulance. The [audit checklist](../design/IMPLEMENTATION_AUDIT.md) tracks initial gaps, code changes, and fresh gameplay evidence.

## TBR-DR-01 Revision 2.0

The approved [final package](../design/TBR-DR-01_Final/README.md) governs the current pass. The four supplied Markdown files match the repository package byte for byte. Reviewed all six approved images before edits. The baseline is branch `corrective/two-mission` at `823f1ee431093cb2b707d416d6dd3042c13c9b2e` with the new package present as untracked files. Baseline simulation CTest passed. A refreshed pinned-era Raylib replay captured Lunch at 1280×720, finishing in 55.01 s with zero hits.

Implementation and acceptance evidence are tracked in the [Revision 2.0 register](../design/TBR-DR-01_Runtime.md). Earlier completion notes apply to their own revisions.

The Revision 2.0 implementation and evidence are available locally. Both missions finished in deterministic Raylib replays, and both authored vehicle collisions ran through rescue. All full-replay Release medians met the target. A capture-free diagnostic met both thresholds in Algebra. Lunch’s p95 and congested median remain open, along with Windows, Apple Silicon and physical-input playtesting. The [capture manifest](../evidence/visual-review/final/MANIFEST.md) links the screen families, route and effect clips, and logs.

## Revision 3.4

The working tree implements the confirmed interface, handbook, arrivals and results, signals, bell, motor and ordinary impact differences, and the photo-based canteen remodel. The owner selected 60° with combined pullback and charge zoom, and Canteen B on December 16, 2026. The [implementation checklist](../../IMPLEMENTATION_CHECKLIST.md) and [evidence register](../evidence/revision-3.4/MANIFEST.md) track the current build, tests, native captures, candidate choices and remaining review items.

## Visual Milestone 4

- The Intel Mac Release, graphical Debug and Raylib-free Debug passes each passed CTest. The native runner exercised both routes, both success presentations, timeout, ordinary failure, motor recovery and the two fatal vehicle rescue scenes.
- The handbook uses eight automatic demonstrations and keyboard page and example selection. Its clean-pass lesson runs the existing scoring logic on staged riders. The live HUD uses a floating gauge, seven fractional warm-color segments and the existing heart-loss sequence. Lunch reveal riders move independently using cached native cyclist frames.
- The two title landmarks, A/B/C mascot profiles, lengthened bicycle and Teaching Six courtyard are isolated for native review. Production includes the revised crank and contact shadows, plus denser Zijing surroundings. Lunch congestion remains above the locked frame-time targets.
- [Implementation status](../design/MILESTONE_4_IMPLEMENTATION_CHECKLIST.md) · [Native evidence and review](../evidence/milestone-4/README.md)
