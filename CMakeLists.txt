# CMakeLists.txt for Gomoku AI Battle System
cmake_minimum_required(VERSION 3.15)
project(Gomoku VERSION 1.0.0 LANGUAGES CXX)

# C++17 standard requirement
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler-specific options
if(MSVC)
    # MSVC compiler flags
    add_compile_options(/W4 /WX)          # Warning level 4, warnings as errors
    add_compile_options(/utf-8)           # UTF-8 source file encoding
    add_compile_options(/permissive-)     # Strict C++ conformance
elseif(MINGW OR CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    # MinGW/GCC compiler flags
    add_compile_options(-Wall -Wextra -Werror)  # All warnings, warnings as errors
    add_compile_options(-pedantic)              # Strict ISO C++ compliance
endif()

# Build type default
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# Find Threads package (for std::thread, std::mutex)
find_package(Threads REQUIRED)

# Source files
set(GOMOKU_SOURCES
    src/zobrist.cpp
    src/transposition_table.cpp
    src/move.cpp
    src/board.cpp
    src/evaluator.cpp
    src/ai_player.cpp
    src/game.cpp
    src/ui_console.cpp
    src/timer.cpp
)

# Main executable (Console version)
add_executable(gomoku src/main.cpp ${GOMOKU_SOURCES})

# Link Threads library
target_link_libraries(gomoku Threads::Threads)

# Graphics executable (EasyX version) - Optional
option(BUILD_GRAPHICS "Build graphics version with EasyX" OFF)

if(BUILD_GRAPHICS)
    set(GOMOKU_GRAPHICS_SOURCES
        src/zobrist.cpp
        src/transposition_table.cpp
        src/move.cpp
        src/board.cpp
        src/evaluator.cpp
        src/ai_player.cpp
        src/game.cpp
        src/ui_graphics.cpp
        src/timer.cpp
    )

    add_executable(gomoku_graphics src/main_graphics.cpp ${GOMOKU_GRAPHICS_SOURCES})

    # 为图形版本禁用C4201警告（EasyX库的无名称结构/联合）
    # 启用Unicode支持
    if(MSVC)
        target_compile_options(gomoku_graphics PRIVATE /wd4201)
        target_compile_definitions(gomoku_graphics PRIVATE UNICODE _UNICODE)
    endif()

    # Link EasyX library (graphics.lib is usually in system path after EasyX installation)
    target_link_libraries(gomoku_graphics Threads::Threads)

    message(STATUS "Building graphics version with EasyX")
endif()

# GoogleTest integration
option(BUILD_TESTS "Build test suite" ON)

if(BUILD_TESTS)
    # FetchContent for GoogleTest
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.14.0
    )

    # For Windows: Prevent overriding the parent project's compiler/linker settings
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    # Enable testing
    enable_testing()

    # Test files
    add_executable(gomoku_tests
        tests/test_types.cpp
        tests/test_move.cpp
        tests/test_board.cpp
        tests/test_evaluator.cpp
        tests/test_ai_player.cpp
        tests/test_game.cpp
        tests/test_timer.cpp
        ${GOMOKU_SOURCES}
    )

    # Link GoogleTest
    target_link_libraries(gomoku_tests gtest_main Threads::Threads)

    # Register tests
    include(GoogleTest)
    gtest_discover_tests(gomoku_tests)
endif()

# Installation rules (optional)
# install(TARGETS gomoku DESTINATION bin)

# Print configuration summary
message(STATUS "")
message(STATUS "Gomoku AI Battle System Configuration:")
message(STATUS "  CMake version: ${CMAKE_VERSION}")
message(STATUS "  Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "  C++ standard: C++${CMAKE_CXX_STANDARD}")
message(STATUS "  Build tests: ${BUILD_TESTS}")
message(STATUS "")
