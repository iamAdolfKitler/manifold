cmake_minimum_required(VERSION 3.20)
project(Manifold VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)
find_package(SDL3 REQUIRED)
find_package(Freetype REQUIRED)

if(NOT DEFINED NOGRAVITY_DIR)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../include/nogravity/nogravity.hpp")
        set(NOGRAVITY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")
    else()
        set(NOGRAVITY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../nogravity")
    endif()
endif()

if(NOT TARGET nogravity)
    set(NOGRAVITY_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(NOGRAVITY_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    add_subdirectory("${NOGRAVITY_DIR}" nogravity_engine_build)
endif()

add_executable(Manifold
    src/main.cpp
    src/sim/engine_presets.cpp
    src/sim/manifold_session.cpp
    src/sim/audio_synth.cpp
    src/render/font_atlas.cpp
    src/render/canvas_2d.cpp
    src/render/engine_renderer.cpp
    src/ui/cockpit_ui.cpp
)

target_include_directories(Manifold PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${NOGRAVITY_DIR}/include"
)

target_link_libraries(Manifold PRIVATE
    nogravity
    SDL3::SDL3
    Freetype::Freetype
    Threads::Threads
)

if(APPLE)
    set_target_properties(Manifold PROPERTIES MACOSX_BUNDLE FALSE)
endif()
