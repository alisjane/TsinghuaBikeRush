# Test cases and results

See the [regression report](../03_REGRESSION_RESULTS.md) for build commands, baselines, measured frame timing and evidence. Runs below used native Intel macOS with disposable saves.

| ID | Procedure | Expected and actual |
|---|---|---|
| T1 | Run CTest on graphical and headless Debug and Release builds. | Each configuration builds and passes the existing suite. All eight baseline/candidate configurations passed. |
| T2 | Use the same ten input fixtures with both fixed-step simulation builds. | State, outcomes and V2 records should match. All 50,678 tick rows and comparison outputs matched byte for byte. |
| T3 | Start with an empty save directory. Use the native replay from title through Algebra result and unlock. | Algebra finishes and produces a valid save. Both builds finished in 39.21 s, scored 6,615 B and took 2 hits. |
| T4 | Launch in a fresh directory seeded only with the replay-generated Algebra save. Complete Lunch and open Records. | The game unlocks Lunch, completes the ride and preserves both records. Both builds finished Lunch in 54.40 s, scored 6,672 B and took 2 hits. |
| T5 | Load the disposable two-mission save, cancel a reset, then confirm a reset. | Cancel preserves current records. Confirm clears both and relocks Lunch. Capture sequence and save bytes matched. |
| T6 | Switch F1/F2, exercise all three lens settings, pause, resume and retry. | The same ride uses both renderer modes, three working lenses and expected menu controls. The matched production F1 capture is byte-identical. |
| T7 | Inspect the field before and after in both rides, from top-down, elevated and gameplay cameras. | Track long sides follow the road and all field components rotate together. The path reaches the sidewalk through the fence and stand gap, the courts and buildings clear the slab, runners stay on lanes, and the track leaves the screen at the expected point. Matched views and scripted replays support these results. |
| T8 | Sample native frame pacing across equivalent sections. | Compare the distributions and report target misses. Both variants have p95 misses in the regional test. See the logs and separate field sweep. |
| T9 | Block the temporary record path in a disposable directory, then test a mission save and a reset. | The game shows a write error in each case. Newly earned records stay in the session and the reset attempt preserves existing save bytes. Both builds showed the expected behaviour. |

[T7 before, top-down](../visuals/baseline/algebra-top.png) · [T7 after, top-down](../visuals/candidate/algebra-top.png) · [T7 before, Lunch elevated](../visuals/baseline/lunch-elevated.png) · [T7 after, Lunch elevated](../visuals/candidate/lunch-elevated.png)

The deterministic driver, input scripts and screenshot probe are software checks. Independent human playtesting of this candidate, Windows and Apple Silicon are pending. The two continuous replay recordings are playable locally. [Algebra](../demo/01-Algebra.mp4) · [Lunch](../demo/02-Lunch.mp4)
