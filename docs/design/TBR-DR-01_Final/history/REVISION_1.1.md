# Tsinghua Bike Rush — Living Design Reference

**Reference ID:** TBR-DR-01  
**Revision:** 1.1 · 13 December 2026  
**Status:** Design-only revision. Earlier eight areas accepted in principle; pixel-heavy styling rejected in favor of a cozy, playful game UI direction. Latest visual study and typography changes remain proposals.  
**Baseline:** `corrective/two-mission`, commit `823f1ee431093cb2b707d416d6dd3042c13c9b2e` (12 December 2026).  
**Scope:** Design reference, not an implementation prompt or authorization to change the repository.

This document is the shared design reference for future reviews. It consolidates the retained brainstorming, original inspiration images, previously generated concept studies, approved repository design documents, current screenshots, and gameplay-recording review. It separates accepted requirements from proposed visual measurements. An old concept image never overrides a later written decision. Update the revision and decision log after approval; keep the original studies as an archive rather than deleting them.

**Revision 1.1 review note:** Section 12 is the latest styling review and supersedes earlier *proposed* pixel-heavy UI choices wherever they conflict. Gameplay, palette, character and route locks remain authoritative. Earlier measurements and imagery are retained for traceability, not automatically approved.

## 01 · Design identity and guiding principles

**A playful, silent, pastel low-poly campus cycling arcade game.** Tsinghua landmarks and the small toy-like characters are the visual foundation. The original inspiration is Crossy Road's clear readable play space, Kirby's playful presentation and lively menu feedback, and the miniature architectural diorama aesthetic. The supplied Nintendo UI screenshots are inspiration for composition, hierarchy and feedback—not assets to copy, characters to reproduce, or a different color scheme.

- Preserve the existing pastel palette. Do not replace it with dark, navy, forest-green, neon, or unrelated retro palettes.
- Treat UI composition like good web design: clear hierarchy, readable contrast, consistent components, purposeful spacing, useful feedback, and fun. Arcade personality comes from typography, motion, depth and graphic accents—not visual clutter.
- Make both missions look like one game while retaining different routes and difficulty. Keep the existing procedural C++17 / Raylib 5.5 approach, including the accepted gameplay camera, controls, scoring, saves, and mission flow.
- The 3D world is a miniature toy campus: matte, soft shaded forms, coherent architecture, natural layered planting, and gentle contact/directional shadows. No photorealism, new complex rendering engine, or illustration-only replacement of playable 3D geometry.
- Use original procedural art and the existing font treatment. The title and impact lettering may be custom styled with outlined, stepped, layered lettering; avoid unnecessary font dependencies.
- The game remains silent: HONK/RING are visual representations of traffic events, not a requirement to add sound assets.

## 02 · Palette — established source values, not a new palette

Exact baseline color constants from `include/ArcadeUi.h` and `src/Renderer.cpp`. Screenshot appearance can differ slightly because of rendering, lighting, and blending. Keep these color families and their relationships; any new tints must derive from them or be explicitly approved.

| Token | Hex | Role |
|---|---|---|
| arcadeInk | `#362C59` | Main text, dark outlines, deepest UI shadow |
| arcadePaper | `#FFF8E4` | Neutral cream panels and secondary controls |
| arcadeViolet | `#684EAD` | Primary action, focus, arcade identity |
| arcadeMint | `#9FE0C1` | Positive feedback, NORMAL accent, restrained hover accent |
| arcadeGold | `#FFD671` | Highlight, rank, HARD accent, score/reward emphasis |
| existing Algebra card | `#F8E7FF` | Pale lavender mission accent |
| existing Lunch card | `#DCF6E4` | Pale mint mission accent |
| road | `#97A3B5` | Blue-gray road |
| grass | `#B7D180` | Campus lawn |
| cream | `#F6E9D7` | Warm environmental surfaces |
| jade | `#4B9A8C` | Deeper foliage, progress feedback |
| lime | `#B3D16B` | Lighter foliage |
| sun | `#F0EFA0` | Soft yellow highlights |
| violet | `#A6A1D8` | Lavender environment accent |
| dark | `#48586D` | Roadside details / environmental contrast |

Preserve existing pink/red danger and heart accents. Reserve strong gold for a meaningful highlight, not every border. Use dark ink for reading on light surfaces; use cream text on sufficiently dark purple. Light mint and yellow should not carry white body text. Pastel does not mean low contrast.

## 03 · Shared UI design system — accepted direction, proposed concrete targets

The following measurements are **proposed for visual review** at a logical 1280×720 viewport. They are not final tuning approval. Scale proportionally for other resolutions and use shared layout metrics so visual rectangles and hit targets agree.

