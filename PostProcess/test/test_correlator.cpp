#include "Model/Model.h"
#include "PostProcess/Correlator.h"
#include "QatPlotting/PlotHist1D.h"


#include "QatPlotWidgets/PlotView.h"
#include "QatPlotting/PlotStream.h"

#include <QApplication>
#include <QMainWindow>
#include <QToolBar>
#include <QAction>

#include <iostream> 
int main (int argc, char * * argv) {

    double boxSize = 200.0;

    Model model(boxSize, 2000, 0.5);

    // Correlator corr(model);
    Correlator corr(boxSize, 100);
    corr.addModel(model);
    corr.addModel(model);

    Hist1D g = corr.getPairCorrelation();
    PlotHist1D plotHistogram{g};

  //===============================================
                    //Windowing
  //===============================================

  QApplication     app(argc,argv);
  
  QMainWindow window;
  QToolBar *toolBar=window.addToolBar("Tools");
  QAction  *quitAction=toolBar->addAction("Quit");
  
  quitAction->setShortcut(QKeySequence("q"));
  
  QObject::connect(quitAction, SIGNAL(triggered()), &app, SLOT(quit()));
  

  //===============================================
                    //Plotting
  //===============================================

  PlotView view(plotHistogram.rectHint());
  view.add(&plotHistogram);

  view.yAxisFont().setPointSize(12);
  window.setCentralWidget(&view);

  std::string title = "Pair Correlation Function";
  
  PlotStream titleStream(view.titleTextEdit());
  titleStream << PlotStream::Clear()
	      << PlotStream::Center() 
	      << PlotStream::Family("Sans Serif") 
	      << PlotStream::Size(16)
	      << title
	      << PlotStream::EndP();
  
  
  PlotStream xLabelStream(view.xLabelTextEdit());
  xLabelStream << PlotStream::Clear()
	       << PlotStream::Center()
	       << PlotStream::Family("Sans Serif")
	       << PlotStream::Size(16)
	       << "r/L" 
	       << PlotStream::EndP();
  
  PlotStream yLabelStream(view.yLabelTextEdit());
  yLabelStream << PlotStream::Clear()
	       << PlotStream::Center()
	       << PlotStream::Family("Sans Serif")
	       << PlotStream::Size(16)
	       << "g(r)"
	       << PlotStream::EndP();
  view.show();
  window.show();
  app.exec();

  return 0;
}
