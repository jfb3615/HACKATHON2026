// The 3D view on the stage: an examiner viewer of the scene
#include "MoleculeViewer.h"
#include "Theme.h"
#include <Inventor/actions/SoGLRenderAction.h>
#include <Inventor/Qt/SoQt.h>
#include <Inventor/Qt/viewers/SoQtExaminerViewer.h>
#include <Inventor/SbViewportRegion.h>
#include <Inventor/SoSceneManager.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <Inventor/nodes/SoSeparator.h>
#include <QEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double AZIMUTH = 32.0, ELEVATION = 22.0;   // the first look, as withCamera()

// SoQt needs init() once before any viewer; the app never calls it itself
void startSoQt() {
    static bool started = false;
    if (started) return;
    started = true;
    SoQt::init(new QWidget);   // a hidden holder that lives as long as the program
}

}   // namespace

MoleculeViewer::MoleculeViewer(QWidget* parent) : QWidget(parent) {
    startSoQt();

    auto* holder = new QWidget;
    _numbers = new QLabel;
    _numbers->setFont(Theme::caps(8));
    _numbers->setAlignment(Qt::AlignCenter);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(holder, 1);
    layout->addWidget(_numbers);

    _viewer = new SoQtExaminerViewer(holder);
    _viewer->setDoubleBuffer(false);
    _viewer->setDecoration(false);
    _viewer->setBackgroundColor(SbColor(float(Theme::BACKGROUND.redF()), float(Theme::BACKGROUND.greenF()),
                                        float(Theme::BACKGROUND.blueF())));
    _viewer->setTransparencyType(SoGLRenderAction::SORTED_OBJECT_BLEND);   // faded atoms see-through
    _scene.setScaleBarShown(false);   // the interaction range gives the scale
    _root = new SoSeparator;
    _root->ref();
    _root->addChild(_scene.root());
    _root->addChild(_cutoff.node());
    _viewer->setSceneGraph(_root);
    _viewer->setEventCallback(&MoleculeViewer::onEvent, this);
    _glider = new QTimer(this);
    _glider->setInterval(16);
    connect(_glider, &QTimer::timeout, this, &MoleculeViewer::glide);
}

MoleculeViewer::~MoleculeViewer() {
    delete _viewer;   // lets go of the scene graph before _scene does
    _root->unref();
}

// atoms at their true size: a sphere of diameter sigma, in a gas as in a crystal
double MoleculeViewer::radiusFor(double) {
    return 0.5;
}

void MoleculeViewer::showFrame(const Frame& frame, Colouring colouring) {
    showAtoms(frame.positions, frame.boxLength);
    _scene.colourAtoms(AtomColours::of(frame, colouring));
}

void MoleculeViewer::showAtoms(const std::vector<Eigen::Vector3d>& positions, double boxLength) {
    _scene.setAtomRadius(radiusFor(boxLength));
    _scene.showAtoms(positions, boxLength);
    _cutoff.place(_scene);
    _numbers->setText(QString("%1 ATOMS   L = %2").arg(positions.size()).arg(boxLength, 0, 'f', 2));
    aim();
}

// Look at the middle of the box from far enough back that the whole of what
// is shown fits at the reference scale, so a shrinking box is seen to shrink.
// The direction is the first look, and after that whatever the user turned it to.
void MoleculeViewer::aim() {
    const double L = _scene.boxLength();
    if (L <= 0) return;
    const double seen = std::max(L, _scene.referenceLength()) * _scene.images();
    if (seen == _aimedSeen && L == _aimedBox) return;

    SoCamera* camera = _viewer->getCamera();
    if (!camera) return;
    const SbVec3f middle(float(L / 2), float(L / 2), float(L / 2));
    SbVec3f towards;   // from the middle to the camera
    if (_aimedSeen < 0) {
        const double a = AZIMUTH * PI / 180, e = ELEVATION * PI / 180;
        towards.setValue(float(std::cos(e) * std::sin(a)), float(std::sin(e)), float(std::cos(e) * std::cos(a)));
    } else {
        camera->orientation.getValue().multVec(SbVec3f(0, 0, 1), towards);   // a camera looks down its -z
    }
    double angle = 30 * PI / 180;
    if (camera->isOfType(SoPerspectiveCamera::getClassTypeId()))
        angle = static_cast<SoPerspectiveCamera*>(camera)->heightAngle.getValue();
    const double reach = 0.5 * std::sqrt(3.0) * seen + _scene.atomRadius();
    _distance = reach / std::sin(0.5 * angle);
    const bool first = _aimedSeen < 0;
    _aimedSeen = seen;
    _aimedBox = L;
    if (first) {   // the first look is taken at once
        camera->position = middle + towards * float(_distance);
        camera->pointAt(middle, SbVec3f(0, 1, 0));
        camera->focalDistance = float(_distance);
        return;
    }
    if (!_glider->isActive()) _glider->start();
    glide();
}

// The camera moves a tenth of the way left each frame: there in under a second, slowing down as it arrives
void MoleculeViewer::glide() {
    SoCamera* camera = _viewer->getCamera();
    const double L = _scene.boxLength();
    if (!camera || L <= 0) return _glider->stop();
    const SbVec3f middle(float(L / 2), float(L / 2), float(L / 2));
    SbVec3f towards;
    camera->orientation.getValue().multVec(SbVec3f(0, 0, 1), towards);   // as the user has turned it
    const double now = (camera->position.getValue() - middle).length();
    double next = now + (_distance - now) / 10.0;
    if (std::fabs(_distance - next) < 1e-3 * _distance) {
        next = _distance;
        _glider->stop();
    }
    camera->position = middle + towards * float(next);
    camera->pointAt(middle, SbVec3f(0, 1, 0));
    camera->focalDistance = float(next);   // the examiner turns round the middle of the box
}

// A double click picks the atom under the mouse
int MoleculeViewer::onEvent(void* self, QEvent* event) {
    if (event->type() != QEvent::MouseButtonDblClick) return false;
    auto* viewer = static_cast<MoleculeViewer*>(self);
    const auto* mouse = static_cast<QMouseEvent*>(event);
    const SbVec2s size = viewer->_viewer->getViewportRegion().getViewportSizePixels();
    const double ratio = viewer->_viewer->getGLWidget()->devicePixelRatioF();   // Qt points to pixels
    const int x = int(mouse->position().x() * ratio);
    const int y = int(size[1] - mouse->position().y() * ratio);                // Inventor counts from the bottom
    const int atom = viewer->_scene.pick(viewer->_viewer->getSceneManager()->getSceneGraph(), size[0], size[1], x, y);
    if (viewer->_picked) viewer->_picked(atom);
    return true;
}
