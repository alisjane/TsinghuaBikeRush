# Commented source code

The [corrected source archive](../TsinghuaBikeRush-corrected-source.tar.gz) contains the C++17 implementation, project headers, implementation files, CMake definition and presets, existing test and visual-review sources, and Raylib 5.5 with its license. See the extracted folder’s README and the [user manual](03_User_Manual.md) for the offline build. The field patch is limited to `src/Renderer.cpp`. The review code, evidence and comparison boards accompany the project separately from the game assets.

The project uses C++ classes and structs with corresponding header and source files, standard arrays and value types, and plain-text file I/O. The comments around the field show the difference between drawing in model coordinates and anchoring an entrance in road coordinates. Existing comments and dependency notices were retained.
