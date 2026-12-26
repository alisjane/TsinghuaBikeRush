# Tsinghua Bike Rush — Additional Design Details

> Historical baseline. Use the [approved Revision 2.0](TBR-DR-01_Final/DESIGN_REFERENCE.md) and its [runtime register](TBR-DR-01_Runtime.md) for current requirements and evidence.


**Status:** Approved design addendum. Implementation was authorized in the follow-up after design review.

These decisions supplement the [consolidated specification](CONSOLIDATED_SPECIFICATION.md).

## 1. Junction orientations

- At **84 m**, the side road branches from Mochi’s **left**.
- At **172 m**, the side road branches from Mochi’s **right**.
- Give both junctions distinct markings. Mochi continues straight through each, with route choice communicated by the road geometry.

## 2. Recessed bicycle parking bay

Place the three existing stationary bicycles in one orderly group on Mochi’s **left**, near **128–136 m**. Use a shallow paved recess, a visible curb boundary, and simple bicycle stands. Keep the bicycles entirely outside the playable road and preserve the existing road width and pedestrian walking space. Limit the bay to those elements.

## 3. Traffic spacing and movement

Use deterministic, repeatable sequences with differing speeds and staggered movement. Validate each intended escape gap in gameplay using Mochi’s collision dimensions and steering capabilities. Simultaneous crossings and close approaches must remain physically coherent and avoid unavoidable collisions. Keep safe gaps legible through the traffic and road geometry, with no artificial highlighting. Tune spacing through playtesting.

## 4. Speed-bump tuning

At or below **18 km/h**, apply negligible slowdown and a small bounce. From **18 to 36 km/h**, smoothly increase the slowdown and jump height toward an initial target of approximately **35% immediate speed reduction** and an exaggerated jump at **36 km/h**. Display `!!!` during a substantial bounce. Speed bumps preserve hearts. Adjust these initial targets if gameplay testing reveals poor balance.

## 5. Comic sound-effect timing

Honks and bicycle bells are silent, deliberately obstructive visual effects. Each corresponding traffic event triggers lettering for approximately **2–3 seconds**, with a quick scale-in, sustained shaking, and a short fade-out. Effects can overlap one another, the road, and the HUD. Tie repetition to traffic events at a controlled cadence.

## 6. Collision and ambulance presentation

Survivable collisions use a short impact pause, noticeable camera shake, and a larger stumble. Restore player control automatically after recovery.

Car and shuttle impacts immediately establish the fatal state. Mochi tumbles at the actual impact location and the ambulance travels to that position along a visually coherent route. Unrelated traffic continues moving throughout. Target **4–6 seconds** from impact to the failure result. The ambulance rescue completes the initial failure sequence.

## 7. Small UI and visual finishing details

Keep rank animations brief and prominent, new high-score sparkles subtle, and button spacing, typography, and hover transitions consistent. Keep the canteen plaza uncluttered and roadside scenery clear of traffic lanes. Keep the initial scope to the approved settings, decorations, and gameplay systems.

## Clarifications on earlier approved visual requirements

### Zijing Canteen architectural fidelity

Base Zijing Canteen on the real Tsinghua University 紫荆园 building. Preserve the distinctive curved wings and central glazed entrance and façade. Include identifiable 紫荆园 signage and make the curved silhouette recognizable from the actual gameplay camera. Surround the canteen with dense dormitories and keep the immediate entrance plaza simple and uncluttered. Use real architectural reference images as factual sources for model refinement.

### Delivery-rider behavior and visual effects

Delivery riders overtaking slower cyclists should visibly behave more aggressively than ordinary riders. Use a distinctive delivery e-bike or motorcycle-like model with delivery equipment. Show **both speed streaks and dust puffs** during aggressive acceleration or overtaking, and verify that both are visible in gameplay. Use the same rider appearance and visual language in the tutorial and during play.

### Campus landmarks and trees

- Keep the basketball courts on the **rider’s right** along Lunch Frenzy.
- Preserve the C Building’s relationship to the adjacent field, plaza, and organized bicycle parking.
- Line both sides of the campus avenue with very tall, shady trees. Place trunks and foliage to preserve fair riding visibility.