| Component | Proposed treatment |
|---|---|
| Spacing scale | 4, 8, 12, 16, 24, 32 px; consistent alignment, not arbitrary gaps |
| Main cards | 8–12 px corner radius, 2 px outline where useful, 4–6 px offset shadow; no giant pill-shaped panels or glossy white stripe on every panel |
| Buttons | 44–48 px high for major actions, 6–8 px corners or small stepped bevel, clear icon + label; consistent keyboard and pointer hit areas |
| Secondary controls | 36–44 px high; quieter cream fill with dark text and purple outline |
| Headings | Strong compact pixel-arcade hierarchy; screen heading 30–40 px, card title 23–28 px, body 16–20 px; logo uses separate display treatment |
| Focus / selected | Purple focus outline plus visible marker or fill; selection is not dependent on hover |
| Hover | Brief ~120–160 ms lift or scale (about 2 px or 1.02×), stronger outline, subtle mint/gold accent, no layout jump |
| Pressed | 2–3 px downward press, compressed shadow, stable label contrast |
| Disabled | Muted but readable, lock icon and explanation; no activation or hover that implies it is clickable |
| Shadows | Small purposeful offset depth; avoid long gray shadows or excessive inner outlines |

State changes must remain legible when mouse hover and keyboard selection coexist. Use a single input/rendering contract across all screens; keyboard and mouse should trigger the same visible actions. Buttons do not become invisible or switch to a confusing color on hover. Keep Back, house-icon Menu, and Next navigation consistent. Do not add settings or other menus without approval.

## 04 · Screen designs

### 04A · Title screen (living campus + arcade title)

Accepted: prominent custom-styled title, slow moving campus diorama, four actions: **Start Game, How to Play, Records, Exit**. Preserve tagline “You're probably late.” Avoid the current large cream dialog and mint title strip. Previous approval boards show the logo near the top, a visible foreground rider and tree-lined campus, and a compact right-side action group. Treat that composition as the visual direction, while keeping the real Mochi anatomy rather than the invented scarf/ears in generated art.

Proposed visual target: upper-center two-line logo “TSINGHUA / BIKE RUSH” in bold gold/cream pixel lettering, deep purple outline and offset lavender/purple extrusion, optional small checkered-flag motifs. The logo occupies about 45–55% of viewport width; the right-side buttons occupy about 24–28%, with the player and background landmarks visible on the left. Use the existing world or a dedicated title-camera view of it, not an unrelated static illustration. Title-camera framing may be more cinematic than gameplay; do not change the accepted gameplay camera to match concept art. The foreground character and bike must use actual game models. Avoid a giant opaque box behind all actions. The active primary button is purple; other buttons cream, with short hover feedback.

### 04B · Mission selection

Retain heading **SELECT YOUR DIFFICULTY**, two destination cards, actual cached 3D building previews, and existing unlocked/locked logic. Title, building, difficulty, destination, and time should be scannable in that order. Keep the two cards equally sized and aligned, around 390–410 × 340–355 px at 1280×720, separated by 20–24 px. Use cream or lightly tinted card bodies with restrained lavender/mint accents, not wall-to-wall saturated fills. Keep thumbnails visible when locked; a clear lock and “Finish Algebra to unlock” explanation replace a misleading interactive state. NORMAL (mint) and HARD (gold) labels must be unmistakable. Do not add third mission options.

### 04C · Mission introductions

Replace the generic menu layout with a task-focused brief: mission title, compact story, destination, deadline, collision rule, then Start Ride and Back. Use a neutral cream panel with limited rounding and enough contrast against campus. No large empty gaps or repetitive mint title strip. Keep the current mission story and exact gameplay rules; do not invent new objectives.

### 04D · Tutorial (six existing pages)

Keep the controls, class goal, riders, crossing traffic, clean passing, and junction/speed-bump instruction. Each rider should have a readable model, matching label and a concise behavioral description. Use actual gameplay model functions, colors, proportions, accessories and animation, with a deliberate tutorial camera that shows details. For delivery, show a clearly separated overtaking demonstration rather than overlapping two tiny riders beneath one label; use the same dash/dust effect rules. Show vehicles and actual raised bump geometry; distinguish motor horn versus bicycle bell. Preserve the existing control mappings, page navigation and optional tutorial flow. No invented rider appearances. Keep text readable at actual resolution, not only in large concept posters.

### 04E · Records and reset

Accepted **B-leaning hybrid horizontal cards**, one per mission. Destination miniature on left; strong rank adjacent to high score, with best time secondary. The prior board illustrates a bold gold S and pink A with purple extrusion, miniature destinations, crown/trophy icon and a compact score plate. Color treatments may vary by rank as a visual refinement but must not imply a different scoring rule. Preserve record logic and numeric values. New successful high score alone triggers the glistening NEW RECORD announcement; best time can be indicated separately. Reset Records uses explicit confirmation, states that both high scores and best times are cleared and Lunch Frenzy relocks; cancellation leaves records untouched. Preserve backward compatibility and previously saved times. No decorative record values in the actual game.

