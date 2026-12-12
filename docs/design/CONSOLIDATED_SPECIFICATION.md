# Tsinghua Bike Rush — Consolidated Design Specification

> Historical baseline. Use the [approved Revision 2.0](TBR-DR-01_Final/DESIGN_REFERENCE.md) and its [runtime register](TBR-DR-01_Runtime.md) for current requirements and evidence.


**Project:** Tsinghua Bike Rush

**Technology:** C++17, Raylib 5.5

**Status:** Approved design. Implementation was authorized in the follow-up after design review.

**Reference:** Existing project, including the inspected commit `4e3566d`

## 1. Overall creative direction

Tsinghua Bike Rush is a colorful, dramatic campus cycling game combining:

- A pastel, low-poly 3D campus diorama.
- Bold, pixel-arcade-inspired typography and HUD elements.
- Recognizable Tsinghua University landmarks.
- Exaggerated comic reactions, motion effects, and traffic chaos.
- Deterministic, learnable gameplay rather than random obstacles.

The visual style should feel lively and polished without losing the readability of the road, cyclists, buildings, and destination.

The goal is to improve the existing game, **not replace its structure or rebuild it from scratch**.

## 2. Mission structure and progression

### Mission 1 — Late for Linear Algebra!

- Available immediately.
- Story: Mochi overslept and is rushing to class.
- Destination: Sixth Teaching Building.
- Completing the mission successfully unlocks Lunch Frenzy.
- Merely starting, attempting, or failing this mission does not unlock Lunch Frenzy.

### Mission 2 — Lunch Frenzy

- Initially locked.
- Unlocks only after a successful completion of Late for Linear Algebra.
- Destination: Zijing Canteen (紫荆园).
- Designated as the hardest mission.
- Difficulty profile: **Relentless Challenge**, with substantial pressure throughout the route rather than a mostly easy ride followed by one difficult obstacle.

The existing mission objectives, time limits, and completion flow should be preserved unless a specific change is required by an approved feature.

### Mission selection

- Use a clear arcade-style mission selection interface.
- Include the heading **SELECT YOUR DIFFICULTY**.
- Show NORMAL and HARD difficulty labels.
- Represent missions with recognizable destination models or icons.
- Communicate Lunch Frenzy's locked state and unlocking requirement.

## 3. Campus environment and visual identity

### General environment

- Tall, shady trees on both sides of major campus roads.
- Continuous sidewalks, hedges, lane markings, and recognizable road boundaries.
- Dense but coherent campus surroundings.
- Distinctive landmarks rather than generic interchangeable buildings.
- Buildings, roadside objects, and scenery must not unintentionally obstruct the playable road.

### Teaching area

- Sixth Teaching Building remains a recognizable destination.
- The C Building area should include the adjacent field, plaza, and organized bicycle parking.
- Preserve the intended relationship between buildings, sidewalks, and the road.

### Lunch Frenzy environment

- Include the basketball courts along the route.
- Maintain a tree-lined campus avenue.
- Include dense student dormitories near Zijing Canteen.
- Zijing Canteen should resemble the actual **紫荆园**, especially its broad curved architectural wings, central glazed area, and identifiable signage.
- Do not substitute an unrelated generic cafeteria.
- Keep the canteen plaza relatively simple: a few students, orderly bicycle parking, and a clear view of the building.
- Avoid unnecessary decorative clutter such as invented café terraces or umbrella seating.

## 4. Lunch Frenzy route geometry

**Approved route length and reference positions:** 228 m total, based on the current route definition.

| Position | Design |
|---|---|
| Start–84 m | Dense avenue traffic, including cyclists and delivery riders |
| 84 m | First side-arm T-junction |
| 128–136 m | Recessed roadside bicycle parking bay |
| 156 m | First raised speed bump |
| 172 m | Second side-arm T-junction |
| 190 m | Second raised speed bump |
| 205 m | Major four-way intersection |
| 228 m | Zijing Canteen and existing arrival sequence |

### Junction requirements

