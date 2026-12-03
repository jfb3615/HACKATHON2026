cmake_minimum_required(VERSION 3.16)
set (target PostProcess)
project(corrtest LANGUAGES CXX)


set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Eigen3 REQUIRED)


find_package(Qat                 REQUIRED)

set(CMAKE_MACOSX_RPATH 1)
set(CMAKE_BUILD_RPATH "${Qat_DIR}/../..")


file(GLOB SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_library(${target} SHARED ${SOURCES})
target_include_directories(${target} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/PostProcess" "${CMAKE_CURRENT_SOURCE_DIR}/../Model")
target_link_libraries(${target} PUBLIC Eigen3::Eigen Qat::QatDataAnalysis )

file(GLOB CORRTESTSOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/test/*.cpp")

find_package(Qat REQUIRED)
set(CMAKE_BUILD_RPATH "${Qat_DIR}/../..")

add_executable(corrtest ${CORRTESTSOURCES})
target_link_libraries(corrtest PRIVATE Model PostProcess Eigen3::Eigen Qat::QatDataAnalysis Qat::QatPlotting
                        Qat::QatPlotWidgets Qat::QatPlotting Qt6::Widgets Qt6::Gui Qt6::Core)
target_include_directories(corrtest PUBLIC
"${CMAKE_CURRENT_SOURCE_DIR}"
"${CMAKE_CURRENT_SOURCE_DIR}/../Model")