### 04F · Results and pause

Keep large shadowed rank, final score, time, remaining hearts, skill/finish/time/heart breakdown, Retry and Menu. Compact the result panel and give rank/score stronger hierarchy; use positive mint and danger pink accents rather than identical large glossy blocks. Preserve score and rank definitions. Failure should follow the relevant visual crash/fall or timeout presentation. Pause should use the same button system and maintain Resume, Retry, Menu with existing shortcuts.

### 04G · HUD

Preserve the existing layout: mission/destination/progress at top left, score and combo separately below it, outlined timer top center, speed/hearts top right, pause control nearby. Do not expand HUD to dominate the road; retain pixel hearts and meaningful state feedback. Use shared contrast and compact alignment. Regular score/emotion/hazard feedback prioritizes the most important cue; the deliberately overlapping Lunch traffic calls are the approved exception.

## 05 · Characters, vehicles, camera and material identity

The repository's earlier approved `VISUAL_SPEC.md` governs the character, and is more authoritative than generated art:

- **Mochi–Pebble:** one continuous, entirely lavender, soft matte body, approximately 1.4:1 wide-to-tall; tiny round limbs; exactly two circular black dot eyes at rest. No mouth, nose, cheeks, eyebrows, cream face mask, ears, scarf, or extra facial decorations in the core model. Emotion is communicated through posture, eyes, movement and sparse comic cues.
- NPCs share the toy anatomy with variations in color, silhouette, accessories and behavior. Preserve the recognizable actual game riders (delivery, speed cyclist/racer, distracted, leisure, controller, social groups and walkers); tutorial must not invent replacement models.
- Bicycles: recognizable wheels, frame, bars, basket as appropriate, crank/pedals, distance-driven wheel rotation and pedaling, lean, stop posture and collision deformation. Delivery rider is a distinct yellow cargo e-bike/motorcycle-like type, not an ordinary bicycle with only a recolor. Cars and campus shuttles retain their own recognizable silhouettes.
- Material style: matte procedural surfaces, restrained highlights, soft contact shadows and diffuse directional shade. Avoid overly glossy toy plastic or painterly/photoreal concept art as direct asset requirements.
- Preserve accepted approximately **65° gameplay elevation** and baseline perspective setting unless reviewed separately. Teaching Six arrival has an existing camera pan/lowering. Title cinematic view, tutorial preview camera, and destination thumbnails can use different compositions. Do not treat earlier low-angle illustrations as permission to replace gameplay framing.

## 06 · Campus and architecture

### 06A · Tree-lined avenue

Accepted: very tall, shady trees on both sides; broad overlapping crowns, noticeable canopy, continuous hedges/sidewalks, and visible dappled shade. Current screenshots/recording show separated small crowns and weak shading. Proposed target: create the impression of a leafy tunnel from the actual 65° camera, using crowns that overlap lengthwise and extend toward the road edges; preserve a visible center corridor. Start with crowns roughly 2–3 times the current apparent width on avenue stretches, then verify actual camera coverage and collision visibility. Avoid literal opaque overhead ceiling that hides the player. Use a few large coherent canopy clusters rather than many small decorative props. Make shade perceptible through economical procedural shadow patches or geometry; keep signs and hazards readable. Open gaps at junctions and landmark entrances are deliberate. Exact tree dimensions and shading methods remain proposed pending visual approval and performance testing.

### 06B · Zijing Canteen 紫荆园

Accepted: real-building-informed curved wings, central glazed entrance/façade, readable 紫荆园 signage, dense adjacent dormitories, simple plaza with organized bike parking and few students. Keep the final destination straight ahead and preserve the actual parking/walking sequence. User's latest feedback: make the model more circular/rounded than the current twin shallow curved wings plus large rectangular center roof.

Proposed visual target: continuous sweeping round/arc footprint with both wings clearly visible from above and oblique arrival angles, rounded roof outlines following the façade, and a central glazed entrance integrated rather than an oversized separate box. Do not invent a perfect cylinder, exact circular footprint, or historical details based only on AI images. Maintain a recognizable real façade and reference photographs; the older concept alternatives are stylized studies, not proof of architectural geometry. Keep the real sign; remove the large artificial English ground name. No invented umbrellas/terrace seating. Preserve actual bike parking and entrance clearance. Final degree of curvature is pending visual approval against photos and gameplay view.

