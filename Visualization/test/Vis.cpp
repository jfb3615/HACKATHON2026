// SoQt includes
#include <Inventor/Qt/SoQt.h>
#include <Inventor/Qt/viewers/SoQtExaminerViewer.h>
#include <QApplication>
#include <QWidget>

#include "Visualization/AtomScene.h"
#include "Model/Model.h"

constexpr int WINDOW_SIZE = 1200;            // px

int main(int argc, char **argv)
{
#ifndef __APPLE__
  setenv("QT_QPA_PLATFORM","xcb",0);
#endif

  // Initialize the Qt system:
  QApplication app(argc, argv);

  // Make a main window:
  QWidget mainwin;
  mainwin.resize(WINDOW_SIZE, WINDOW_SIZE);

  // Initialize SoQt
  SoQt::init(&mainwin);

  const size_t N = 108;
  const double rho = 0.8;
  const double T = 1.0;
  Model model(N, rho, T);

  AtomScene scene(&model);

  // Initialize an examiner viewer:
  SoQtExaminerViewer eviewer(&mainwin);
  eviewer.setDoubleBuffer(false);

  eviewer.setSceneGraph(scene.getSceneGraph());
  eviewer.viewAll();
  eviewer.show();

  // Pop up the main window.
  SoQt::show(&mainwin);

  // Loop until exit.
  SoQt::mainLoop();
}
