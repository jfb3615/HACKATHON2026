/**
 * Elias C. Hadjipanayis
 * 12/1/2026
 * PHYS3274 Hackaton 2026
 * Thermodynamics of Argon
 */

#include "Visualization/AtomScene.h"
#include "Model/Model.h"

#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoTranslation.h>
#include <Inventor/nodes/SoSphere.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoLightModel.h>
#include <Inventor/nodes/SoDrawStyle.h>
#include <Eigen/Dense>
#include <vector>

namespace {   // file-local
constexpr double TARGET_FPS     = 30.0;               // display rate
constexpr double FRAME_INTERVAL = 1.0 / TARGET_FPS;   // sec
constexpr double ATOM_RADIUS    = 0.5;                // sigma (LJ units)
}

AtomScene::AtomScene(Model *model)
    : _model(model), _root(new SoSeparator), _timer(&AtomScene::onFrame, this)
{
    _root->ref();

    // Periodic box
    const float L = static_cast<float>(_model->getL());

    auto *box = new SoSeparator;
    auto *flat = new SoLightModel;
    flat->model = SoLightModel::BASE_COLOR;
    auto *boxColour = new SoMaterial;
    boxColour->diffuseColor.setValue(0.7f, 0.7f, 0.7f);
    auto *lineStyle = new SoDrawStyle;
    lineStyle->style = SoDrawStyle::LINES;
    lineStyle->lineWidth = 1.5f;
    auto *centre = new SoTranslation;               // SoCube spans [-L/2, L/2]; shift to [0, L]
    centre->translation.setValue(L / 2, L / 2, L / 2);
    auto *cube = new SoCube;                        // SoCube sizes are full widths
    cube->width  = L;
    cube->height = L;
    cube->depth  = L;

    box->addChild(flat);
    box->addChild(boxColour);
    box->addChild(lineStyle);
    box->addChild(centre);
    box->addChild(cube);
    _root->addChild(box);

    // atoms one material, one shared sphere, one separator per atom
    auto *atomColour = new SoMaterial;
    atomColour->diffuseColor.setValue(0.2f, 0.5f, 0.9f);
    atomColour->specularColor.setValue(0.6f, 0.6f, 0.6f);
    atomColour->shininess = 0.4f;
    _root->addChild(atomColour);

    auto *sphere = new SoSphere;                    // same node drawn under every atom
    sphere->radius = ATOM_RADIUS;

    const size_t N = _model->getX().size();         // N is also fixed for the run
    _translations.reserve(N);
    for (size_t i = 0; i < N; ++i) {
        auto *atom = new SoSeparator;
        auto *t = new SoTranslation;
        atom->addChild(t);
        atom->addChild(sphere);
        _root->addChild(atom);
        _translations.push_back(t);
    }

    // First frame now, so viewAll() frames real positions; then redraw
    // every FRAME_INTERVAL seconds once SoQt::mainLoop() is running.
    update();
    _timer.setInterval(FRAME_INTERVAL);
    _timer.schedule();
}

AtomScene::~AtomScene()
{
    if (_timer.isScheduled()) _timer.unschedule();  // no callbacks into a dying scene
    _root->unref();                                  // deletes the whole graph below it
}

SoSeparator* AtomScene::getSceneGraph() { return _root; }

void AtomScene::update()
{
    // move each atom to the model's current position.
    const auto x = _model->getX();

    for(size_t i = 0; i < x.size(); ++i)
    {
        const auto& p = x[i];
        _translations[i]->translation.setValue(p.x(), p.y(), p.z());
    }

}

void AtomScene::onFrame(void* self, SoSensor*)
{
    static_cast<AtomScene*>(self)->update();
}