Repo's factual photo links (recorded in `docs/design/VERIFICATION.md`, not independently revalidated in this review):
- University exterior: https://www.tsinghua.edu.cn/__local/E/F2/39/31CF8CF6D736EEE08D7FC4D85F9_B14674D7_23CC0.png
- Entrance photo: https://aos-comment.amap.com/B0FFF4NS7W/comment/content_media_external_file_23739_ss__1755764776261_20265383.jpg

### 06C · Other landmarks and scenery

Preserve Sixth Teaching Building, C Building facing its nearby field and plaza, organized bicycles, the existing campus library, Auditorium, Second Gate and both canteens. Basketball courts are on **rider-right** in Lunch Frenzy. Keep recognizable landmark massing and road relationships, with dense dormitory blocks, connected curbs and sidewalks, hedges, layered vegetation, road paint and pedestrian crossings. Do not randomly change route or move landmarks just for aesthetic reasons.

Remove artificial location labels attached to road/ground/field/roofs (e.g. QINGFEN CANTEEN, ZIJING FIELD, COURTS, C BUILDING, ZIJING CANTEEN). Preserve authentic architectural signs (notably 紫荆园), appropriate vehicle livery, HUD destination and genuine safety/traffic instructions. Treat ambiguous real building letter markings separately from debug text; do not delete authentic signage simply because it is text. In the code, `groundName()` calls need classification rather than a blanket removal of every word.

## 07 · Mission and route lock (do not reopen)

| | Late for Linear Algebra! | Lunch Frenzy |
|---|---|---|
| Difficulty | NORMAL | HARD / Relentless Challenge |
| Initial availability | Unlocked | Locked until successful Algebra completion |
| Deadline | 55 seconds | 65 seconds |
| Goal | Sixth Teaching Building | Zijing Canteen at 228 m |
| Failure | Existing three-collision / timeout rules | Three ordinary collisions, timeout, or immediate car/shuttle crash |
| Shared | Controls, model identity, delivery FX, UI design, scoring/record logic | Same shared systems, more intense traffic and overlapping calls |

Lunch route is fixed by the latest addendum, not the earlier “end-on T” alternatives:

| Distance | Feature |
|---|---|
| Start onward | Dense deterministic traffic; continuous challenge |
| 44 m | Existing scripted delivery merge; NOT an additional T-junction |
| 84 m | Side-arm T-junction, branches rider-left |
| 128 / 132 / 136 m | Three stationary bikes in recessed rider-left bay, outside the riding corridor, shallow curb and stands, continuous walking path |
| 156 m | Raised segmented yellow-black speed bump |
| 172 m | Side-arm T-junction, branches rider-right |
| 190 m | Second raised segmented speed bump |
| 205 m | Four-way intersection, busy crossing/turning waves |
| 228 m | Canteen, straight ahead, existing parking and walk sequence |

Exactly two side-arm T-junctions plus a final four-way. No required turn. Maintain deterministic, learnable combined congestion (layered avenue traffic, complex crossing/turning/merging, cars, shuttles, cyclists, delivery riders and pedestrians). The final intersection can be most intense but the whole mission stays hard. Natural narrow, physically passable gaps; no forced complete blockade or artificial safe-lane highlighting, arrows or glowing escape guides. Validate the gap with actual collision widths, steering and reproducible playthroughs. Never increase density just to match a crowded concept poster if that removes all feasible paths.

## 08 · Motion and effects — shared language, mission-specific intensity

The older visual approval board is particularly useful here: chunky diagonal comic letters, thick cream outline, purple shadow/extrusion, starburst/speed rays, strong contact flashes, dust and visible bicycle movement. Keep that energy with procedural primitives, not a flat ellipse enclosing plain text. All durations below that are not already accepted are **proposed initial tuning**, to be judged in short gameplay clips.

### 08A · Delivery dashes (both missions)

Use the same visual system for actual acceleration/overtaking in both modes. Delivery rider closes on a slower rider, checks/uses an available gap, visibly shifts laterally and surges past, then settles. Show **both** conspicuous tapered speed streaks and distinct cream/pale-gold dust puffs trailing the rear tire. Dust stays behind in world space, expands and dissipates; streaks align with actual heading and direction, including turns. Proposed target: 3–5 tapered contrasting lines, short ~0.4–0.6 s dash persistence, a small chain of fading puffs ~0.5–0.8 s. Make them visible at gameplay scale, not merely in tutorial. No permanent speed lines or automatic effects disconnected from a dash. Keep the traffic schedule deterministic and the actual geometry and controls fair.

### 08B · HONK/RING classification and comic callouts

