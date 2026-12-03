#include "MoleculeScene.h"
#include <Inventor/SoDB.h>
#include <Inventor/nodes/SoSeparator.h>
#include <algorithm>
#include <cmath>

MoleculeScene::MoleculeScene() {
    SoDB::init();
    _root = new SoSeparator;
    _root->ref();
}

MoleculeScene::~MoleculeScene() {
    _root->unref();
}

void MoleculeScene::showAtoms(const std::vector<Eigen::Vector3d>& positions, double boxLength) {
    if (positions.size() != _atoms) {
        _atoms = static_cast<unsigned int>(positions.size());
        _largest = 0;
    }
    if (boxLength > 0) _boxLength = boxLength;
    _largest = std::max(_largest, boxLength);
    placeBar();
}

void MoleculeScene::setReferenceLength(double length) {
    _reference = length > 0 ? length : 0;
}

void MoleculeScene::forgetScale() {
    _reference = 0;
    _largest = 0;
}

void MoleculeScene::colourAtoms(const std::vector<Colour>&) {}

void MoleculeScene::setAtomRadius(double radius) {
    _radius = radius;
}

double MoleculeScene::atomRadius() const {
    return _radius;
}

void MoleculeScene::setBoxColour(const Colour&) {}

void MoleculeScene::select(int atom) {
    _selected = atom;
}

// pieces: the trail breaks where the atom crosses the edge of the box
void MoleculeScene::setTrail(const std::vector<Eigen::Vector3d>& positions) {
    _trailPieces = 0;
    if (positions.size() < 2 || _boxLength <= 0) return;
    _trailPieces = 1;
    for (size_t i = 1; i < positions.size(); ++i)
        if ((positions[i] - positions[i - 1]).cwiseAbs().maxCoeff() > 0.5 * _boxLength) ++_trailPieces;
}

int MoleculeScene::trailPieces() const {
    return _trailPieces;
}

double MoleculeScene::roundLength(double nanometres) {
    if (!(nanometres > 0)) return 0;
    const double power = std::pow(10.0, std::floor(std::log10(nanometres)));
    const double digits = nanometres / power;
    return (digits >= 5 ? 5 : digits >= 2 ? 2 : 1) * power;
}

void MoleculeScene::placeBar() {
    const double SIGMA_NM = 0.3405;
    const double edge = _boxLength * _side;
    if (edge <= 0) return;
    const double seen = std::max(edge, referenceLength() * _side);
    _bar = roundLength(0.5 * seen * SIGMA_NM) / SIGMA_NM;
}

int MoleculeScene::pick(SoNode*, int, int, int, int, double) const {
    return -1;
}

void MoleculeScene::setBrightness(double brightness) {
    _brightness = brightness;
}

void MoleculeScene::setImages(int boxesASide) {
    unsigned int side = boxesASide < 1 ? 1u : static_cast<unsigned int>(boxesASide);
    if (side % 2 == 0) ++side;
    _side = side;
    placeBar();
}

SoSeparator* MoleculeScene::withCamera(double, double) const {
    auto* scene = new SoSeparator;
    scene->ref();
    scene->addChild(_root);
    return scene;
}
