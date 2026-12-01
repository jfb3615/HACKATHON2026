/**
 * Elias C. Hadjipanayis
 * 12/1/2026
 * PHYS3274 Hackaton 2026
 * Thermodynamics of Argon
 */

// SoQt includes
#include <Inventor/Qt/SoQt.h>
#include <Inventor/Qt/viewers/SoQtExaminerViewer.h>
#include "Visualization/visualization.h"
#include <Inventor/sensors/SoTimerSensor.h>
#include <Inventor/nodes/SoSeparator.h>
#include <QApplication> 
#include <QWidget> 
namespace Vis = Visualization; // Shorthand

int main(int argc, char **argv)
{
#ifndef __APPLE__
    setenv("QT_QPA_PLATFORM","xcb",0);
#endif
    // Initialize the Qt system:
    QApplication app(argc, argv);

    // Make a main window:
    QWidget mainwin;
    mainwin.resize(Vis::WINDOW_SIZE, Vis::WINDOW_SIZE);

    // Initialize SoQt 
    SoQt::init(&mainwin);

    // The root of a scene graph
    SoSeparator *root = new SoSeparator;
    root->ref();

    // Initialize an examiner viewer:
    SoQtExaminerViewer * eviewer = new SoQtExaminerViewer(&mainwin);
#ifndef __APPLE__
    eviewer->setDoubleBuffer(false); // Needed for Wayland window manager.
#endif

    // send events to the scene graph instead of the camera controls
    eviewer->setSceneGraph(root);
    eviewer->setViewing(false);

    // Schedule the update right here: 
    SoTimerSensor * timerSensor = new SoTimerSensor;
    // Uncomment when working    timerSensor->setFunction(callback);
    timerSensor->setInterval(Vis::TIME_STEP);
    // uncomment when working timerSensor->setData(&balls);
    timerSensor->schedule();
  
    // Pop up the main window.
    SoQt::show(&mainwin);

    // Loop until exit.
    SoQt::mainLoop();

    // Clean up resources.
    delete timerSensor;
    delete eviewer;
    root->unref();
    return 1;
}
