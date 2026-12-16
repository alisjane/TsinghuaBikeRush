# Visual Milestone 4 native evidence

Open the [interactive offline review](../../../build/m4-evidence/review.html) for matched title compositions, costume and bicycle views, campus comparisons, all eight illustrated lessons, menus, endings and motion. The [printable geometry sheet](../../../build/m4-evidence/geometry-comparison.html) lays out both vehicles, the five cameras and all body versions together. Both HTML files embed their media. A local WebKit check exercised all eight review sections and the title and geometry selectors. [WebKit check](../../../build/m4-evidence/webkit-check.log)

Generated captures stay under the ignored `build/m4-evidence` directory.

- [Implementation checklist](../../design/MILESTONE_4_IMPLEMENTATION_CHECKLIST.md)
- [Architectural references and model notes](ARCHITECTURE.md)
- [Intel benchmark and regression results](REGRESSION.md)
- [Standalone Release executable](../../../build/m4-release/TsinghuaBikeRush)

## Capture index

| Capture scope | Native evidence | Input method |
| --- | --- | --- |
| Baseline | [Unchanged build title and handbook](../../../build/m4-evidence/baseline-menus-gui/screens), [unchanged model and landmark samples](../../../build/m4-evidence/baseline-native/screens) | Scripted UI and isolated native rendering |
| Matched title A and B, four selections each | [Title comparisons](../../../build/m4-evidence/final-milestone-4/screens) | Same label layout, camera and age |
| Title hover and press, selectors, briefings, pause, restart and Records | [Fresh menus](../../../build/m4-evidence/final-menus/screens), [unlocked and reset menus](../../../build/m4-evidence/final-unlocked/screens) | Actual app loop via scripted key and pointer edges, isolated save |
| Eight handbook lessons and all examples | [Spreads and timing beats](../../../build/m4-evidence/final-handbook/screens), [loop recordings](../../../build/m4-evidence/recordings) | Programmed time and keyboard edges. Window resize and Q/E walkthrough in the fresh menu run |
| Production ride HUD, both missions | [Speed sweep, bell, signals and approaches](../../../build/m4-evidence/final-mechanics/screens) | Fixed-step input, staged positions for matched views |
| Player, e-bike and geometry A/B/C | [Matched views](../../../build/m4-evidence/final-milestone-4/screens), [slow pedals and normal gameplay](../../../build/m4-evidence/final-milestone-4/clips) | Native front, side, three-quarter, overhead and gameplay camera. Original posture restored in the matched comparison using the original limb dimensions and pedal trajectory |
| Teaching Six and Zijing Canteen | [Matched development views](../../../build/m4-evidence/final-milestone-4/screens), [arrivals and route stills](../../../build/m4-evidence/final-rides/screens) | Fixed scene camera and scripted ride |
| Timeouts, ordinary impacts, third hit, fatal car and shuttle, ambulance and two bump locations | [Failure stills](../../../build/m4-evidence/final-scenes/screens), [motion frames](../../../build/m4-evidence/final-scenes/clips) | Isolated scripted setups. The fatal cases take contact from actual authored traffic |
| Success, parking, postcards and Lunch swarm | [Both missions](../../../build/m4-evidence/final-rides/screens), [arrival and swarm motion](../../../build/m4-evidence/final-rides/clips), [clean supplemental runs](../../../build/m4-evidence/final-extras/screens) | Continuous fixed-step driving, then actual finish presentation with staged Continue. Views of amber and red use controlled traffic fixtures |
| Launch, tests and benchmarks | [Regression report](REGRESSION.md), [native runner exit codes](../../../build/m4-evidence/final-native-exit-codes.log) | Standalone launch and scripted verification |

## Reproduce locally

Configure the project with `-DCMAKE_BUILD_TYPE=Release -DBUILD_VISUAL_REVIEW=ON`. The reviewed build used cached Raylib 5.5 source through `-DFETCHCONTENT_SOURCE_DIR_RAYLIB=...`. Run each command from a fresh directory in a macOS GUI session. The runner checks for an existing save before starting. The `--hidpi` option applies to the standalone evidence modes. The menu modes use the game's default window flags.

```sh
root="$PWD"
for mode in benchmark milestone-4 menus unlocked handbook rides scenes mechanics extras; do
    folder="$root/build/m4-evidence/final-$mode"
    mkdir -p "$folder"
    (cd "$folder" && "$root/build/m4-release/visual_review" "--$mode" --hidpi > review.log 2>&1)
done
python3 docs/evidence/milestone-4/build_review.py
```

The packager needs Python 3.9 or later and uses macOS `sips` for still previews and the project's ImageIO helper for animated samples. Screenshot export and media encoding are outside the game. None of the evidence depends on physical input or imported artwork in the executable. Recordings are timed from the sampled simulation clock. The two close-up pedal studies intentionally play in slow motion, and the handbook clock compresses both real time limits.

## Approval decisions

1. Choose **Second Gate** or **Great Auditorium and sundial** for the live title. The shipped title uses the existing campus avenue until selection.
2. Select **A**, **B** or **C** for final mascot proportions. The shipped body retains its established profile with corrected cycling posture and limbs.
3. Assess both wheels, basket and cargo silhouette under the selected body. The extra-length B vehicle is review-only.
4. Review the proposed Teaching Six courtyard and exterior C glazing against the source views and the actual approach.
5. Review the denser Zijing district and both routes. Lunch congestion remains above the Intel frame-time targets, and brief captures cannot settle shadow stability over extended human play.
