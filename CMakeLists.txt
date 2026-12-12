cmake_minimum_required(VERSION 3.20)
project(Manifold VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)
find_package(SDL3 REQUIRED)
find_package(Freetype REQUIRED)

add_executable(Manifold
    src/main.cpp
    src/sim/engine_presets.cpp
    src/sim/manifold_session.cpp
    src/sim/audio_synth.cpp
    src/render/font_atlas.cpp
    src/render/canvas_2d.cpp
    src/render/engine_renderer.cpp
    src/ui/cockpit_ui.cpp
    vendor/nogravity/src/thermo/gas.cpp
    vendor/nogravity/src/thermo/engine_sim.cpp
)

target_include_directories(Manifold PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/nogravity/include"
)

target_link_libraries(Manifold PRIVATE
    SDL3::SDL3
    Freetype::Freetype
    Threads::Threads
)

if(APPLE)
    set_target_properties(Manifold PROPERTIES MACOSX_BUNDLE FALSE)
endif()
