cmake_minimum_required(VERSION 3.16)
project(Sudoku C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Ensure CMake (including CLion's bundled CMake) finds MSYS2 UCRT64 packages
if(WIN32 AND EXISTS "C:/msys64/ucrt64/lib/cmake/raylib")
    list(APPEND CMAKE_PREFIX_PATH "C:/msys64/ucrt64")
endif()

# Locate Raylib installed via MSYS2 UCRT64
find_package(raylib REQUIRED)

# Phase 7+ complete GUI target (Raylib)
add_executable(sudoku
    src/main.c
    src/sudoku.c
    src/linked_list.c
    src/file_manager.c
    src/game.c
    src/menu.c
    src/input.c
    src/rendering.c
    src/audio.c
)

target_include_directories(sudoku PRIVATE include)
target_link_libraries(sudoku PRIVATE raylib)

# Phase 2-5 console test target (pure standard C, no Raylib required)
add_executable(sudoku_console
    src/console_main.c
    src/sudoku.c
    src/game.c
    src/linked_list.c
    src/file_manager.c
    src/menu.c
)

target_include_directories(sudoku_console PRIVATE include)

# Enable helpful compiler warnings on GCC/MinGW
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(sudoku PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(sudoku_console PRIVATE -Wall -Wextra -Wpedantic)
endif()
