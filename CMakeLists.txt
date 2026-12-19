# Windows port. The Xbox build does not use this file.
#
#   cmake -B build -A x64
#   cmake --build build --config Release
#   build\Release\ani.exe          what the April 2001 kernel shows
#   build\Release\ani_full.exe     with the rewritten opening (ANI_FULL_INTRO)

cmake_minimum_required(VERSION 3.15)
project(ani CXX)

if(NOT MSVC)
    message(FATAL_ERROR "The Windows port is only set up for MSVC")
endif()

set(ANI_SOURCES
    win32/ani_win32.cpp
    bs_app.cpp bs_camera.cpp bs_donuts.cpp bs_explosion.cpp bs_geometry.cpp
    bs_intro.cpp bs_jewel.cpp bs_mesh.cpp bs_nebula.cpp bs_prand.cpp bs_tear.cpp
    bs_texgen.cpp bs_wordmark.cpp fastmath.cpp)

foreach(target ani ani_full)
    add_executable(${target} WIN32 ${ANI_SOURCES})
    target_include_directories(${target} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_definitions(${target} PRIVATE STARTUPANIMATION ANI_WIN32 UNICODE _UNICODE)
    target_compile_options(${target} PRIVATE /W3)
    target_link_libraries(${target} PRIVATE d3d9 user32 gdi32 shell32)
endforeach()

target_compile_definitions(ani_full PRIVATE ANI_FULL_INTRO)
