# Freeze verification excerpts

Local host was Intel macOS 14.8.9 with Apple Clang 16, CMake 4.5.1, and checksum-verified Raylib 5.5 source. Build and test directories and all native test profiles were isolated. Temporary host paths were normalized and native logs were excerpted to show the outcomes. The historical evidence stays under `docs/evidence/`.

| Check | Evidence |
| --- | --- |
| Merged `main`, Debug and Release | [Debug CTest](merged-debug-ctest.log), [Release CTest](merged-release-ctest.log), [merge and identical tree](merge-verification.txt), [verified GitHub refs and tree](github-main-tag-verification.txt) |
| Fresh extracted package, graphics | [Debug CTest](package-graphics-debug-ctest.log), [Release CTest](package-graphics-release-ctest.log) |
| Fresh extracted package, graphics-free | [Debug CTest](package-headless-debug-ctest.log), [Release CTest](package-headless-release-ctest.log), [content comparison](package-content-verification.log), [portable archive](portable-archive-verification.txt) |
| Deterministic gameplay and save output | [10 scenario comparisons](freeze-tick-comparison.log), [isolated save integrity](save-integrity.txt) |
| Supplemental native review from the package | [Menus](package-native-verified-menus.log), [unlocked reset](package-native-verified-unlocked.log), [zero-hit routes](package-native-verified-extras.log), [screens](native-stills/) |

These runs complement the historical full production-window recordings and the owner's separate 8/8 human playtesting acceptance. [Formal test table](../../06_TEST_CASES_AND_RESULTS.md), [native recording index](../../11_EVIDENCE_INDEX.md)
