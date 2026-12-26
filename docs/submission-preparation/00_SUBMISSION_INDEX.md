# Tsinghua Bike Rush · Technical submission handoff

- **Frozen version** `v1.0-course-submission`
- **Approved implementation** `corrective/final-2026-12-26` at `a313b0bd8e8e217b6fa98360f9d2f5abc8b96f20`
- **Frozen merge** `main` at `5532e441da8e247c4575fa1aea124ba6b825b068`, tree `9f50554c3aa5294a8c03d779c15da6df963f4939`, identical to the approved tree
- **Original `main`** `backup/pre-course-submission-2026-12-26` at `5d4c00e49a7db7453c066c5b8ea97a3e04dfc0e2`
- **Dates** Course submission December 29, 2026. Individual defense December 31, 2026.

The owner accepted the final implementation after passing 8/8 human playtesting checks. GitHub `main` and `v1.0-course-submission` identify the frozen implementation. `submission/documentation` starts from that same merge and adds the course handoff and selected verification evidence.

## Repository and handoff

| Location | Contents |
| --- | --- |
| [`src/`](../../src/), [`include/`](../../include/) | Production C++ implementation files and headers |
| [`CMakeLists.txt`](../../CMakeLists.txt), [`CMakePresets.json`](../../CMakePresets.json) | C++17 targets, Raylib 5.5 pin, macOS/Windows/headless builds |
| [`tests/`](../../tests/) | CTest regressions, optional Raylib review runner and macOS recording helper |
| [`docs/specifications/`](../specifications/), [`docs/design/`](../design/), [`docs/evidence/`](../evidence/) | Historical and approved requirements, design candidates, audits, logs and native evidence |
| [`submission/evidence/`](../../submission/evidence/) | Earlier submission-related visual evidence |
| [Clean source archive](materials/TsinghuaBikeRush-v1.0-course-submission-source.tar.gz), [checksum](materials/SHA256SUMS.txt), [package instructions](materials/README.md), [verification](materials/verification/) | Allowlisted source, build/test files, build instructions, Raylib licensing and version identity. Fresh Intel macOS builds use verified Raylib 5.5 source. |

| Handoff file | Use it for |
| --- | --- |
| [01 Development history](01_DEVELOPMENT_HISTORY.md) | Internal chronology, earlier prototypes and revisions, and records to recover from external discussions |
| [02 Requirements traceability](02_REQUIREMENTS_TRACEABILITY.md) | Mapping original and revised ambitions to current source and tests |
| [03 Code architecture](03_CODE_ARCHITECTURE.md) | File map, class/interface evidence, data, dependencies, Mermaid diagrams and flow |
| [04 Algorithms and technical solutions](04_ALGORITHMS_AND_TECHNICAL_SOLUTIONS.md) | Source excerpts and explanations of implementation and tradeoffs |
| [05 User manual facts](05_USER_MANUAL_FACTS.md) | Setup, controls, menus, game rules, persistence and known platform coverage |
| [06 Test cases and results](06_TEST_CASES_AND_RESULTS.md) | Expected/actual results, methods and evidence, including failures and unverified cases |
| [07 Academic compliance](07_ACADEMIC_COMPLIANCE.md) | Official requirements, deductions and an honest audit |
| [08 Team responsibilities](08_TEAM_RESPONSIBILITIES.md) | Assignments, verified contributions and student checklists |
| [09 AI assistance](09_AI_ASSISTANCE_AND_DEVELOPMENT_PROCESS.md) | What AI assisted, what humans corrected, and what was verified |
| [10 Individual defense](10_INDIVIDUAL_DEFENSE_GUIDE.md) | Actual source entry points and role-based study questions |
| [11 Evidence index](11_EVIDENCE_INDEX.md) | Preferred native screenshots, recordings, logs and historical references |

## Reproduce a build

From the extracted source, with CMake 3.25+ and the macOS Command Line Tools, run:

```sh
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug --parallel 4
ctest --test-dir build/debug --output-on-failure
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 4
ctest --test-dir build/release --output-on-failure
mkdir -p play
(cd play && ../build/release/TsinghuaBikeRush)
```

For network-free CTest, add `-DBUILD_GRAPHICS=OFF` and use a separate build directory. For an offline graphical build, point `-DFETCHCONTENT_SOURCE_DIR_RAYLIB` at the exact Raylib 5.5 source extracted from the checksum-verified archive. Follow the [manual facts](05_USER_MANUAL_FACTS.md) for Windows and the [reproduction guide](../evidence/final-corrective/REPRODUCE.md) for deterministic traces and native evidence. The game stores records in its working directory. Use a disposable working directory for every verification run.

## Acceptance and remaining work

- [x] Pre-merge bundle and private repository metadata independently restored. Development objects verified and a representative selection restored.
- [x] Local two-parent merge matches the approved tracked tree. Historical branches, tags and original `main` are preserved.
- [x] Source package extracted, matched to the approved sources, built and tested. Merged `main` passed Debug and Release CTest. The isolated run left personal records byte-identical.
- [x] Human owner acceptance complete, 8/8. Technical handoff and evidence are ready for the formal document writer.
- [ ] Windows build and runtime remain unverified. Apple Silicon has no current recorded verification. Peach has a test checklist.
- [ ] Formal course write-up, legal names/IDs, verified teammate contributions, complete final demonstration selection and individual demonstrations await team work.
- [x] `main`, the annotated tag, and the separate technical handoff are published on GitHub.

The campus is a stylized academic project informed by photography. It compresses locations and simplifies building details, shadows, landscape transitions and some actor poses relative to the visual ambition. The renderer retains a large, technically advanced 3D file. Lunch congestion exceeded the timing targets in both quieter final samples. Substantial AI assistance should be disclosed with the actual iterations and verification evidence. [Benchmark](../evidence/final-corrective/REPORT.md#performance-and-owner-acceptance), [compliance audit](07_ACADEMIC_COMPLIANCE.md), [AI record](09_AI_ASSISTANCE_AND_DEVELOPMENT_PROCESS.md)

## Material for the six course documents

| Deliverable | Technical inputs ready | Information still needed |
| --- | --- | --- |
| Proposal and requirements analysis | Dated chronology and original/revised traceability | Original Dec 10 proposal and group entry, early ChatGPT evidence, legal names and IDs |
| Design specification | Actual members/prototypes, class and flow diagrams, source excerpts, algorithms and decisions | Render and check diagrams in the formal document, cite specific academic and visual references |
| User manual | Tested macOS build steps, controls, restrictions, save behavior, native screens | Peach's Windows results and Ing's first-hand manual review, if completed |
| Commented source | Verified source archive and version, preserved existing comments and automated tests | Attach the exact checksummed archive and follow the course submission format |
| Test cases and results | Formal register, build logs, scripts, both mission recordings, visual comparisons, timing failures and human acceptance | Review complete final software demonstration coverage, choose/record the submission video, add verified teammate outcomes |
| Summary report | Sourced development chronology, AI usage and demonstrated tradeoffs | Confirm student contributions, lessons, approved final claims and separately archived early materials |
