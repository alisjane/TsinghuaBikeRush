# Acceptance report

**Recommendation: Accept the corrected candidate.**

Branch `corrective/final-field-orientation` is based on `v1.0-course-submission` at `5532e44`. Commit `b8e099ba2a2abd7732301243d7110310faa323c7` changes one source file, `src/Renderer.cpp`. The 35-unit side of East Sports Field now follows the road. The corrected entrance joins the sidewalk, the gate and the gap in the roadside stand. The field was inspected on both routes. [Matched field board](comparison-boards/05-sports-field.md)

Each build passed graphical Debug, graphical Release, headless Debug and headless Release CTest. The native routes matched exactly in time, points, hits and saved records. The candidate source archive built and launched offline. The focused frame-pacing sweep stayed within both targets. The general benchmark still missed the p95 target and showed higher tail latency in the repeated Algebra ordinary comparison. [Regression report](03_REGRESSION_RESULTS.md)

| Review material | File |
|---|---|
| Site identity and road evidence | [01 Field reference verification](01_FIELD_REFERENCE_VERIFICATION.md) |
| Code, dimensions and patch | [02 Code change report](02_CODE_CHANGE_REPORT.md) |
| Test runs and timing | [03 Regression results](03_REGRESSION_RESULTS.md) |
| Historical provenance | [04 Development history](04_DEVELOPMENT_HISTORY.md) · [Seven browsable boards](comparison-boards/README.md) · [Printable boards](comparison-boards/Comparison-Boards.pdf) |
| Replacement academic content | [05 Deliverable updates](05_DELIVERABLE_UPDATES.md) |
| Standalone checks | [06 Submission checklist](06_SUBMISSION_CHECKLIST.md) |
| Submitted implementation and demonstration | [Offline source archive](TsinghuaBikeRush-corrected-source.tar.gz) · [Algebra video](demo/01-Algebra.mp4) · [Lunch video](demo/02-Lunch.mp4) |

The map and photographs support the field axis. The game corridor has no verified one-to-one real street identity. Two private conversations were unavailable, so the pre-prototype image history remains incomplete. The candidate still needs owner visual approval, team contribution confirmation and any desired cross-platform or physical-input checks.
