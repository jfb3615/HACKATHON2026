// SoQt includes
#include <Inventor/Qt/SoQt.h>
#include <Inventor/Qt/viewers/SoQtExaminerViewer.h>
#include <QApplication>
#include <QWidget>

#include "Visualization/AtomScene.h"
#include "MD/MolecularDynamo.h"
#include "Model/Model.h"
#include <random>
#include <thread>
#include <random>
void runWithDynamo(Model * model) {
  double TLiquidPhase{0.751};
  std::random_device dev;
  MolecularDynamo dynamo(*model,TLiquidPhase,dev());
  int c{0};
  while (1) {
    dynamo.step(0.00005);
    if (c++%1000==0) std::cout << model->temperature() << std::endl;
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
  //std::thread t1{runModel,&model1};
  //std::thread t2{runModel,&model2};
  //std::thread t3{runModel,&model3};

  

  AtomScene scene(&model0);
    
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
  t0.join();
  //for (auto * t : {&t0,&t1,&t2,&t3}) t->join();
  
}
