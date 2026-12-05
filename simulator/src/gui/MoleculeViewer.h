// The 3D view on the stage: an examiner viewer of the Visualization package's MoleculeScene
#ifndef MOLECULEVIEWER_H
#define MOLECULEVIEWER_H
#include "AtomColours.h"
#include "CutoffBar.h"
#include "Frame.h"
#include "Visualization/MoleculeScene.h"
#include <QWidget>
#include <functional>
#include <vector>

class QLabel;
class QEvent;
class QTimer;
class SoQtExaminerViewer;
class SoSeparator;

class MoleculeViewer : public QWidget {
public:
    explicit MoleculeViewer(QWidget* parent = nullptr);
    ~MoleculeViewer() override;

    void showFrame(const Frame& frame, Colouring colouring);
    void showAtoms(const std::vector<Eigen::Vector3d>& positions, double boxLength);

    MoleculeScene& scene() { return _scene; }

    // called with the atom that is double-clicked, -1 for none
    void onPick(std::function<void(int)> picked) { _picked = std::move(picked); }

    static double radiusFor(double boxLength);   // sigma

private:
    void aim();                                  // fit the camera to what is shown
    void glide();                                // one step of the camera towards _distance
    static int onEvent(void* self, QEvent* event);   // SoQt's event callback (SbBool is int)

    MoleculeScene _scene;
    CutoffBar _cutoff;
    SoSeparator* _root;                          // the scene and the cutoff bar
    QLabel* _numbers;
    std::function<void(int)> _picked;
    SoQtExaminerViewer* _viewer = nullptr;       // deleted before _scene
    double _aimedSeen = -1, _aimedBox = -1;      // what the camera was last fitted to
    double _distance = 0;                        // where the camera is going, from the middle of the box
    QTimer* _glider;                             // takes it there in under a second, not at once
};

#endif
