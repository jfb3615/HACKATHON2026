cmake_minimum_required(VERSION 3.16)
set (target PostProcess)
project(testPostProcess LANGUAGES CXX)


set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Eigen3 REQUIRED)


find_package(Qat                 REQUIRED)

set(CMAKE_MACOSX_RPATH 1)
set(CMAKE_BUILD_RPATH "${CMAKE_INSTALL_PREFIX}/${CMAKE_BUILD_LIBDIR}:${Qat_DIR}/../..")

file(GLOB SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_library(${target} SHARED ${SOURCES})
target_include_directories(${target} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/PostProcess" "${CMAKE_CURRENT_SOURCE_DIR}/../Model")
target_link_libraries(${target} PUBLIC Eigen3::Eigen Qat::QatDataAnalysis )

file(GLOB TESTPOSTPROCESSSOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/test/*.cpp")

find_package(Qat REQUIRED)
set(CMAKE_BUILD_RPATH "${Qat_DIR}/../..")
set(CMAKE_INSTALL_RPATH "${Qat_DIR}/../..")

add_executable(testPostProcess ${TESTPOSTPROCESSSOURCES})
target_link_libraries(testPostProcess PUBLIC Model PostProcess Eigen3::Eigen Qat::QatDataAnalysis Qat::QatPlotting
                        Qat::QatPlotWidgets Qat::QatGenericFunctions Qt6::Widgets Qt6::Gui Qt6::Core)
target_include_directories(testPostProcess PUBLIC
"${CMAKE_CURRENT_SOURCE_DIR}"
"${CMAKE_CURRENT_SOURCE_DIR}/../Model")



install( TARGETS testPostProcess
         EXPORT ${PROJECT_NAME}-export
         RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
         COMPONENT Runtime )


install( TARGETS ${target}
         EXPORT ${PROJECT_NAME}-export
         RUNTIME DESTINATION ${CMAKE_INSTALL_LIBDIR}
         COMPONENT Runtime )



