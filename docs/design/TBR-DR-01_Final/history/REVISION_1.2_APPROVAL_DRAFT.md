# Tsinghua Bike Rush — TBR-DR-01 / Revision 1.2 approval draft

Date: 13 December 2026. Supplements Revision 1.1; does not replace existing approved gameplay rules. Baseline inspected: `corrective/two-mission` at `823f1ee431093cb2b707d416d6dd3042c13c9b2e`.

**Status:** All new choices below are proposals pending explicit user approval. Approval of one group does not imply approval of another. Unchecked groups remain open. No implementation or Codex implementation prompt authorized. Dimensions below use a 1280×720 logical viewport. They are candidate starting targets, not proven runtime values.

## Previously approved constraints (unchanged)

Original pastel palette and low-poly campus; lavender pebble Mochi with exactly two black dot eyes and tiny limbs; approximately 65° gameplay camera; silent game; existing controls, score/combo, saves and migration; 55-second Linear Algebra and 65-second Lunch Frenzy with success-only unlock; Lunch route left T at 84 m, left recessed parking bay 128–136 m, bumps 156/190 m, right T at 172 m, four-way at 205 m, straight canteen arrival 228 m; deterministic challenging traffic with natural passable gaps; existing arrival/parking sequences; no new settings or hospital scene. Existing mission-specific gameplay rules remain intact. Delivery e-bikes use HONK, ordinary bicycles use RING; dust and streaks must appear in both missions.

## Approval register — 13 groups

| ID | Status | Proposed decision |
|---|---|---|
| A01 | Pending | Title composition and logo |
| A02 | Pending | Typography |
| A03 | Pending | Shared UI components and states |
| A04 | Pending | Mission selection |
| A05 | Pending | Mission briefings |
| A06 | Pending | Tutorial |
| A07 | Pending | Pause and HUD |
| A08 | Pending | Records and results |
| A09 | Pending | Canteen architecture |
| A10 | Pending | Tree canopy and environment |
| A11 | Pending | Delivery and comic effects |
| A12 | Pending | Collisions and rescue |
| A13 | Pending | Speed-bump animation |

## Proposed targets

### A01 — Title composition
Large two-line rounded dimensional wordmark with cream TSINGHUA, gold BIKE RUSH, violet outline and lavender extrusion; small ribbon tagline. Live campus in a dedicated title-only camera composition; original Mochi on bike at left, four actions stacked at right. Start Game primary, How to Play, Records, Exit secondary. Logo roughly 45–55% viewport width; buttons 24–28%; no opaque full menu panel. No extra settings, no permanent new decorative props without approval. Reference V05 for composition only, not architecture or geometry.

### A02 — Typography
Friendly chunky rounded display headings, highly readable rounded body font, retain distinctive existing pixel numerals/ranks for timer, score and rank. Candidate heading 30–38 px, card title 24–28 px, body 18–20 px, small labels at least 16 px where feasible. Exact font family remains pending: compare actual font specimens and confirm licensing/bundling before selecting; no proprietary game fonts or downloaded assets automatically authorized.

### A03 — UI components
Cream #FFF8E4, violet #684EAD, ink #362C59, mint #9FE0C1, gold #FFD671, existing pastel accents. Existing world palette unchanged. Cards with 12–18 px corners, 2 px purposeful outlines, 4–6 px offset shadows, 16–24 px interior padding. Buttons toy-like with slightly rounded corners (12–16 px), depth, icon plus label; primary violet/cream text, secondary cream/ink; normal, hover (2 px lift over 120–160 ms, mint accent for secondary), keyboard selected (gold star/marker and focus outline), pressed (2–3 px compression), disabled (muted, lock and reason). Hover and keyboard focus must remain distinguishable. No giant glossy strips or repeated double borders. No required color changes to source palette. Verify contrast and hit areas.

### A04 — Mission select
Two equally sized cream destination tiles (~420×340 px, 24 px gap), restrained lavender ribbon for Algebra and mint for Lunch; actual updated 3D miniatures, one difficulty badge per mission (NORMAL mint; HARD gold), destination and timer. SELECT YOUR DIFFICULTY remains exact heading. Selected star/outline, hover lift, locked preview visible with lock/reason. Back fully visible. Preserve only two selectable campaigns.

### A05 — Briefing
Asymmetric compact illustration/mission info layout, title ribbon, existing short story, destination, time and exact failure rule. Start Ride is the dominant action near bottom, Back secondary. Use actual destination miniature; no invented story/objective. 55/65 seconds unchanged.

### A06 — Tutorial
Retain six pages and controls. Arrange large actual-model cards with brief behavior captions, actual in-game vehicle/rider model and variation, static or looping controlled examples. Delivery pass shown separately from ordinary cyclist; show dash/dust and HONK/RING classification. Controls diagrams clear; vehicle and slow/fast bump examples accurate. Back/Menu/Next plus page indicator. No newly invented mechanics, poses that misrepresent identity or tiny overlapping models.

