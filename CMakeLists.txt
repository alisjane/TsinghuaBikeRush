cmake_minimum_required(VERSION 3.25)
project(TsinghuaBikeRush LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(simulation src/Simulation.cpp src/Records.cpp)
target_include_directories(simulation PUBLIC include)

option(BUILD_GRAPHICS "Build Raylib prototype" ON)
if(BUILD_GRAPHICS)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "Build Raylib examples")
    FetchContent_Declare(
        raylib
        URL https://codeload.github.com/raysan5/raylib/tar.gz/refs/tags/5.5
        URL_HASH SHA256=aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e
    )

    # Raylib 5.5 declares an older policy version than CMake 4 accepts.
    # Keep the compatibility setting local to this dependency.
    block()
        if(CMAKE_VERSION VERSION_GREATER_EQUAL 4.0)
            set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
        endif()
        FetchContent_MakeAvailable(raylib)
    endblock()

    add_executable(TsinghuaBikeRush
        src/main.cpp
        src/Renderer.cpp
        src/RendererProjected.cpp
        src/RendererHud.cpp
        src/Presentation.cpp
        src/Handbook.cpp
    )
    target_link_libraries(TsinghuaBikeRush PRIVATE simulation raylib)
    if(APPLE)
        # Raylib is static. Keep only the library functions the Release game calls.
        target_link_options(TsinghuaBikeRush PRIVATE "$<$<CONFIG:Release>:LINKER:-dead_strip>")
    endif()

    option(BUILD_VISUAL_REVIEW "Build the optional scripted Raylib evidence runner" OFF)
    if(BUILD_VISUAL_REVIEW)
        add_executable(visual_review tests/visual_review.cpp)
        target_link_libraries(visual_review PRIVATE simulation raylib)
    endif()
endif()

enable_testing()
add_executable(simulation_test tests/simulation_test.cpp)
target_link_libraries(simulation_test PRIVATE simulation)
add_test(NAME simulation_test COMMAND simulation_test)
