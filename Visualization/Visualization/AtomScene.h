/**
 * Elias C. Hadjipanayis
 * PHYS3274 Hackathon 2026
 *
 * AtomScene: an Open Inventor scene graph that draws whatever positions it
 * is handed. It never holds a Model -- either call show() yourself from the
 * GUI thread, or give animate() a function that returns a fresh copy of the
 * positions (e.g. [&model]{ return model.getX(); }) and it polls it every frame.
 */
#pragma once

#include <vector>
#include <functional>
#include <Eigen/Dense>
#include <Inventor/nodes/SoSeparator.h>      // full type: callers convert root() to SoNode*
#include <Inventor/sensors/SoTimerSensor.h>  // held by value

#include "Visualization/visualization.h"

class SoTranslation;
class SoCube;
class SoSphere;

namespace Visualization {

class AtomScene {
public:
    // Returns a snapshot of the positions; called on the GUI thread each frame.
    using PositionSource = std::function<std::vector<Eigen::Vector3d>()>;

    AtomScene();
    ~AtomScene();

    // Hand this to SoQtExaminerViewer::setSceneGraph.
    SoSeparator* root() const;

    // Must be called from the GUI thread only (Coin is not thread-safe).
    void show(const std::vector<Eigen::Vector3d>& positions, double boxLength);

    // Draws one frame immediately (so viewAll() sees the real box), then
    // redraws from `source` every `interval` seconds once SoQt::mainLoop() runs.
    void animate(PositionSource source, double boxLength, double interval = FRAME_INTERVAL);
    void stop();

private:
    void buildAtoms(size_t n);
    void buildBox(double L);
    // Owns ref-counted Inventor nodes, and the timer holds `this`:
    // copying (or moving) would double-unref and leave a dangling pointer.
    AtomScene(const AtomScene&) = delete;
    AtomScene& operator=(const AtomScene&) = delete;
    static void onFrame(void* self, SoSensor*);

    SoSeparator*   _root;
    SoSeparator*   _atoms;          // one child separator per atom
    SoTranslation* _boxCentre;      // SoCube is centred on the origin; shift it to (L/2, L/2, L/2)
    SoCube*        _box;            // wireframe periodic box spanning [0, L]^3
    SoSphere*      _sphere;         // a single sphere node shared by every atom

    std::vector<SoTranslation*> _translations;  // _translations[i] positions atom i
    double _L = -1.0;

    SoTimerSensor  _timer;          // fires onFrame on the GUI thread
    PositionSource _source;
    double         _sourceL = 0.0;
};

} // namespace Visualization
