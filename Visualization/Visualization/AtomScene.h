/**
 * Elias C. Hadjipanayis
 * PHYS3274 Hackathon 2026
 *
 * AtomScene: an Open Inventor scene graph of a running Model.
 * It watches the Model through a non-owning pointer: whoever creates the
 * Model owns it and must keep it alive longer than
 * the scene. Every frame, a timer redraws the atoms from model->getX().
 */
#pragma once

#include <vector>
#include <Inventor/nodes/SoSeparator.h>      
#include <Inventor/sensors/SoTimerSensor.h> 

class Model;
class SoTranslation;


class AtomScene {
public:
    explicit AtomScene(Model *model);
    ~AtomScene();

    // Handed to SoQtExaminerViewer::setSceneGraph.
    SoSeparator* getSceneGraph();

private:
    // Moves every atom to the model's current positions 
    void update();

    static void onFrame(void* self, SoSensor*);

    // a copy would double-unref and leave the timer pointing at the old object.
    AtomScene(const AtomScene&) = delete;
    AtomScene& operator=(const AtomScene&) = delete;

    Model*        _model;                       // not owned
    SoSeparator*  _root;
    std::vector<SoTranslation*> _translations;  // _translations[i] positions atom i
    SoTimerSensor _timer;                       // fires onFrame
};


