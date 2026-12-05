/**
 * Elias C. Hadjipanayis
 * PHYS3274 Hackathon 2026
 *
 * AtomScene: an Open Inventor scene graph that draws whatever it is given.
 * It holds no Model and no timer. The caller decides when to redraw
 * (always from the GUI thread) and passes a snapshot of positions and the
 * box length to showAtoms(). Everything is in LJ units, positions in [0, L).
 */
#pragma once

#include <vector>
#include <Eigen/Dense>
#include <Inventor/nodes/SoSeparator.h>   // full type: callers convert root() to SoNode*

class SoTranslation;
class SoCube;
class SoSphere;

class AtomScene {
public:
    AtomScene();
    ~AtomScene();

    // Moves the atoms to `positions` and resizes the box to `boxLength`.
    // Atom nodes are built once and only rebuilt if the number of atoms changes.
    void showAtoms(const std::vector<Eigen::Vector3d>& positions, double boxLength);

    void setAtomRadius(double radius);

    // Hand this to SoQtExaminerViewer::setSceneGraph.
    SoSeparator* root() const;

private:
    void buildAtoms(size_t n);
    void resizeBox(double L);

    // We own a ref on the root (and the shared sphere):
    // a copy would unref them twice.
    AtomScene(const AtomScene&) = delete;
    AtomScene& operator=(const AtomScene&) = delete;

    SoSeparator*   _root;
    SoSeparator*   _atoms;         // one child separator per atom
    SoSphere*      _sphere;        // one sphere node shared by every atom
    SoTranslation* _boxCentre;     // SoCube spans [-L/2, L/2]; shift it to [0, L]
    SoCube*        _box;
    std::vector<SoTranslation*> _translations;  // _translations[i] positions atom i
    double         _L = -1.0;      // box length currently drawn
};
