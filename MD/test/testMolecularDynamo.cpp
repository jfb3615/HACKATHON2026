// SoQt includes
#include <Inventor/Qt/SoQt.h>
#include <Inventor/Qt/viewers/SoQtExaminerViewer.h>
#include <Inventor/sensors/SoTimerSensor.h>
#include <QApplication>
#include <QWidget>

#include "Visualization/AtomScene.h"
#include "MD/MolecularDynamo.h"
#include "Model/Model.h"
#include <random>
#include <thread>
#include <random>
void runWithDynamo(Model * model) {
  double TLiquidPhase{0.751} ;
  double TSolidPhase{0.059};
  std::random_device dev;
  MolecularDynamo dynamo(*model,TSolidPhase,dev());
  int c{0};
  while (1) {
    dynamo.step(0.005);
    if (c++%1000==0) std::cout << "thread: " << std::this_thread::get_id() << " : " << model->temperature() << std::endl;
  }
}


void runModel(Model * model) {
  std::random_device dev;
  std::mt19937 engine(dev());
  std::uniform_real_distribution<double> flat(0,model->getL());
  while (1) {
    for (size_t i=0;i<model->getN();i++) {
      model->move(i,Eigen::Vector3d::Random());
    }
  }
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
  mainwin.resize(800, 800);

  // Initialize SoQt
  SoQt::init(&mainwin);

  // LJ units: N atoms at reduced density rho and temperature T
  const size_t N = 108;
  const double rho = 0.8;
  const double T = 1.0;
  Model  model0(N,rho,T);
  Model  model1(N,rho,T);
  Model  model2(N,rho,T);
  Model  model3(N,rho,T);
 
  std::thread t0(runWithDynamo,&model0);
  std::thread t1{runWithDynamo,&model1};
  std::thread t2{runWithDynamo,&model2};
  std::thread t3{runWithDynamo,&model3};

  

  // The scene only draws what it is handed: feed it model0 from a timer.
  AtomScene scene;
  scene.showAtoms(model0.getX(), model0.getL());

  struct Feed { AtomScene *scene; Model *model; } feed{&scene, &model0};
  SoTimerSensor timer([](void *data, SoSensor *) {
                        auto *f = static_cast<Feed *>(data);
                        f->scene->showAtoms(f->model->getX(), f->model->getL());
                      }, &feed);
  timer.setInterval(1.0 / 30.0);
  timer.schedule();

  // Initialize an examiner viewer:
  SoQtExaminerViewer eviewer(&mainwin);
  eviewer.setDoubleBuffer(false);

  eviewer.setSceneGraph(scene.root());
  eviewer.viewAll();
  eviewer.show();

  // Pop up the main window.
  SoQt::show(&mainwin);

  // Loop until exit.
  SoQt::mainLoop();
  
  for (auto * t : {&t0,&t1,&t2,&t3}) t->join();
  
}
