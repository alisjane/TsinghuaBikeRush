# TBR-DR-01 · Runtime acceptance checklist (Revision 2.0)

All design categories have approval; all implementation statuses start **unverified for this revision**. For each row, Codex must report `PASS — runtime verified`, `PASS — automated/code verified` (only for nonvisual behavior), `PARTIAL`, `FAIL`, or `BLOCKED`, with changed files/line references, command/test result, evidence path and exact remaining discrepancy. Visual PASS requires actual rendering at representative scale, not code alone. User still approves final appearance. Use actual commit/resolution, distinguish live play/scripted replay/renderer capture/test. Save results to repository docs and evidence folder. Do not overwrite this required checklist with a claim of completion.

| ID | Required evidence / acceptance | Applies |
|---|---|---|
| ID-01 | Pastel cozy campus, silent game, original title/tagline, no additional settings/modes | Global |
| ID-02 | Actual existing color tokens preserved; yellow primary/cream secondary; contrast, no palette drift | All screens |
| ID-03 | Existing angular type, legible text/numerals, no new rounded font | All screens |
| ID-04 | Canonical lavender pebble (two dot eyes/no mouth), pose-based expressions, coherent bikes | Title/game/tutorial/results |
| ID-05 | Matte materials/contact shade; gameplay ~65° unchanged; actual arrival camera preserved | Both missions |
| UI-01a | Normal/hover/keyboard selected/pressed/disabled visibly distinct; shared visuals/input hitboxes | All screens |
| UI-01b | Correct Back/Menu/Next and shortcuts, no clipping/accidental activation; primary action consistent | All screens |
| UI-02 | Layout readable at 1280×720 and supported window/HiDPI sizes, no oversized generic dialogs | All screens |
| S01 | Actual live title, large layered angular logo/tagline, Mochi, four actions, no giant cream panel | Title default/hover/pressed/focus |
| S02a | One dominant fixed-isometric campus diorama, enlarged, side preview, Mochi basket bike | Carousel both missions |
| S02b | Heading, ribbon, arrows, dots, correct destination/time/difficulty, Select Mission, Back | Carousel both missions |
| S02c | Fixed view (no spin), navigation via mouse/keyboard; Select Mission → briefing, not start | Carousel both missions |
| S03 | Fresh/reset Lunch locked, miniature remains visible, explanation, disabled mouse/keyboard | Locked carousel |
| S04 | Actual destination preview, story, 55/65 s, correct mission-specific failure rule, Start Ride + Back | Both briefings |
| S05a | Six optional pages, keycaps/control instructions, page number/navigation, readable grouping | Tutorial all pages |
| S05b | Every actual model/role (delivery, racer, late, distracted, leisure, social, controller, walkers/groups) correctly represented | Tutorial vs in-game |
| S05c | Delivery pass with both FX, correct HONK/RING, vehicles, signals, bumps, scoring info | Tutorial demos |
| S06a | Compact Pause Resume/Retry/Menu, actual background, no settings, time/ride frozen | Both missions |
| S06b | Compact HUD anchors, progress, score/combo separate, timer, speed/hearts/pause, no button-like score confusion | Both missions |
| S07a | Horizontal records with actual updated previews, scores, associated ranks, best times, Menu | Records |
| S07b | Reset centered below, confirmation explicitly clears both records/relocks, cancellation preserves | Records |
| S08 | Large celebrating canonical Mochi beside rank, real score, time/hearts/breakdown, Retry/Menu | Both successes |
| S08b | Perfect Ride correct, subtle new high-score sparkle only on valid success; independent time improvement | Both missions |
| S09a | Third ordinary collision: fall/tilted bike/dizziness/reason; no ambulance; actual stats | Both missions |
| S09b | Timeout: exhausted Mochi, expired timer, distinct result, actual stats | Both missions |
| S09c | Vehicle failure: rescue remains visible behind distinct result; actual crash scene | Lunch |
| CH-01 | Full current roster retained, actual actor variants in both missions as applicable, no generic ordinary class | Source + runtime |
| CH-02 | Wheel/pedal/lean/stop/animation/material quality consistent, stable traffic identities/no unexplained removals | Both missions |
| ENV-01a | Teaching Six, C Building facing field/plaza/bikes, library, Auditorium, Second Gate, both canteens, sports remain coherent | Campus |
| ENV-01b | Courts rider-right Lunch; dense dorms, sidewalks/curbs/hedges/road paint/crossings | Campus |
| ENV-02a | Canteen real-reference grounded, visibly more circular wings and curved integrated entrance, coherent roof from above | Model overhead/isometric |
| ENV-02b | Readable authentic 紫荆园, organized bikes/sparse plaza, arrival/approach and updated previews | Approach/arrival/menus |
| ENV-03a | Tall broad overlapping crowns, noticeable shade in actual 65° camera | Matched clips BOTH missions |
| ENV-03b | Road/hazard visibility, clearance, junction openings, no oppressive solid ceiling or performance regression | Both missions |
| ENV-04 | No artificial ground/environment labels (including Qingfen/field/Teaching Six/courts/canteen); authentic signs and HUD intact | Both missions |
| G-01a | WASD/arrows continuous lateral steering, 24 cruise/36 max, Space overrides throttle, stops ~0.4 s from both speeds, holds/resumes | Both missions tests |
| G-01b | 120 Hz timer/movement, stall cap, time continues while waiting, pause/countdown freeze; steering/camera correct | Automated + live |
| G-01c | Three hearts, physical contact only, one count per continuous overlap, protection and recoveries | Both missions |
| G-02a | Algebra 275m/55s, Lunch 228m/65s, correct objectives/unlock, valid legacy time qualifies, failures don't unlock | Progression tests |
| G-02b | Arrival freezes timer immediately; existing dismount/walk/pan and Zijing parking retained | Both arrivals |
| G-03a | 44m merge, left T84m, recessed left bay128/132/136, bump156, right T172, bump190, four-way205, straight canteen228 | Lunch route trace and screenshots |
| G-03b | Exactly two T and one four-way, no forced turns, bay outside lane and walkway clear | Lunch |
| G-04a | Relentless early/mid/late deterministic combined congestion, correct 12s final wave and green interval, actual cross/merge/turn traffic | Lunch replay traces |
| G-04b | Natural physically passable gaps, no mandatory full blockade, no highlighting, test actual rider/steering | Lunch successful replays |
| G-04c | Algebra keeps approved distinct pacing; no added Lunch-only geometry/rules | Regression |
| R-01 | Actual skill/close pass/clean crossing/speed, no duplicate award/contact pass, collision resets combo, success and failure bonuses exact | Both scoring tests |
| R-02a | Exact rank thresholds and hearts requirements; F on failure; Perfect Ride | Both rank tests |
| R-02b | Successful high score/rank paired; best time independent; version-1 migration, fresh and existing saves | Isolated save tests |
| R-02c | Reset confirmation/cancel, clears both scores/times and relocks; no actual user save harmed | Isolated save tests |
| FX-01a | Delivery actual acceleration/overtake, strong directional tapered streaks AND trailing world-space fading dust | Algebra live clip |
| FX-01b | Same delivery event and visual quality, no mode-only gate or permanent trails | Lunch live clip |
| FX-02a | HONK from delivery/cars/shuttles, RING from each applicable existing bicycle personality; not pedestrians/controllers/parked | Event tests and clips |
| FX-02b | 2.5s overlapping road/HUD traffic letters, event-triggered cooldown, silence | Lunch clips |
| FX-02c | Correct shared styling and attribution; maintain normal Algebra callout pacing | Algebra clips |
| FX-03 | Distinct jagged outlined angular HONK/RING/OUCH/!!!, pop/shake/fade, prioritized ordinary HUD calls; no ellipse substitute | Both missions |
| FX-04a | Exaggerated actual directional tumble, bike motion, hit-stop/shake/burst/dust, automatic recovery; hearts correct | Algebra survival clip |
| FX-04b | Same intensity/visual stages and appropriate recovery, third ordinary hit final fall | Lunch survival/third-hit clips |
| FX-05a | Car and shuttle immediate fatal, actual crash location, ambulance pickup, 4–6s target, continued traffic, timer/score stopped | Lunch both vehicle types |
| FX-05b | Ambulance remains visible behind distinct result, no hospital scene, Retry/Menu correct | Lunch crash result |
| FX-06a | Both bumps raised yellow-black, slow vs fast actual speed scaling ~35% max at 36 km/h, negligible at ≤18, no hearts | Lunch tests both positions |
| FX-06b | Clearly airborne fast jump, tilt/!!!/landing dust, slow small hop; actual camera sees motion | Slow and fast clips |
| FX-06c | No new bumps/fatal rescue rule imported into Algebra | Regression |
| ENG-01 | Debug/Release builds, tests, supported Intel macOS/Windows x64 as available; commands/output, no false platform claims | Build |
| ENG-02 | Five deterministic replay strategies and actual complete playthrough of both missions; documented gaps, success/timeout/crash/retry/menu | Tests + play |
| ENG-03 | Median/p95 Release frame time measured at stated resolution in normal/congested scenes; targets ≤16.7/20 ms, explain shortfalls | Performance |
| ENG-04 | All reference images compared against real rendered outputs; explicit unresolved issues/limitations, no code-only visual PASS | Review |
| ENG-05 | Versioned authoritative reference, changelog, requirement-by-requirement evidence, current build instructions and academic requirements preserved | Handoff |

## Evidence manifest convention

Use `artifacts/visual-review/final/` (or existing equivalent), `screens/`, `clips/`, `tests/`, `MANIFEST.md`. Name evidence by requirement and mission: e.g. `FX-01a-algebra-delivery.mp4`, `FX-01b-lunch-delivery.mp4`, `S03-locked.png`. Capture before/after at matched resolution and comparable camera/state. Screenshots: title all interaction states, both carousel pages locked/unlocked, both briefings, all tutorial pages, both HUDs/pause, records/reset, both successes and failure types, canopy/landmarks/route/parking/canteen. Record short real gameplay clips for dashes/calls/tumbles/bumps/rescue/arrivals and whole-route evidence for both missions. If GUI recording unavailable, provide actual frame sequence/capture method and mark unsupported video/interactive checks blocked. Automated tests may establish mechanics, not aesthetics. Never fabricate evidence, substitute concept image, or claim screenshots exist without actual files. No screen/audio permissions bypass. Use user-provided environment only with appropriate access.
