# Lunch Frenzy implementation and verification

> Historical baseline. Use the [approved Revision 2.0](TBR-DR-01_Final/DESIGN_REFERENCE.md) and its [runtime register](TBR-DR-01_Runtime.md) for current requirements and evidence.


This records the earlier implementation pass. The [current source audit and verification checklist](IMPLEMENTATION_AUDIT.md) records the subsequent corrections and fresh evidence.

The [consolidated specification](CONSOLIDATED_SPECIFICATION.md) and [approved additional details](ADDITIONAL_DESIGN_DETAILS.md) define the acceptance criteria. The game uses C++17 and Raylib 5.5. The reference revision for the implementation is `4e3566d`.

| Scope | Implementation | Evidence |
| --- | --- | --- |
| Mission selection and progression | Algebra opens immediately and only a successful finish unlocks Lunch. Difficulty cards use the actual destination meshes. Deadlines stay at 55 s and 65 s. | Simulation regressions, scripted title-to-ride playthrough, migration and reset tests. |
| Route and markings | Left-side arm at 84 m, separate right-side arm at 172 m, both arms at the 205 m four-way intersection, and straight road continuation to 228 m. Stop lines, curbs, and zebra crossings are rendered at the junctions. | Gameplay camera captures of all three junctions and a complete route replay. |
| Landscape and landmarks | C Building and plaza remain across from the field. Courts are on rider-right. Tall avenue trees are set back from the 6.6 m road. The canteen has built-in curved wings, central glazing, procedural 紫荆园 signage, dormitory massing, and a sparse arrival plaza. | Actual Raylib arrival and route captures. Research references are linked below. Architectural geometry is a compressed interpretation. |
| Parking | The left-side recess at 128–136 m has a curb, three bikes and stands, and a path behind the bay. The canteen arrival uses its existing parking and walk sequence. | In-window bay and arrival captures. Simulation coverage checks that parked bikes are outside the collision roster. |
| Traffic and difficulty | Approach-triggered street turns, staggered crossing waves, avenue congestion, walking, and e-bike merges run deterministically. A delivery rider can change lanes to overtake and use the same model and effects in the tutorial and on the road. | Replays verify identical seeded Lunch traffic, a delivery pass, recurrent green gaps, and a collision-free pass during a final wave before green. One full route replay finished in 54.74 s with no hits and an S rank. |
| Bumps and comic overlays | Both raised segmented bumps use the same smooth 18–36 km/h penalty curve, up to 35%. Horn and bell events use their traffic source ID, coexist, shake and fade over 2.5 s, and are drawn over the HUD. | Fixed-step tests check the penalty and hearts at both bumps, along with real car, shuttle and cyclist events. In-window captures show the airborne rider and traffic text. |
| Collisions and failure | Ordinary impacts shake the camera and produce a stumble, with automatic recovery. A car or shuttle impact ends the ride immediately and starts a five-second tumble and ambulance sequence at the collision location. Traffic uses a separate continuing clock during rescue. | Tests cover ordinary recovery, fatal contacts, frozen player and mission clock, and continuing traffic. In-window tests capture the ambulance, loading and departure, and results. |
| Records and controls | Horizontal cards put high score and grade ahead of time. Reset requires a confirmation that names both data types and relocking. Cancel retains data, and confirmed reset leaves legacy mission slots intact. The existing keyboard and mouse controls, tutorial, pause, and title menus use shared buttons. | Simulated input in the Raylib window verifies confirmation, cancel, relocking, and score persistence. The test uses its own save directory. |
| Platform and manual acceptance | Intel macOS Debug, Release, and graphics-free builds. | CTest covers the fixed-step regressions. Windows, Apple Silicon, and physical-input playtesting remain open. |

The scripted Raylib application run saved Algebra at **42.83 s** and Lunch at **54.89 s**, each with one collision. It exercised the unlock, the arrival and results, then retried Lunch and reached the ordinary three-collision failure. The distinct 54.74 s no-hit run was a simulation replay. The in-window fatal sequence was exercised separately with a real simulated shuttle contact.

The verification captures and scripted input rigs are under `build/relentless/` in the working copy. The maintained automated regression is `tests/simulation_test.cpp`.

The canteen mesh uses the real curved façade visible in the university photo and the street-level entrance photograph for glazing and sign placement. No image assets are loaded into the game. [Tsinghua Dining Services photo](https://www.tsinghua.edu.cn/__local/E/F2/39/31CF8CF6D736EEE08D7FC4D85F9_B14674D7_23CC0.png) · [Entrance photograph](https://aos-comment.amap.com/B0FFF4NS7W/comment/content_media_external_file_23739_ss__1755764776261_20265383.jpg)
