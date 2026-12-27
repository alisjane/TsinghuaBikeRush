# Existing build and test verification

These logs come from the prior verification of the extracted source ZIP on Intel macOS 14.8.9 with Apple Clang 16.0.0 and CMake 4.5.1. The checks predate publication.

| Check | Recorded result |
| --- | --- |
| [Graphical Debug](graphics-Debug.log) and [Graphical Release](graphics-Release.log) | Both built. CTest passed 1 of 1 in each configuration. |
| [Headless Debug](headless-Debug.log) and [Headless Release](headless-Release.log) | Both built. CTest passed 1 of 1 in each configuration. |
| [Offline Graphical Release](offline.log) | Built with bundled Raylib. CTest passed 1 of 1. |
| [README presets](readme-presets.log) | The macOS and simulation preset builds passed. CTest passed 1 of 1 for each preset. |
| [Deterministic replays](deterministic.log) | Ten scenarios produced identical state logs, results and saves across six builds of the ZIP and the two comparison commits. |
| [Native gameplay and saves](native-gui-summary.log) | Both missions completed. The native checks covered unlock, reload, reset cancellation, confirmed reset and camera modes. |
| [Package verification](package-summary.log) | Recorded the ZIP hash, file count and comparison with the pinned source and upstream vendor files. |

See the [source package audit](../SOURCE_PACKAGE_AUDIT.md#verification) for the platform and coverage details.
