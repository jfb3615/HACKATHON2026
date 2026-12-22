cmake_minimum_required(VERSION 3.16)
project(simulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Eigen3 REQUIRED)
find_package(Threads REQUIRED)

set(ROOT ${CMAKE_CURRENT_SOURCE_DIR})


set(CMAKE_MACOSX_RPATH 1)
set(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR};${Qat_DIR}/../..")
# runs and results over the Model, MC, MD and PostProcess packages; no window
add_library(simulatorcore STATIC
  ${ROOT}/src/adapters/System.cpp
  ${ROOT}/src/adapters/TeamSampler.cpp
  ${ROOT}/src/adapters/MonteCarlo.cpp
  ${ROOT}/src/adapters/MolecularDynamics.cpp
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
  ${ROOT}/src/adapters ${ROOT}/src/framework)
target_link_libraries(simulatorcore PUBLIC Model MC MD PostProcess Eigen3::Eigen Threads::Threads)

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

# the window: Qt and Qat, with the 3D scene of the Visualization package
option(SIMULATOR_GUI "Build the window" ON)
if(SIMULATOR_GUI)
  find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
  find_package(Qat REQUIRED)
  find_package(SoQt REQUIRED)
  set(CMAKE_BUILD_RPATH "${CMAKE_INSTALL_BINDIR}:${Qat_DIR}/../..")
  set(CMAKE_AUTOMOC ON)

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
    ${ROOT}/src/gui/GifWriter.cpp
    ${ROOT}/src/gui/AtomColours.cpp
    ${ROOT}/src/gui/MoleculeViewer.cpp
    ${ROOT}/src/gui/CutoffBar.cpp)
  target_include_directories(simulatorgui PUBLIC ${ROOT}/src/gui)
  target_compile_definitions(simulatorgui PUBLIC ARGON_FONT_DIR="${ROOT}/fonts")
  target_link_libraries(simulatorgui PUBLIC Visualization simulatorcore SoQt::SoQt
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

  
  install( TARGETS argon
  	    EXPORT ${PROJECT_NAME}-export
   	    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
   	    COMPONENT Runtime )

  install( TARGETS argonbatch
  	    EXPORT ${PROJECT_NAME}-export
   	    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
   	    COMPONENT Runtime )

  install( TARGETS argondata
  	    EXPORT ${PROJECT_NAME}-export
   	    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
   	    COMPONENT Runtime )

  install( TARGETS animate
  	    EXPORT ${PROJECT_NAME}-export
   	    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
   	    COMPONENT Runtime )

  install( DIRECTORY ${ROOT}/config
           DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/hackathon2026
           COMPONENT Runtime )
endif()

