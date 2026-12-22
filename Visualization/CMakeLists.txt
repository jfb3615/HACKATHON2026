cmake_minimum_required(VERSION 3.16)
set (target Visualization)
project(Vis LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SoQt CONFIG REQUIRED)
find_package(Eigen3 REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Gui)

set(CMAKE_MACOSX_RPATH 1)
set(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}")


# Library: draws whatever positions and box length it is handed.
# It does not link Model -- the scene never touches a running simulation.
file(GLOB SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_library(${target} SHARED ${SOURCES})
target_include_directories(${target} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(${target} PUBLIC Eigen3::Eigen SoQt::SoQt Qt6::Gui)

# OffscreenRenderer draws without a window. macOS has no CGL pbuffers any more,
# so there it draws through a Qt OpenGL context.
target_compile_definitions(${target} PUBLIC ARGON_OFFSCREEN)
if(APPLE)
  find_package(Qt6 REQUIRED COMPONENTS OpenGL)
  target_link_libraries(${target} PUBLIC Qt6::OpenGL)
  target_compile_definitions(${target} PUBLIC ARGON_OFFSCREEN_QT)
endif()

# Test harness: owns the Models, reads one on a timer and passes the data on.
file(GLOB VISSOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/test/*.cpp")

add_executable(testVisualization ${VISSOURCES})
target_link_libraries(testVisualization PRIVATE ${target} Model)


install( TARGETS testVisualization
         EXPORT ${PROJECT_NAME}-export
         RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
         COMPONENT Runtime )


install( TARGETS ${target}
         EXPORT ${PROJECT_NAME}-export
         RUNTIME DESTINATION ${CMAKE_INSTALL_LIBDIR}
         COMPONENT Runtime )

