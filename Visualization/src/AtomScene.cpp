/**
 * Elias C. Hadjipanayis
 * 12/1/2026
 * PHYS3274 Hackaton 2026
 * Thermodynamics of Argon
 */

#include "Visualization/AtomScene.h"

#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoTranslation.h>
#include <Inventor/nodes/SoSphere.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoLightModel.h>
#include <Inventor/nodes/SoDrawStyle.h>

namespace {   // file-local
constexpr double ATOM_RADIUS = 0.5;   // sigma (LJ units)
}

AtomScene::AtomScene()
    : _root(new SoSeparator), _atoms(new SoSeparator), _sphere(new SoSphere),
      _boxCentre(new SoTranslation), _box(new SoCube)
{
    _root->ref();
    // The sphere is shared by every atom; when buildAtoms() removes them all,
    // our own ref keeps it from being deleted with them.
    _sphere->ref();
    _sphere->radius = ATOM_RADIUS;

    // Periodic box: wireframe, unlit, in its own separator so LINES and
    // BASE_COLOR don't leak onto the atoms. Its size is set in showAtoms().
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

    // Atoms: one material for all, then one separator per atom under _atoms
    auto *atomColour = new SoMaterial;
    atomColour->diffuseColor.setValue(0.2f, 0.5f, 0.9f);
    atomColour->specularColor.setValue(0.6f, 0.6f, 0.6f);
    atomColour->shininess = 0.4f;
    _root->addChild(atomColour);
    _root->addChild(_atoms);
}

AtomScene::~AtomScene()
{
    _sphere->unref();
    _root->unref();     // deletes the whole graph below it
}

SoSeparator* AtomScene::root() const { return _root; }

void AtomScene::setAtomRadius(double radius)
{
    _sphere->radius = static_cast<float>(radius);   // one node, so every atom changes
}

void AtomScene::resizeBox(double L)
{
    const float l = static_cast<float>(L);
    _box->width  = l;                   // SoCube sizes are full widths
    _box->height = l;
    _box->depth  = l;
    _boxCentre->translation.setValue(l / 2, l / 2, l / 2);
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
        atom->addChild(_sphere);
        _atoms->addChild(atom);
        _translations.push_back(t);
    }
}

void AtomScene::showAtoms(const std::vector<Eigen::Vector3d>& positions, double boxLength)
{
    if (boxLength != _L)                          resizeBox(boxLength);
    if (positions.size() != _translations.size()) buildAtoms(positions.size());

    // move each atom to its new position.
    for (size_t i = 0; i < positions.size(); ++i)
    {
        const auto& p = positions[i];
        _translations[i]->translation.setValue(p.x(), p.y(), p.z());
    }
}