- **Delivery e-bikes, cars and campus shuttles: HONK! HONK!**
- **Ordinary bicycles: RING! RING!**
- Pedestrians/parked bikes do not emit either merely by existing. All calls correspond to live traffic events and are controlled by a cooldown. No actual audio addition (silent game).
- The existing approved 2–3 s lifetime applies to the deliberately disruptive Lunch traffic effects: quick scale-in, visible shake, fade-out, simultaneous overlapping effects (can obscure road and HUD). Preserve source association; no random screen noise. Linear Algebra can share the classification and visual vocabulary without adopting Lunch's relentless overlay density. Whether normal-mode calls should occur at the same frequency remains open; do not change the difficulty to make both modes identical.
- Proposed visual treatment: HONK = large hot pink/coral text with cream outline, dark purple depth, gold angular burst and few motion rays; RING = lavender/purple text with cream outline, darker depth and lighter bell-like/rounded bursts or small sparkle. Impact = gold/cream angular starburst; `!!!` = hot pink with cream outline, quick bounce. Do not use identical oval backgrounds for all effects.
- Proposed sizing at 1280×720: HONK ~48–64 px glyph height, RING ~38–50 px, contact word ~40–56 px, `!!!` ~32–40 px. Tilt and stagger the repeated words; keep readable outlines and purposeful animation. These are visual targets, not exact locked dimensions.

### 08C · Ordinary surviving collision (both missions)

Approved: meaningful knockback/tumble, brief impact freeze, camera shake, heart deduction once per collision, then automatic recovery if hearts remain. The current code produces a small oscillatory lean and a brief reaction; improve the sense of motion, not simply the size of the warning.

Proposed storyboard: (1) contact ~0–0.10 s, brief freeze and bright starburst at actual contact; (2) ~0.10–0.38 s, visible sideways knockback and bike tilt, dust/short rays, stronger decaying camera shake; (3) ~0.38–0.75 s, wobble or clear tumble, exaggerated but non-graphic; (4) ~0.75–1.0 s, regain riding posture and control automatically. Ensure the animation does not deduct additional hearts or produce a misleading collision location. Preserve fair protection/recovery and existing rules unless separately reviewed. Third ordinary hit gives dramatic final fall then result.

### 08D · Fatal vehicle collision (Lunch)

A car or shuttle hit immediately ends the run regardless of hearts. Show stronger initial impact, separated bicycle/rider fall at actual collision point, ambulance arrives, takes Mochi away, then failure result. Traffic continues moving while the mission clock/player gameplay are ended. Existing 4–6 s crash/rescue target stays; no hospital-bed scene in initial scope (later addendum supersedes earlier artwork). Keep non-graphic toy-like style. Do not replace rescue with a static message or respawn. Optional siren lettering only as a visual rescue cue if reviewed, not audio.

### 08E · Speed bump (Lunch only)

Both raised segmented bumps (156/190 m) retain approved smooth speed-scaled penalty: negligible at ≤18 km/h; interpolate progressively through 18–36 km/h to about 35% immediate slowdown at 36 km/h, no heart loss. Preserve the tuning target while assessing feel. Proposed storyboard: at high speed, clearly visible front-wheel rise, full bike airborne silhouette, separated ground shadow, emphatic `!!!`, landing dust and short bike/body squash or wobble. At low speed, small bounce and minimal reaction. The goal is visibly dramatic from the actual top-down camera, not a text-only cue. Exact jump amplitude, durations and dust sizes remain tuning parameters; no new bumps in Algebra.

## 09 · Current baseline findings and review evidence

These are observed defects or mismatches, not claims of missing entire features. Source inspection at the pinned commit plus the user's screenshot and 2:24 recording review show:

| Concern | Baseline source location / evidence | Target |
|---|---|---|
| Title looks like generic settings dialog | `src/main.cpp` title branch calls `menu()`; shared mint header | Dedicated title composition |
| Over-rounded panels and uniform fills | `include/ArcadeUi.h` `arcadePanel`, `arcadeButton`; `drawCards` | Distinct geometry, readable hierarchy and feedback |
| Tutorial presentation | `Renderer::drawTrafficGuide` uses shared actors but tiny previews and overlapping delivery demonstration | Same models, clearer layout and actual effects |
| Environmental labels | `Renderer.cpp` `groundName()` calls | Hide artificial labels; preserve meaningful signs |
| Canteen too boxy | `lunchCanteen()` quadratic wings and rectangular center; current arrival thumbnail/screenshot | Pronounced coherent rounded footprint |
| Sparse canopy | `plantedTree` / `plantedFrontage`, screenshots | Wider crowns, continuous rhythm and visible shade |
| E-bike RING error | `Simulation::updateTrafficCall`: horn only `vehicle != Vehicle::None` | Delivery classified as horn |
| Delivery FX disparity | Delivery burst/dust updates gated to Lunch in `Simulation.cpp` | Both modes use same actual dash/dust system |
| Plain comic FX | `Renderer::drawTrafficCalls` ellipse background and ordinary text | Layered comic burst graphic language |
| Collision / bump visual drama | `CollisionAnimation`, `bumpLift`, `bumpLean`, `crashScene`; user recording | Visually stronger staged animation, preserve rules |

