// The 3D view on the stage. Stand-in until the Visualization package is in;
// that one keeps this interface
#ifndef MOLECULEVIEWER_H
#define MOLECULEVIEWER_H
#include "AtomColours.h"
#include "Frame.h"
#include "MoleculeScene.h"
#include <QWidget>
#include <functional>
#include <vector>

class QLabel;
class QEvent;
class SoQtExaminerViewer;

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
    static int onEvent(void* self, QEvent* event);   // SoQt's event callback (SbBool is int)

    MoleculeScene _scene;
    QLabel* _numbers;
    std::function<void(int)> _picked;
    SoQtExaminerViewer* _viewer = nullptr;       // deleted before _scene
    double _aimedSeen = -1, _aimedBox = -1;      // what the camera was last fitted to
};

#endif
