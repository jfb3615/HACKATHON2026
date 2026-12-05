cmake_minimum_required(VERSION 3.16)

project(HACKATHON2026 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_BUILD_TYPE Release)

# every program lands in build/bin; "ctest --test-dir build" runs the tests
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
enable_testing()

add_subdirectory(Model)
add_subdirectory(MC)
add_subdirectory(MD)
add_subdirectory(PostProcess)
add_subdirectory(Visualization)
add_subdirectory(simulator)
