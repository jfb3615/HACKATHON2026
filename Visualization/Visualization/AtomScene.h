/**
 * Elias C. Hadjipanayis
 * PHYS3274 Hackathon 2026
 *
 * AtomScene: an Open Inventor scene graph that draws whatever positions it
 * is handed. It never holds a Model -- call show() from the GUI thread with a
 * copy of the positions (e.g. model.getX()).
 */
#pragma once

#include <vector>
#include <Eigen/Dense>
#include <Inventor/nodes/SoSeparator.h>   // full type: callers convert root() to SoNode*

class SoTranslation;
class SoCube;
class SoSphere;

namespace Visualization {

class AtomScene {
public:
    AtomScene();
    ~AtomScene();

    // Owns ref-counted Inventor nodes; copying would double-unref them.
    AtomScene(const AtomScene&) = delete;
    AtomScene& operator=(const AtomScene&) = delete;

    // Hand this to SoQtExaminerViewer::setSceneGraph.
    SoSeparator* root() const;

    // Must be called from the GUI thread only (Coin is not thread-safe).
    void show(const std::vector<Eigen::Vector3d>& positions, double boxLength);

private:
    void buildAtoms(size_t n);
    void buildBox(double L);

    SoSeparator*   _root;
    SoSeparator*   _atoms;          // one child separator per atom
    SoTranslation* _boxCentre;      // SoCube is centred on the origin; shift it to (L/2, L/2, L/2)
    SoCube*        _box;            // wireframe periodic box spanning [0, L]^3
    SoSphere*      _sphere;         // a single sphere node shared by every atom

    std::vector<SoTranslation*> _translations;  // _translations[i] positions atom i
    double _L = -1.0;
};

} // namespace Visualization