### A07 — Pause/HUD
Compact pause menu with Resume primary, Retry/Menu secondary; no new settings; subdued background, game paused. Preserve HUD anchors: mission/progress and score upper left, outlined timer top center, speed/hearts and pause upper right. Make score an information tile, not a button. Use readable body labels and arcade numerals, retain heart animation, avoid extra obstruction except approved Lunch traffic lettering.

### A08 — Records/results
Preserve horizontal two-record-card layout: miniature left, high score center, large rank right, best time secondary. Reset confirmation explicitly names clearing scores/times and relock. Result uses large dimensional rank, grouped final score/time/hearts/breakdown, original Mochi expression via pose/eyes, compact Retry/Menu. Success gets restrained star/shine celebration, failure restrained rather than celebratory. Glistening NEW RECORD only for successful new high score. No new scoring or grade rules.

### A09 — Zijing Canteen
Strong rounded plan and cohesive sweeping glazed wings with integrated center, continuous roof edges, no generic cylinder or rectangular central roof overwhelming the silhouette. Actual photos establish architecture; draft curvature is an intentional miniature adaptation and requires overhead/approach/arrival/model-preview visual approval. Keep authentic 紫荆园 signage, dorms, sparse plaza and organized bikes; preserve route/arrival and all clearance. Do not assume exact arc radius from a concept image.

### A10 — Trees/environment
Broad mature crowns on both sides along substantial stretches of both missions, overlap longitudinally and partly toward the road; candidate trunk clearance ~4–5 m, crown diameter ~5–7 m, spacing ~5–7 m, with variations; geometry must be evaluated from actual 65° camera so roadway and hazards are visible. Use soft/dappled projected shade, not a dark solid band; consider upper crown visibility treatment only if necessary and separately approved. Remove artificial world-space labels including field, courts, canteens, and teaching labels; preserve authentic signage, functional traffic signals/markings, HUD. Basketball courts rider-right Lunch, C Building/field/plaza relationship unchanged. Do not add invented scenery.

### A11 — Delivery and comic effects
Same aggressive pass/dash feedback in both missions. Tapered motion streaks (3–5 visible behind e-bike, ~0.3–0.5 s during acceleration/pass) and pastel clustered dust left in world space (~0.6–0.9 s). Event-triggered only. HONK for delivery e-bike/car/shuttle, RING for ordinary cyclists; pedestrians do not honk/ring. Candidate effect design: HONK chunky gold with purple offset outline and jagged burst; RING mint/cream with violet outline and rippling accent; OUCH/BONK pink burst; !!! gold/pink punctuation. Keep existing ~2–3 s traffic-call duration, short pop, sustained shake, fade; Lunch may overlap both roadway and HUD; Algebra ordinary callouts should not adopt Lunch-only visual overload unless separately approved. No audio assets. Same effects in tutorial where applicable.

### A12 — Collisions/rescue
Candidate surviving-hit animation: ~0.10 s hit-stop affecting player/impact presentation, ~0.2–0.35 s camera shake and comic starburst, visible directional tumble/bike tilt (~0.25–0.45 s), automatic recovery to upright within ~0.8–1.0 s. Non-graphic toy-like movement; preserve existing heart/collision penalties and steering/gameplay behavior unless separately approved; timing targets may be visual only and tested. Fatal motor contact immediately establishes failure, larger tumble/bike fall, ambulance at actual collision location and existing rescue with continuing traffic, total ~4–6 s; no new hospital scene. Verify actual sequence and background motion.

### A13 — Speed bumps
Existing Lunch bumps only, yellow/black raised geometry, smooth speed-dependent penalty unchanged (18 km/h negligible, 36 km/h initial 35% max slowdown), no hearts lost. Proposed visual: small bounce at slow speed, obvious wheel clearance/tilt at fast speed, comic !!! burst and dust/impact accent on landing; candidate fast jump animation ~0.6–0.8 s, visually distinct from collision; preserve physics and penalty unless separately approved. Compare low/high-speed recordings at existing gameplay camera.

## Approval and visual verification process

- Explicitly approve individual groups or all groups, with corrections. An approved direction is not final approval of an unseen rendered result. Unresolved font family, canteen footprint, precise tree placement and motion tuning remain flagged for visual confirmation even after approving the approach.
- Present remaining visual targets together: full-size title/mission, briefing/tutorial/pause, records/results, environment at 65°, motion storyboards. Do not use generated art as proof of implementation or as architectural fact.
- After the user approves visual targets and separately authorizes implementation, consolidate one master prompt; staged work with real screenshots/recordings and verification checkpoints. Preserve working behavior, tests, and previous accepted design decisions. No automatic feature additions.
- Append each approved decision and date to this record; do not overwrite older references. GitHub write access previously failed with 403; no GitHub synchronization or persistent project-memory update is claimed. Store these Markdown revisions beside the existing archive and later in repository docs when write access permits.
