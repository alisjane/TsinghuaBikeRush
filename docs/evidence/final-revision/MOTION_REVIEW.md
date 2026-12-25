# Mounted motion review

## Follow-up after owner feedback

The owner approved continuing and said the first pass was too smooth to read clearly as pedaling. The follow-up increases visible crank radius from 0.115 to 0.145 m and pedal half-width from 0.32 to 0.38 m. The torso shifts up to 0.049 m toward the lower pedal, in time with the crank. Steering still controls the bike roll. Shoes and pedal geometry use the same endpoints, while hands remain at their existing grips. The two ride renderers share the longer pedal stroke. Scooter and walking motion continue using their existing action. In the matched 24 km/h close view, the measured top edge varied over five pixels (rows 59–64) in the follow-up sample, with weight transfer expressed mainly side to side. [Readable-stroke patch](repro/phase3b-readable-strokes.patch) · [Native trace comparison](logs/phase3b-native-comparison.log)

| Evidence | Baseline | First correction | Readable-stroke follow-up |
| --- | --- | --- | --- |
| Matched close motion | [Baseline](baseline/motion/Mochi-replay.mp4) | [First pass](phase3/motion/Mochi-replay.mp4) | [Follow-up](phase3b/motion/Mochi-replay.mp4) |
| Actual gameplay camera at matched input | [Baseline](baseline/motion/gameplay-camera.mp4) | [First pass](phase3/motion/gameplay-camera.mp4) | [Follow-up](phase3b/motion/gameplay-camera.mp4) |
| 36 km/h phases | [Baseline](baseline/motion/Mochi-128.jpg) | [First pass](phase3/motion/Mochi-128.jpg) | [Frame 128](phase3b/motion/Mochi-128.jpg) · [Frame 136](phase3b/motion/Mochi-136.jpg) |

The baseline turns wheels with travel and gives both pedals a slower shared crank phase. In the existing 3D mounted pose the torso and entire bike also oscillate twice per wheel revolution. At the normal cruise pace that means about 6.63 Hz for body bob and roll. The crank turns about 1.19 times per second at the same speed. Below are approximate frequencies calculated from the existing 0.32 m wheel radius and 0.36 pedal ratio.

| Speed | Baseline doubled wheel rate | Crank rate |
| --- | ---: | ---: |
| 0 km/h | 0 Hz | 0 Hz |
| 9 km/h | 2.49 Hz | 0.45 Hz |
| 18 km/h | 4.97 Hz | 0.90 Hz |
| 24 km/h | 6.63 Hz | 1.19 Hz |
| 36 km/h | 9.95 Hz | 1.79 Hz |

The first correction limited mounted torso motion to a 3 mm crank-synchronous amplitude at cruise and above, eased toward zero with pace. The bike’s regular roll comes from steering lean. Scooter feet stay on the deck. The walking stride still uses its own motion. The first correction preserved the pedal endpoints, angular phase and steering, impact and bump calculations. The historical `baselineCycling` comparison keeps the earlier wheel-driven behavior. The 2.5D fallback already projects crank-driven pedals and a stable body.

## Evidence and review

The motion fixture steps six normal cycling roles and separate scooter/walking controls at the recorded speeds. Its close view isolates the bike and body under the native renderer. The angle switches for the final steering sample. Its 24 fps frames use the same distance inputs in both builds. The full standalone replays use the normal route cameras and show traffic and presentation alongside motion. Steering, ordinary collisions, rescue and bumps are also distinct native fixtures.

| View | Before | After |
| --- | --- | --- |
| Eight-second cycle, stop and restart, steering finish | [Baseline clip](baseline/motion/Mochi-replay.mp4) | [Revised clip](phase3/motion/Mochi-replay.mp4) |
| Close view at cruise | [24 km/h](baseline/motion/Mochi-096.jpg) | [24 km/h](phase3/motion/Mochi-096.jpg) |
| Opposing pedals, two points near full pace | [Frame 128](baseline/motion/Mochi-128.jpg) · [Frame 136](baseline/motion/Mochi-136.jpg) | [Frame 128](phase3/motion/Mochi-128.jpg) · [Frame 136](phase3/motion/Mochi-136.jpg) |
| Standalone gameplay camera, opening eight seconds at 30 fps | [Baseline ride](baseline/motion/gameplay-camera.mp4) · [Still](baseline/route/3d.jpg) | [Revised ride](phase3/motion/gameplay-camera.mp4) · [Still](phase3/route/3d.jpg) |
| Scooter deck and walking stride | [Scooter](baseline/motion/Scooter-096.jpg) · [Walker](baseline/motion/Walker-096.jpg) | [Scooter](phase3/motion/Scooter-096.jpg) · [Walker](phase3/motion/Walker-096.jpg) |

In the matched 24 km/h close view, a color-threshold measurement varied by 10 pixels in the baseline (rows 57–67 at 960×540) and stayed on row 62 in the revision over 30 sampled frames. This measures the visible top edge under fixed framing, with a one-pixel reading resolution. The clip shows the pedal geometry continuing through multiple cycles. [Baseline samples](baseline/motion/head-top.csv) · [Revised samples](phase3/motion/head-top.csv)

All four CTest runs passed. The Debug and Release simulation libraries compared byte for byte against phase 2. The standalone replays matched the traffic CSV, F1 view and Title. The eight-second opening ride captures use identical keys and have identical sampled traffic logs. The changed 3D images reflect mounted poses. The first gameplay-camera review supplied feedback rather than a numeric rating. The owner rated the follow-up 3/5 at the gameplay camera. Further motion acceptance remains open. [Phase ledger](PHASES.md) · [Motion patch](repro/phase3-mounted-motion.patch)

## Native reaction checks

| Fixture | Before | After |
| --- | --- | --- |
| First collision recoil | [Baseline](baseline/effects/algebra-hit1-16.jpg) | [Phase 3](phase3/effects/algebra-hit1-16.jpg) |
| Third ordinary collision and loss | [Baseline](baseline/effects/S09a-algebra-third-hit.jpg) | [Phase 3](phase3/effects/S09a-algebra-third-hit.jpg) |
| Lunch hard car rescue | [Baseline](baseline/effects/S09c-car.jpg) | [Phase 3](phase3/effects/S09c-car.jpg) |
| Lunch hard shuttle rescue | [Baseline](baseline/effects/S09c-shuttle.jpg) | [Phase 3](phase3/effects/S09c-shuttle.jpg) |
| Fast bump 156 m | [Baseline](baseline/effects/bump-156-fast-10.jpg) | [Phase 3](phase3/effects/bump-156-fast-10.jpg) |
| Slow bump 190 m | [Baseline](baseline/effects/bump-190-slow-15.jpg) | [Phase 3](phase3/effects/bump-190-slow-15.jpg) |