- Exactly **two side-arm T-junctions** along Lunch Frenzy.
- One branches to the left and the other to the right.
- They occur at **84 m and 172 m**.
- Mochi continues straight through both.
- The final junction at **205 m is a four-way intersection**, not an end-on T-junction.
- Mochi continues straight through the final intersection toward Zijing Canteen.
- No mandatory turn or branching player route is required.

All junctions must have visually coherent road connections, curbs, stop lines, and appropriate pedestrian crossings.

**Not yet fixed:** Which of the two T-junctions branches left versus right. The reviewed Layout B illustration showed left at 84 m and right at 172 m, but that orientation has not been explicitly approved.

## 5. Traffic and difficulty

### Overall traffic behavior

Lunch Frenzy uses **combined congestion**:

- Layered traffic on the avenues.
- More complicated crossing, merging, and turning traffic at junctions.
- Cyclists, delivery e-bikes, pedestrians, cars, and campus shuttle buses.
- Frequent overlapping encounters across early, middle, and late sections.

Traffic should be dense and visually chaotic without becoming mechanically impossible.

### Determinism

- Use fixed, reproducible traffic patterns.
- Replaying the same mission should allow players to learn obstacle timing and movement.
- Avoid uncontrolled randomness that changes the intended difficulty from one attempt to another.
- Traffic waves can repeat in predictable cycles.

### Narrow escape gaps

- Congestion must leave **narrow but physically passable gaps**.
- Skilled players should be able to navigate without being forced to wait for an entire traffic jam to clear.
- Do not add glowing lanes, arrows, highlighted escape routes, or other artificial gap indicators.
- Rely on natural vehicle spacing, road geometry, and motion.
- Collision boundaries must match visible objects closely enough to make successful weaving fair.

### Junction traffic

- Multiple vehicles and cyclists may cross or turn simultaneously.
- Include both lateral and diagonal movements.
- Allow delivery riders to merge into traffic.
- Include pedestrians using zebra crossings.
- Traffic waves should provide recurring opportunities for the player to proceed.
- The final intersection should feel especially busy, but the entire route remains challenging.

### Delivery riders

Delivery riders should be distinctly more aggressive than ordinary cyclists.

- Overtake slower bicycles.
- Change position assertively.
- Use visible speed streaks and dust puffs.
- Have a recognizable delivery e-bike or motorcycle-like appearance.
- Use consistent visual designs in gameplay and the tutorial.

## 6. Recessed bicycle parking bay

The three stationary bicycles currently positioned around **128 m, 132 m, and 136 m** should no longer appear as unexplained obstacles in the riding corridor.

Approved replacement:

- A clearly defined, recessed roadside parking bay.
- Organized bicycles parked together.
- Physical separation from the through-riding lane.
- Road width and escape gaps remain usable.
- The bay should feel like part of the campus, not a randomly placed obstacle cluster.

**Still open:** Exact side of the road, bay dimensions, and decorative details. These are layout refinements rather than reasons to reopen the overall design.

This roadside bay is separate from the bicycle parking already associated with the final canteen arrival.

## 7. Speed bumps

Lunch Frenzy includes raised speed bumps at **156 m and 190 m**.

### Visual behavior

- Raised, segmented yellow-and-black surfaces.
- Clearly recognizable before contact.
- Mochi visibly jumps when riding over a bump.
- Show an exaggerated surprised reaction, including comic `!!!`.
- Use a short landing or wobble animation.

### Gameplay behavior

- **Progressive penalty based on speed**, not fixed discrete thresholds.
- At low speed: a small bounce and minimal slowdown.
- At higher speed: a stronger jump and substantial slowdown.
- The penalty increases smoothly as speed increases.
- Speed bumps do **not** remove hearts.

The exact mathematical penalty curve and animation magnitude are tuning parameters, not yet approved numerical values.

## 8. Honking, bicycle bells, and comic overlays

### Triggering

- Car and shuttle honks originate from actual vehicles.
- Bicycle bells originate from actual cyclists.
- Do not generate arbitrary continuous honking disconnected from traffic.
- Multiple vehicles may trigger effects at the same time.

### Presentation

- Large comic `HONK! HONK!` and `RING! RING!` lettering.
- Long-lasting effects.
- Shaking, animated, overlapping text.
- Intentionally obstructs portions of the roadway.
- **May also obscure the HUD**, including timer, score, speed, and hearts.

