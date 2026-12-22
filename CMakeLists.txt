cmake_minimum_required(VERSION 3.20)

# The supplied raylib.lib was built against the MSVC DLL CRT (MSVCRT).
# Use /MD in Debug and Release too, avoiding the MSVCRT vs MSVCRTD LNK4098 warning.
if(POLICY CMP0091)
    cmake_policy(SET CMP0091 NEW)
endif()

project(ProjectRayfins LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Keep the user's existing folder layout.
set(PROJECT_HEADER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Header Files")
set(RAYLIB_INCLUDE_DIR "${PROJECT_HEADER_DIR}")
set(RAYLIB_LIBRARY "${PROJECT_HEADER_DIR}/raylib.lib")

file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp"
)

if(NOT PROJECT_SOURCES)
    message(FATAL_ERROR "No .cpp files found under '${CMAKE_CURRENT_SOURCE_DIR}/Source'.")
endif()

if(NOT EXISTS "${RAYLIB_INCLUDE_DIR}/raylib.h")
    message(FATAL_ERROR "raylib.h not found in '${RAYLIB_INCLUDE_DIR}'.")
endif()

if(NOT EXISTS "${RAYLIB_LIBRARY}")
    message(FATAL_ERROR "raylib.lib not found at '${RAYLIB_LIBRARY}'.")
endif()

add_executable(ProjectRayfins ${PROJECT_SOURCES})

if(MSVC)
    set_property(TARGET ProjectRayfins PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
endif()

target_include_directories(ProjectRayfins PRIVATE
    "${PROJECT_HEADER_DIR}"
)

target_link_libraries(ProjectRayfins PRIVATE
    "${RAYLIB_LIBRARY}"
)

if(WIN32)
    target_link_libraries(ProjectRayfins PRIVATE
        winmm
        gdi32
        opengl32
    )
endif()

# FBX support is provided by Assimp. OBJ import is built in and always available.
# Visual Studio + vcpkg: vcpkg install assimp:x64-windows
find_package(assimp CONFIG QUIET)
if(TARGET assimp::assimp)
    target_link_libraries(ProjectRayfins PRIVATE assimp::assimp)
    target_compile_definitions(ProjectRayfins PRIVATE RAYFINS_HAS_ASSIMP=1)
    message(STATUS "Rayfins: Assimp found. FBX import/export enabled.")
elseif(TARGET assimp)
    target_link_libraries(ProjectRayfins PRIVATE assimp)
    target_compile_definitions(ProjectRayfins PRIVATE RAYFINS_HAS_ASSIMP=1)
    message(STATUS "Rayfins: Assimp found. FBX import/export enabled.")
else()
    message(STATUS "Rayfins: Assimp not found. OBJ import enabled; FBX import/export requires Assimp.")
endif()

if(MSVC)
    target_compile_options(ProjectRayfins PRIVATE /W4)
else()
    target_compile_options(ProjectRayfins PRIVATE -Wall -Wextra -Wpedantic)
endif()
