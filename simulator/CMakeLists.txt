cmake_minimum_required(VERSION 3.16)
project(simulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Eigen3 REQUIRED)
find_package(Threads REQUIRED)

set(ROOT ${CMAKE_CURRENT_SOURCE_DIR})

# runs, results and post-processing over the Model, MC and MD packages; no Qt
add_library(simulatorcore STATIC
  ${ROOT}/src/model/System.cpp
  ${ROOT}/src/mc/TeamSampler.cpp
  ${ROOT}/src/mc/MonteCarlo.cpp
  ${ROOT}/src/md/MolecularDynamics.cpp
  ${ROOT}/src/post/RadialDistribution.cpp
  ${ROOT}/src/post/Statistics.cpp
  ${ROOT}/src/post/Structure.cpp
  ${ROOT}/src/framework/RunConfig.cpp
  ${ROOT}/src/framework/Frame.cpp
  ${ROOT}/src/framework/Recorder.cpp
  ${ROOT}/src/framework/PhaseDiagram.cpp
  ${ROOT}/src/framework/SimulationFactory.cpp
  ${ROOT}/src/framework/Run.cpp
  ${ROOT}/src/framework/RunManager.cpp
  ${ROOT}/src/framework/Results.cpp
  ${ROOT}/src/framework/Data.cpp)
target_include_directories(simulatorcore PUBLIC
  ${ROOT}/src/model ${ROOT}/src/md ${ROOT}/src/mc ${ROOT}/src/post ${ROOT}/src/framework)
target_link_libraries(simulatorcore PUBLIC Model MC MD Eigen3::Eigen Threads::Threads)

add_executable(argonbatch ${ROOT}/apps/argonbatch.cpp)
target_link_libraries(argonbatch PRIVATE simulatorcore)

add_executable(argondata ${ROOT}/apps/argondata.cpp)
target_link_libraries(argondata PRIVATE simulatorcore)

enable_testing()
foreach(name framework post)
  add_executable(test_${name} ${ROOT}/tests/test_${name}.cpp)
  target_link_libraries(test_${name} PRIVATE simulatorcore)
  add_test(NAME ${name} COMMAND test_${name})
endforeach()

# the window: Qt and Qat; Coin for the scene the Visualization package fills
option(SIMULATOR_GUI "Build the window" ON)
if(SIMULATOR_GUI)
  find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
  find_package(Qat REQUIRED)
  find_package(SoQt REQUIRED)
  set(CMAKE_BUILD_RPATH "${Qat_DIR}/../..")
  set(CMAKE_AUTOMOC ON)

  add_library(simulatorvis STATIC
    ${ROOT}/src/vis/MoleculeScene.cpp
    ${ROOT}/src/vis/AtomColours.cpp
    ${ROOT}/src/vis/MoleculeViewer.cpp
    ${ROOT}/src/vis/OffscreenRenderer.cpp)
  target_include_directories(simulatorvis PUBLIC ${ROOT}/src/vis ${ROOT}/src/gui)
  target_link_libraries(simulatorvis PUBLIC simulatorcore SoQt::SoQt Qt6::Widgets Qt6::Gui)
  target_compile_definitions(simulatorvis PUBLIC ARGON_OFFSCREEN)
  if(APPLE)
    # macOS has no CGL pbuffers any more: draw off screen through a Qt OpenGL context
    find_package(Qt6 REQUIRED COMPONENTS OpenGL)
    target_link_libraries(simulatorvis PUBLIC Qt6::OpenGL)
    target_compile_definitions(simulatorvis PUBLIC ARGON_OFFSCREEN_QT)
  endif()

  add_library(simulatorgui STATIC
    ${ROOT}/src/gui/MainWindow.cpp
    ${ROOT}/src/gui/RunDialog.cpp
    ${ROOT}/src/gui/Plotables.cpp
    ${ROOT}/src/gui/PlotPane.cpp
    ${ROOT}/src/gui/SeriesPlot.cpp
    ${ROOT}/src/gui/Chart.cpp
    ${ROOT}/src/gui/PhaseDiagramWidget.cpp
    ${ROOT}/src/gui/StagePanel.cpp
    ${ROOT}/src/gui/Explorer.cpp
    ${ROOT}/src/gui/Intro.cpp
    ${ROOT}/src/gui/GifWriter.cpp)
  target_include_directories(simulatorgui PUBLIC ${ROOT}/src/gui)
  target_compile_definitions(simulatorgui PUBLIC ARGON_FONT_DIR="${ROOT}/fonts")
  target_link_libraries(simulatorgui PUBLIC simulatorvis simulatorcore
    Qat::QatPlotWidgets Qat::QatPlotting Qat::QatDataAnalysis Qat::QatGenericFunctions
    Qt6::Widgets Qt6::Gui Qt6::Core)

  add_executable(argon ${ROOT}/apps/argon.cpp)
  target_link_libraries(argon PRIVATE simulatorgui)

  add_executable(animate ${ROOT}/apps/animate.cpp)
  target_link_libraries(animate PRIVATE simulatorgui)

  add_executable(test_gui ${ROOT}/tests/test_gui.cpp)
  target_include_directories(test_gui PRIVATE ${ROOT}/tests)
  target_link_libraries(test_gui PRIVATE simulatorgui)
  add_test(NAME gui COMMAND test_gui)
  set_tests_properties(gui PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