This temporary loss of visibility is an intentional part of Lunch Frenzy's difficulty.

The effect should remain associated with the traffic events that caused it. Exact durations, text sizes, and motion patterns require gameplay tuning.

## 9. Collisions and failure sequences

### Surviving ordinary collisions

- Stronger knockback and tumbling than the current presentation.
- Brief impact freeze and camera shake.
- More dramatic stumble or wobble animation.
- If Mochi still has hearts remaining, recovery happens automatically.
- The player should not need a separate manual recovery action.

### Cars and shuttle buses

A collision with a car or campus shuttle is immediately fatal to the current run, regardless of remaining hearts.

Required sequence:

1. Mochi is struck and visibly tumbles or falls.
2. The game communicates a serious crash.
3. An ambulance arrives at the **actual crash location**.
4. Mochi is taken away.
5. The run ends in a clear failure result.

**Traffic must continue moving during the crash and ambulance sequence.** The entire scene should not freeze while other vehicles wait.

A short hospital-bed result scene is an optional enhancement, not a mandatory feature if it would require disproportionate additional code.

### Failure presentation

- Clear, dramatic failure screen.
- Prominent rank or result grade.
- Consistent arcade visual language.
- Appropriate navigation to retry or return to the menu.

## 10. Scoring, ranks, and records

### Scoring

- Score is a primary measure of performance.
- Reward skilled riding and successful mission completion.
- Preserve relevant existing score and combo mechanics where compatible.
- Results should feature a large rank with clear visual emphasis and shadowing.

### Records screen

Approved design: **B-leaning hybrid horizontal cards**.

Each mission has a card featuring:

- A miniature model or recognizable image of its destination.
- A large rank letter.
- A prominent **high score**, the primary record.
- Best completion time as a secondary record.

### New records

- Show a small, glistening **NEW RECORD** announcement when a successful run establishes a new high score.
- Best-time achievements can be communicated separately.
- Failed attempts should not incorrectly receive successful-completion record announcements.

### Persistence and migration

- Preserve previously saved best times where possible.
- Extend the existing record format to store high scores and relevant progression data.
- Support backward-compatible loading of older record files.
- Avoid silently discarding existing user records.

### Reset Records

Include a Reset Records action with explicit confirmation.

Confirmation must explain that resetting:

- Clears both missions' high scores.
- Clears both missions' best times.
- **Relocks Lunch Frenzy.**

No reset occurs without confirmation.

## 11. Menus, tutorial, and HUD

### Title screen

- Living campus diorama.
- Slow camera motion.
- Prominent arcade-style game logo.
- Correct, consistent button normal and hover states.

### Tutorial

- Clear rider and obstacle cards.
- Include aggressive delivery riders.
- Include cars and campus shuttle buses.
- Include speed bumps and their speed-dependent consequences.
- Keep the tutorial's vehicle appearances consistent with gameplay.

### Navigation

Use consistent controls and placement for:

- `‹ BACK`
- `MENU` with a house icon
- `NEXT ›`

### HUD and pause

- Preserve the existing HUD's general structure unless an approved feature requires a targeted change.
- Keep score prominent and visually separate from purple action buttons.
- Match the pause screen to the pixel-arcade style.
- Allow the approved comic traffic effects to overlap the HUD.

### Settings

Do not invent or add new settings features until their design has been reviewed.

## 12. Arrival at Zijing Canteen

**Preserve the existing Lunch Frenzy parking and arrival sequence.**

Do not replace it with an unrelated ending or request a new screenshot as a prerequisite.

The arrival should still clearly communicate that Mochi has reached Zijing Canteen, with the building visible and the final parking action intact.

## 13. Technical and project constraints

- Keep C++17 and Raylib 5.5.
- Preserve compatibility with the existing macOS and Windows development workflow.
- Prefer targeted changes to existing systems over unnecessary architectural rewrites.
- Maintain the existing mission framework and scene structure.
- Keep traffic deterministic and inexpensive enough for smooth rendering.
- Do not accidentally alter the Late for Linear Algebra route while improving Lunch Frenzy.
- Preserve unrelated working features.
- Do not replace existing assets or mechanics merely because an alternative is easier to implement.

