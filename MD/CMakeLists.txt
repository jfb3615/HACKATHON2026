cmake_minimum_required(VERSION 3.16)
set (target MD)
project(${target} LANGUAGES CXX)

set(CMAKE_BUILD_TYPE Release)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Eigen3 REQUIRED)


set(CMAKE_MACOSX_RPATH 1)
set(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}")



file(GLOB SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_library(${target} SHARED ${SOURCES})
target_include_directories(${target} PUBLIC
"${CMAKE_CURRENT_SOURCE_DIR}"
"${CMAKE_CURRENT_SOURCE_DIR}/../Model")
target_link_libraries(${target} PUBLIC Model Eigen3::Eigen )

file(GLOB TESTSOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/test/*.cpp")


add_executable ("test${target}" ${TESTSOURCES})
target_include_directories("test${target}" PUBLIC
"${CMAKE_CURRENT_SOURCE_DIR}"
"${CMAKE_CURRENT_SOURCE_DIR}/../Model")

target_link_libraries ("test${target}" PRIVATE ${target} Visualization Model Eigen3::Eigen  )



install( TARGETS test${target}
EXPORT ${PROJECT_NAME}-export
RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
         COMPONENT Runtime )


install( TARGETS ${target}
         EXPORT ${PROJECT_NAME}-export
         RUNTIME DESTINATION ${CMAKE_INSTALL_LIBDIR}
         COMPONENT Runtime )