The repository implementation audit marks many features complete. That is not evidence that they meet the requested aesthetic. The user's recording and screenshots are baseline evidence, not new concepts. This review did not run/compile the Mac executable. Video cannot independently establish the presence of every short effect, and the recording had no audio track. The implementation audit's build-directory image links are not available here as actual rendered evidence. Validate visually with fresh local captures rather than assuming code existence equals visual fidelity.

## 10 · Visual review gates (not implementation instructions)

Future reviews should compare the same logical resolution (ideally 1280×720), camera, route location and scenario. Use real screenshots for static screens and short clips or sequential frames for motion. A pretty AI image is a design target only; it cannot prove a rendered result or exact code geometry.

- V1 UI identity: title normal/hover/pressed, menu keyboard selection, mission card normal/hover/locked, correct readability and palette.
- V2 full screen family: introductions, all six tutorial pages, records/reset confirmation, pause, success/failure results, HUD. Confirm navigation, model consistency, score hierarchy and actual record values.
- V3 campus: canopy on both missions, road/sidewalk visibility and shade, C Building/field/courts, canteen approach and arrival plus thumbnail, no artificial labels, junctions and bay unchanged.
- V4 motion: delivery dashes with **both** streaks and dust in each mission; correct HONK/RING source; overlap in Lunch; surviving collision, third hit, fatal vehicle and ambulance; fast and slow bump traversal. Check game logic and visuals separately.
- V5 regression: local builds/test evidence on available Intel macOS and Windows hosts, full playthrough of both missions, unlock/reset/persistence, no new regressions, deterministic passable traffic, and frame performance. No claims of platform verification without running it.

## 11 · Reference archive and precedence

The accompanying `archive/concepts/` contains 25 earlier generated concept images; `archive/inspiration/` contains seven user-provided game UI references. `baseline/` contains current screenshots and a gameplay recording contact sheet (not the full video). `CONCEPT_INDEX.md` maps the numbered images to topics and superseded details.

**Precedence:** latest explicit user decisions > approved repository addendum > approved consolidated specification and earlier visual identity > accepted-in-principle design directions > proposed measurements and new concept sheets > historical alternatives. A generated “APPROVED” caption is not independent authorization. The old boards sometimes include wrong mascot anatomy, inaccurate architecture, early junction alternatives, invented decorations, and hospital scenes; copy their visual language only where it matches the written design lock. No choice is reopened merely because it appears in an old image.

### New draft boards (V01–V04)

The `drafts/` folder contains four new generated visual studies. V01 is the focused component/style sheet; V02–V04 overlap as integrated design boards. These are **not approved**. Some generated images introduce human-like characters, incorrect palette codes, different mission labels and a lower gameplay camera; none of those deviations changes the written reference. Use these for logo, layout, color-role, canopy and comic-effect inspiration only. A dedicated architecture comparison against real photographs and a frame-by-frame effects storyboard remain useful review steps. See [draft notes](drafts/README.md).

### Decision log

| ID | Status | Decision |
|---|---|---|
| D01 | Approved | Pastel low-poly, silent campus arcade, all-lavender Mochi, established gameplay camera and controls |
| D02 | Approved | Two missions, normal/hard, success-only unlock; score-primary records and reset/relock |
| D03 | Approved | Layout B: left T at 84 m, right T at 172 m, four-way at 205 m, destination 228 m; recessed left bay, two bumps |
| D04 | Approved | Relentless deterministic congestion with natural passable gaps; no highlighted routes |
| D05 | Approved | Delivery effects: dust and streaks; correct HONK for e-bikes/cars/shuttles, RING for ordinary bicycles; both missions share delivery FX |
| D06 | Approved | Progressive bumps, dramatic collisions, fatal car/shuttle, ambulance at crash site, moving traffic, no initial hospital scene |
| D07 | Approved | Preserve original palette; remove artificial environmental labels; stronger rounded Zijing silhouette, canopy and shading |
| D08 | Accepted in principle | All eight visual correction areas: title, UI, mission screens, tutorial/records/results, environment, comic FX, delivery, collision/bump |
| D09 | Proposed | Exact layout metrics, role-based color treatment, title composition, comic typography/animation values, canopy dimensions and canteen curvature |
| D10 | Pending | Final approval of new concept sheets and runtime visual comparisons; normal-mode traffic-call frequency; any new assets/optional additions |

### Source documents

