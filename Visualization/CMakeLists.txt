cmake_minimum_required(VERSION 3.16)
set (target Visualization)
project(bounce LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SoQt CONFIG REQUIRED)
find_package(Eigen3 REQUIRED)
file(GLOB SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_library(${target} SHARED ${SOURCES})
target_include_directories(${target} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"
                                                                             "${CMAKE_CURRENT_SOURCE_DIR}/../Model")
target_link_libraries(${target} PRIVATE Eigen3::Eigen SoQt::SoQt)

file(GLOB BOUNCESOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/test/*.cpp")

add_executable(bounce ${BOUNCESOURCES})
target_link_libraries(bounce PRIVATE SoQt::SoQt Eigen3::Eigen)
target_include_directories(bounce PUBLIC
"${CMAKE_CURRENT_SOURCE_DIR}"
"${CMAKE_CURRENT_SOURCE_DIR}/../Model")

