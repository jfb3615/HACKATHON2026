cmake_minimum_required(VERSION 3.16)
set (target simulator)
project(${target} LANGUAGES CXX)

set(CMAKE_BUILD_TYPE Release)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Eigen3 REQUIRED)

# interfaces and adapters, shared by the tests and the program with the
# window.  PostProcess and Visualization get linked here once they build.
file(GLOB SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
add_library(simulatorcore STATIC ${SOURCES})
target_include_directories(simulatorcore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(simulatorcore PUBLIC Model MC Eigen3::Eigen)

add_executable(testInterfaces "${CMAKE_CURRENT_SOURCE_DIR}/test/testInterfaces.cpp")
target_link_libraries(testInterfaces PRIVATE simulatorcore)