## 14. Verification and acceptance criteria

Before any implementation can be considered complete, verify the following:

### Route and traffic

- Two distinct side-arm T-junctions appear at 84 m and 172 m.
- They branch from opposite sides of the road.
- The final junction at 205 m is a true four-way intersection.
- Mochi can travel straight to Zijing Canteen.
- Appropriate zebra crossings and road markings are visible.
- Traffic occupies the early, middle, and final route sections.
- Repeated runs produce consistent traffic patterns.
- Congestion always provides a feasible route through.
- No artificial escape-gap highlighting is present.
- Aggressive delivery overtaking and its visual effects work.

### Obstacles and collisions

- Parked bicycles are outside the active riding corridor.
- Both speed bumps produce speed-dependent penalties without heart loss.
- Ordinary surviving collisions lead to automatic recovery.
- Car and shuttle collisions immediately end the run.
- Ambulance arrival is tied to the collision location.
- Other traffic remains active during the crash sequence.

### UI and progression

- Lunch Frenzy unlocks only after a successful first mission.
- Records prioritize high score over best time.
- New-record announcements follow the intended rules.
- Older record data can still be loaded.
- Reset Records clears both missions and relocks Lunch Frenzy.
- Tutorial models and labels match gameplay.
- Title, hover, pause, and navigation UI are visually consistent.
- The existing canteen parking sequence remains functional.

### Build and regression

- Compile and run on the project's supported environments.
- Check both missions from start to finish.
- Verify normal completion, timeout, surviving collision, fatal collision, retry, and menu return.
- Check that no unrelated gameplay or UI functionality regresses.

## 15. Open details — not approved yet

The following are intentionally **not silently decided** by this specification:

1. Whether the 84 m junction branches left and the 172 m junction branches right, or vice versa.
2. The exact side, size, and decorative treatment of the recessed bicycle bay.
3. Numerical traffic spacing, speed, timing, and collision tolerances.
4. The precise speed-bump penalty curve and jump amplitude.
5. Exact comic-overlay durations, sizes, and animation trajectories.
6. The optional hospital-bed result scene.
7. Any new settings or additional features not described above.

These should be handled as explicit design refinements or implementation-tuning decisions, not assumed approvals for unrelated changes.

---

## 16. Authorization boundary

This document consolidates design decisions and identifies outstanding details.

**It does not authorize:**

- Modifying repository files.
- Implementing any feature.
- Generating or sending a Codex implementation prompt.
- Making unapproved gameplay or visual decisions.

Implementation requires a separate, explicit authorization after specification review.

## 17. Approved additional design details

The approved addendum resolves the junction orientations and parking-bay side in Section 15, sets the initial tuning targets, and defines the initial failure sequence. Exact traffic spacing, collision tolerances, jump amplitude, and other presentation parameters are validated in playtesting within the approved design. [Additional design details](ADDITIONAL_DESIGN_DETAILS.md)


## Clarifications on earlier approved visual requirements

### Zijing Canteen architectural fidelity

Base Zijing Canteen on the real Tsinghua University 紫荆园 building. Preserve the distinctive curved wings and central glazed entrance and façade. Include identifiable 紫荆园 signage and make the curved silhouette recognizable from the actual gameplay camera. Surround the canteen with dense dormitories and keep the immediate entrance plaza simple and uncluttered. Use real architectural reference images as factual sources for model refinement.

### Delivery-rider behavior and visual effects

Delivery riders overtaking slower cyclists should visibly behave more aggressively than ordinary riders. Use a distinctive delivery e-bike or motorcycle-like model with delivery equipment. Show **both speed streaks and dust puffs** during aggressive acceleration or overtaking, and verify that both are visible in gameplay. Use the same rider appearance and visual language in the tutorial and during play.

### Campus landmarks and trees

- Keep the basketball courts on the **rider’s right** along Lunch Frenzy.
- Preserve the C Building’s relationship to the adjacent field, plaza, and organized bicycle parking.
- Line both sides of the campus avenue with very tall, shady trees. Place trunks and foliage to preserve fair riding visibility.
