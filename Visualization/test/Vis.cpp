// SoQt includes
#include <Inventor/Qt/SoQt.h>
#include <Inventor/Qt/viewers/SoQtExaminerViewer.h>
#include <QApplication>
#include <QWidget>
#include <Inventor/sensors/SoTimerSensor.h>

#include "Visualization/AtomScene.h"
#include "Visualization/visualization.h"
#include "Model/Model.h"


struct FrameData {
  Model* model;
  Visualization::AtomScene* scene;
};

static void onFrame(void* data, SoSensor*)
{
  auto* d = static_cast<FrameData*>(data);
  d->scene->show(d->model->getX(), d->model->getL());
}

int main(int argc, char **argv)
{
#ifndef __APPLE__
  setenv("QT_QPA_PLATFORM","xcb",0);
#endif

  // Initialize the Qt system:
  QApplication app(argc, argv);

  // Make a main window:
  QWidget mainwin;
  mainwin.resize(Visualization::WINDOW_SIZE, Visualization::WINDOW_SIZE);

  // Initialize SoQt
  SoQt::init(&mainwin);

  // LJ units: N atoms at reduced density rho and temperature T
  const size_t N = 108;
  const double rho = 0.8;
  const double T = 1.0;
  Model model(N, rho, T);

  Visualization::AtomScene scene;
  scene.show(model.getX(), model.getL());   // so viewAll() frames the real box
  
  FrameData frame{&model, &scene};
  SoTimerSensor timer(onFrame, &frame);
  timer.setInterval(Visualization::FRAME_INTERVAL);
  timer.schedule();

  // Initialize an examiner viewer:
  SoQtExaminerViewer eviewer(&mainwin);
  eviewer.setDoubleBuffer(false); // Needed for Wayland window manager.

  eviewer.setSceneGraph(scene.root());
  eviewer.viewAll();
  eviewer.show();

  // Pop up the main window.
  SoQt::show(&mainwin);

  // Loop until exit.
  SoQt::mainLoop();
}
