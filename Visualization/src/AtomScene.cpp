/**
 * Elias C. Hadjipanayis
 * 12/1/2026
 * PHYS3274 Hackaton 2026
 * Thermodynamics of Argon
 */

#include "Visualization/AtomScene.h"
#include "Visualization/visualization.h"

#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoTranslation.h>
#include <Inventor/nodes/SoSphere.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoLightModel.h>
#include <Inventor/nodes/SoDrawStyle.h>

namespace Visualization {

AtomScene::AtomScene()
    : _root(new SoSeparator), _atoms(new SoSeparator),
      _boxCentre(new SoTranslation), _box(new SoCube), _sphere(new SoSphere),
      _timer(&AtomScene::onFrame, this)
{
    _root->ref();
    _sphere->ref();
    _sphere->radius = ATOM_RADIUS;

    // periodic box: wireframe cube, unlit so the edges don't dim
    // Its own separator keeps LINES / BASE_COLOR from leaking onto the atoms.
    auto *box = new SoSeparator;
    auto *flat = new SoLightModel;
    flat->model = SoLightModel::BASE_COLOR;
    auto *boxColour = new SoMaterial;
    boxColour->diffuseColor.setValue(0.7f, 0.7f, 0.7f);
    auto *lineStyle = new SoDrawStyle;
    lineStyle->style = SoDrawStyle::LINES;
    lineStyle->lineWidth = 1.5f;

    box->addChild(flat);
    box->addChild(boxColour);
    box->addChild(lineStyle);
    box->addChild(_boxCentre);
    box->addChild(_box);
    _root->addChild(box);

    // atoms: one material for all, then one separator per atom
    auto *atomColour = new SoMaterial;
    atomColour->diffuseColor.setValue(0.2f, 0.5f, 0.9f);
    atomColour->specularColor.setValue(0.6f, 0.6f, 0.6f);
    atomColour->shininess = 0.4f;
    _root->addChild(atomColour);
    _root->addChild(_atoms);
}

AtomScene::~AtomScene()
{
    stop();             // no more callbacks into a half-destroyed scene
    _sphere->unref();
    _root->unref();     // deletes the whole graph below it
}

SoSeparator* AtomScene::root() const { return _root; }

void AtomScene::buildBox(double L)
{
    const float l = static_cast<float>(L);
    _box->width  = l;                   // SoCube sizes are full widths
    _box->height = l;
    _box->depth  = l;
    _boxCentre->translation.setValue(l / 2, l / 2, l / 2);   // [-L/2, L/2] -> [0, L]
    _L = L;
}

void AtomScene::buildAtoms(size_t n)
{
    _atoms->removeAllChildren();
    _translations.clear();
    _translations.reserve(n);

    for (size_t i = 0; i < n; ++i) {
        auto *atom = new SoSeparator;
        auto *t = new SoTranslation;
        atom->addChild(t);
        atom->addChild(_sphere);        // same sphere node under every atom
        _atoms->addChild(atom);
        _translations.push_back(t);
    }
}

void AtomScene::show(const std::vector<Eigen::Vector3d>& positions, double boxLength)
{
    if (boxLength != _L)                       buildBox(boxLength);
    if (positions.size() != _translations.size()) buildAtoms(positions.size());

    // move each atom to its new position.



}

void AtomScene::animate(PositionSource source, double boxLength, double interval)
{
    _source  = std::move(source);
    _sourceL = boxLength;
    show(_source(), _sourceL);          // first frame now, before the camera is set

    _timer.setInterval(interval);
    _timer.schedule();
}

void AtomScene::stop()
{
    if (_timer.isScheduled()) _timer.unschedule();
    // Unschedule the next iteration
}

void AtomScene::onFrame(void* self, SoSensor*)
{
    auto* scene = static_cast<AtomScene*>(self);
    if (scene->_source) scene->show(scene->_source(), scene->_sourceL);
}

} // namespace Visualization
