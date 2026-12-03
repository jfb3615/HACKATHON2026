cmake_minimum_required(VERSION 3.16)
set (target Visualization)
project(Vis LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SoQt CONFIG REQUIRED)
find_package(Eigen3 REQUIRED)

# Library: draws whatever positions it is handed. It deliberately does NOT
# link Model -- the scene must never hold a reference to a running Model.
file(GLOB SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_library(${target} SHARED ${SOURCES})
target_include_directories(${target} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(${target} PUBLIC Eigen3::Eigen SoQt::SoQt)

# Test harness: owns a Model, runs it in a thread, feeds the scene each frame.
file(GLOB VISSOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/test/*.cpp")

add_executable(Vis ${VISSOURCES})
target_link_libraries(Vis PRIVATE ${target} Model)