- [Consolidated specification](https://github.com/alisjane/TsinghuaBikeRush/blob/823f1ee431093cb2b707d416d6dd3042c13c9b2e/docs/design/CONSOLIDATED_SPECIFICATION.md)
- [Approved additional design details](https://github.com/alisjane/TsinghuaBikeRush/blob/823f1ee431093cb2b707d416d6dd3042c13c9b2e/docs/design/ADDITIONAL_DESIGN_DETAILS.md)
- [Earlier visual specification](https://github.com/alisjane/TsinghuaBikeRush/blob/823f1ee431093cb2b707d416d6dd3042c13c9b2e/VISUAL_SPEC.md)
- [Design lock](https://github.com/alisjane/TsinghuaBikeRush/blob/823f1ee431093cb2b707d416d6dd3042c13c9b2e/DESIGN_LOCK.md)
- [Implementation audit](https://github.com/alisjane/TsinghuaBikeRush/blob/823f1ee431093cb2b707d416d6dd3042c13c9b2e/docs/design/IMPLEMENTATION_AUDIT.md)
- [Pinned source tree](https://github.com/alisjane/TsinghuaBikeRush/tree/823f1ee431093cb2b707d416d6dd3042c13c9b2e)

**Authorization boundary:** This reference contains no Codex implementation prompt. It does not authorize repository changes, new gameplay features, or treating proposed detailed visual choices as final. The next step is batch visual concept review and explicit confirmation.


## 12 · Revision 1.1 — Cozy Campus Arcade visual review (13 December 2026)

### Decision history and status

| ID | Status | Decision |
|---|---|---|
| D11 | User feedback / authoritative direction | Keep existing pastel palette; improve readability and fun with good web-design hierarchy. Do not shift to darker or different palettes. |
| D12 | User feedback / authoritative direction | Current UI styling and recent pixel-heavy concept treatment are unsatisfactory. Take stronger inspiration from Animal Crossing, Crossy Road and Kirby's Dream Buffet, including the seven original supplied game UI screenshots. |
| D13 | Draft, not approved | Cozy Campus Arcade: layered soft logo, compact toy-like controls, ribbons, varied screen compositions, friendly rounded headline typography, readable body text, clear selected marker. Latest V05 title/mission study is an exploratory visual, not a final target. |
| D14 | Open | Confirm whether to retain the existing pixel font for timer, score, rank and/or body text versus introduce a bundled or original rounded display treatment. Do not introduce font dependencies or copy proprietary game UI assets without approval. |
| D15 | Open | Approve title and mission-select composition together; then review remaining screen family and action/architecture studies in batches. |

The eight accepted-in-principle design areas remain in scope. The new styling direction does not reopen gameplay decisions. The earlier design board V01 is useful only as a historical component study; it is no longer the leading visual target. Preserve all previously approved palette tokens, mission data, camera, lavender pebble anatomy, route and behavior. No implementation or Codex prompt authorized.

### Original inspiration evidence

The seven supplied game UI screenshots remain indexed in `archive/inspiration/`; the contact sheet is `archive/original-game-ui-references.jpg`. Observed principles, not copied assets:

- IMG_9040: dominant illustrated mode tiles, color-coded banners, one unmistakable selection state, hierarchy through size and image rather than dense text.
- IMG_9052: a themed menu framed as a physical object with a decorative ribbon and very readable interior.
- IMG_9053: angled, layered action tabs and one emphatic selected item, with character as a visual accent.
- IMG_9054: a large controls diagram with short labeled callouts and strong directional navigation.
- IMG_9055: one decisive confirmation action, secondary context visually subdued.
- IMG_9056: asymmetric composition, compact action column and large character illustration.
- IMG_9057: celebratory result scene with prominent character and separately grouped achievements.

Animal Crossing inspires friendly, relaxed text/surface treatment; Crossy Road inspires unobstructed readable miniature gameplay; Kirby inspires playful, dimensional controls and strong graphic selection feedback. Use these as design principles, not source assets or exact interface clones.

### V05 — revised title and mission selection study

See `drafts/V05-cozy-campus-title-and-missions.png`. It uses a large dimensional wordmark, ribbon tagline, right-side stack of actions, and two illustrated mission tiles. Retain the selected-star motif as a candidate, not a mandatory new decoration. The low-angle scene is a title-screen illustration; it is not a replacement for the approved ~65-degree gameplay camera. The two stacked compositions are a comparison sheet, not two actual full-size screen captures; the cropped Back control must be fully visible in the real layout. Decorative flowers, banners and architectural additions are optional concepts only; no invented decorations or extra world objects are approved. Canteen artwork is not factual architectural evidence. The image's typography, colors, rounded geometry, mascot and scale are illustrative; the locked written requirements take precedence.

### Proposed shared screen plan — review as one batch

| Screen | Proposed composition | Non-negotiable / acceptance |
|---|---|---|
| Title | Upper-left/center two-line chunky custom wordmark and small tagline ribbon; four compact action buttons at right; original Mochi and live campus remain visible. | No giant cream modal or ordinary mint title strip. All four existing actions, clear mouse/keyboard states, no new menus. Actual title camera can differ from gameplay only if visually approved. |
| Mission selection | Centered heading; two balanced destination tiles with small-radius or softly clipped corners, cream content surfaces, lavender/mint accent ribbons, actual miniatures, destination, timer, one difficulty badge each. | NORMAL only on Algebra; HARD only on Lunch; locked state clearly communicated, selected card distinct from hover; Back fully visible; no changing mechanics. |
| Mission briefing | Mission ribbon + destination miniature, one concise story, stacked icon-led destination/time/failure rules; large Start Ride, quieter Back. | Title and objectives above primary action; preserve 55 s / 65 s and existing story; no oversized empty rectangle. |
| Tutorial | Six existing pages with clear controls diagrams or large actual in-game character/vehicle models, short captions, visible page indicator, consistent Back/Menu/Next. | Match actual model colors, proportions, accessories and events; demonstrate delivery HONK/dash/dust, ordinary RING, collision risks and fast/slow bumps without inventing rules. |
| Pause | Compact floating group; Resume primary, Retry and Menu secondary; game remains visible but paused. | Same input/hit areas and focus states; no new settings. |
| Records | Two established horizontal mission cards: miniature on left, mission and high score centrally, large rank on right, best time secondary. | Preserve recorded values, unlock/reset confirmation and backward-compatible data. No false high-score announcements. |
| Results | Large dimensional rank and concise success/failure headline; grouped score, time, hearts and point breakdown; visible campus/Mochi where feasible; Retry/Menu controls. | Preserve actual results and parking/rescue sequences. Glistening NEW RECORD only for successful new high score; no celebratory false failure. |
| HUD | Keep mission/progress and score at upper left, timer top center, speed/hearts/pause upper right. Compact, neutral readable surfaces and intentional color roles. | No new obstruction outside approved Lunch comic effects. Keep score distinct from an action button. |

### Proposed interaction grammar

- One clear primary action per screen; keyboard focus is a visible marker/border, not a permanent hover state. Hover adds a tiny lift and a clear visual change, pressed compresses the depth, disabled/locked stays readable without implying activation. Keep input geometry and visual bounds aligned. Candidate timings and measurements from Section 03 remain review targets, not locked constants.
- Use one decorative motif per focal element (e.g. small star/shine/ribbon) rather than repeated borders and every surface having a highlight. Favor readable original iconography. Color is supplemental, not the sole distinction between NORMAL/HARD or selection states.
- Candidate typography: friendly rounded display treatment for headings/logo, clean readable supporting labels; retain pixel-like numerals and rank treatment if approved. Exact font family, glyph metrics, distribution/licensing and whether to keep the built-in font remain open. Existing color constants, not image-generated color codes, remain authoritative.

### Next review gates

1. Confirm V05 composition and a coherent typography direction; review the briefing/tutorial/pause/records/results as one batch rather than one tiny decision at a time.
2. Separate world review: exact Zijing curved footprint using real photographs; broad tree crowns and shade at the actual 65-degree camera; remove artificial labels, preserve authentic signs; keep road geometry and arrival unchanged.
3. Separate motion review: comic bursts with distinct silhouettes; delivery streaks and persistent dust in both missions, correct HONK/RING attribution; dramatic non-graphic collision, recovery, ambulance and speed-bump keyframes; preserve existing rules and approved tuning.
4. After final design approval only: consolidate one authoritative specification; implementation in staged passes with actual fixed-view runtime captures and tests. Capture design discrepancies as outstanding, not implemented just because functions exist.

### Record storage and audit trail

- GitHub reference source remains pinned to `corrective/two-mission` at `823f1ee431093cb2b707d416d6dd3042c13c9b2e`. A read of the branch head on 13 December confirmed it had not moved from the earlier inspected commit.
- Attempted to create a dedicated `design/visual-review` branch to maintain a separate documentation history; GitHub rejected the request with 403 `Resource not accessible by integration`. No branch or repository file was created. Do not claim GitHub is synchronized. This revision is saved as a downloadable Markdown document and visual archive. Keep a local copy alongside the project and, when authorized, a docs-only copy in `docs/design/` for Codex to read. The next design review should cite TBR-DR-01 revision 1.1 or its later successor.
- No code changed, no implementation prompt issued, no permanent project-memory update claimed. The user has requested ongoing records; update the document at each significant design decision, append dated IDs and reference images, and never convert draft concept choices into approvals silently.
