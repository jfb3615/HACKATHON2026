cmake_minimum_required(VERSION 3.16)
set (target Visualization)
project(Vis LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SoQt CONFIG REQUIRED)
find_package(Eigen3 REQUIRED)

# Library: draws a Model it is given a (non-owning) pointer to.
file(GLOB SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_library(${target} SHARED ${SOURCES})
target_include_directories(${target} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(${target} PUBLIC Eigen3::Eigen SoQt::SoQt Model)

# Test harness: owns the Model and hands the scene a pointer to it.
file(GLOB VISSOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/test/*.cpp")

add_executable(Vis ${VISSOURCES})
target_link_libraries(Vis PRIVATE ${target} Model)
