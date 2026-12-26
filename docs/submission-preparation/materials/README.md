# Frozen source package and verification

[Download the verified source archive](TsinghuaBikeRush-v1.0-course-submission-source.tar.gz) and [SHA-256 checksum](SHA256SUMS.txt). The portable archive contains 27 regular files. Every file matches the independently built source package byte for byte. The archive contains the frozen C++ source, headers, CMake project and presets, test source, build instructions, Raylib license text and implementation identifier. Its game and test files are byte-identical to the approved source at `a313b0bd8e8e217b6fa98360f9d2f5abc8b96f20`. The annotated tag identifies the identical tree at the two-parent merge `5532e441da8e247c4575fa1aea124ba6b825b068`.

Place the checksum beside the archive. On macOS use the following commands before building.

```sh
shasum -a 256 -c SHA256SUMS.txt
tar -xzf TsinghuaBikeRush-v1.0-course-submission-source.tar.gz
cd TsinghuaBikeRush-v1.0-course-submission
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 4
ctest --test-dir build/release --output-on-failure
mkdir -p play
(cd play && ../build/release/TsinghuaBikeRush)
```

The first graphical configure uses the Raylib 5.5 URL and digest pinned in `CMakeLists.txt`. For an offline configure, extract that exact archive after checking its digest and set `-DFETCHCONTENT_SOURCE_DIR_RAYLIB` to the extracted directory. For network-free tests, configure with `-DBUILD_GRAPHICS=OFF` in a separate build folder. Windows instructions remain unverified. [Manual facts](../05_USER_MANUAL_FACTS.md)

If you already have a Git clone, obtain only the original tagged source, configuration and test files with the following command. The downloadable package also supplies the build README, version file and dependency license.

```sh
git archive --format=tar.gz --prefix=TsinghuaBikeRush-v1.0-course-submission/ \
  -o TsinghuaBikeRush-v1.0-course-submission-core.tar.gz \
  v1.0-course-submission CMakeLists.txt CMakePresets.json include src tests
```

See [verification](verification/) for the tagged tree comparison, six CTest runs, deterministic traces and native review outcomes. The original benchmark, full mission recordings, and selected screenshots are listed in the [evidence index](../11_EVIDENCE_INDEX.md).
