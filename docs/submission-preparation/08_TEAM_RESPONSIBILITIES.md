# Team responsibilities and verification forms

| Name | Full legal name | Student ID | Assigned responsibility | Verified contribution at freeze |
| --- | --- | --- | --- | --- |
| Alis | [Full legal name] | [Student ID] | Project Lead and Game Designer. Original concept and requirements, gameplay and visual decisions, AI-assisted development coordination, iterative feedback, QA, final acceptance, academic documentation and submission coordination. | Owner’s approval records and design notes document design selections and feedback. Owner reported 8/8 checks passed in the freeze conversation and approved the source for submission. Use team records to confirm specific proposal, report and presentation work. |
| Peach | [Full legal name] | [Student ID] | Technical Development and Verification. Windows build and compatibility, source and class review, technical verification, installation instructions and documentation review. | No completed individual work or Windows results evidenced in the available record. |
| Ing | [Full legal name] | [Student ID] | User Experience and Quality Assurance. Gameplay, usability, user manual, test verification, and presentation and documentation support. | No completed individual work evidenced in the available record. |

## Peach checklist

- [ ] Extract the source package, check its checksum and record the version, Windows version, Visual Studio workload/toolchain, SDK and CMake version.
- [ ] Follow the Windows instructions in [manual facts](05_USER_MANUAL_FACTS.md). Save Debug and Release configure/build/CTest output. Record whether Raylib was downloaded or supplied from the verified source archive.
- [ ] Start both builds from a new disposable directory. Record whether title, handbook, mouse/keyboard navigation, 3D/F1 views, resize and close work.
- [ ] Finish Algebra, exit and relaunch to check persistence and Lunch unlocking. Check canceled reset, confirmed reset and relock. Test only disposable records.
- [ ] Review the `Simulation`, `Records` and `Renderer` interfaces against [architecture](03_CODE_ARCHITECTURE.md) and note any corrections. Attach your own logs, screenshots and exact error messages.

## Ing checklist

- [ ] Follow the manual from clean launch with keyboard and mouse. Check focus, click release, carousel, locked Lunch, instructions, eight handbook pages and changing examples.
- [ ] Test continuous steering, normal and emergency braking, bell, pause/resume/retry and both camera modes. Note anything difficult to see or understand.
- [ ] Finish Algebra, observe the postcard, first unlock flow and records. Play Lunch, including its timed junctions and bumps. Check third ordinary contact, timeout, and a Lunch motor-vehicle failure if reproducible.
- [ ] Check independent score/time indicators where possible, reset cancellation, reset confirmation and relock with disposable records.
- [ ] Compare actual screens with manual wording and the formal test table. Capture your own screenshots and mark steps you could not reproduce.

## Individual report template

```text
Tester / legal name / ID:
Date, OS, hardware, display and input device:
Package checksum / implementation commit:
Commands or exact actions:
Test ID and disposable fixture:
Expected outcome:
Actual outcome, including exact error text:
Status (pass, fail, unverified):
Log or screenshot path:
Documentation correction or remaining limitation:
My completed contribution and evidence:
```

Use firsthand results in the student contribution statement. The technical handoff and AI-assisted sources retain their own provenance.
