// The atoms in their box, for the 3D view
#include "Visualization/MoleculeScene.h"
#include <Inventor/SoDB.h>
#include <Inventor/SoPath.h>
#include <Inventor/SoPickedPoint.h>
#include <Inventor/actions/SoRayPickAction.h>
#include <Inventor/nodes/SoCoordinate3.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoDrawStyle.h>
#include <Inventor/nodes/SoLightModel.h>
#include <Inventor/nodes/SoLineSet.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <Inventor/nodes/SoPickStyle.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoSphere.h>
#include <Inventor/nodes/SoTranslation.h>
#include <algorithm>
#include <cmath>

namespace {

const MoleculeScene::Colour PLAIN = {0.2f, 0.5f, 0.9f};       // the look with no colouring
const MoleculeScene::Colour PROBED = {1.0f, 1.0f, 1.0f};      // the atom being followed
const MoleculeScene::Colour TRAIL = {1.0f, 0.85f, 0.3f};
constexpr double SIGMA_NM = 0.3405;
constexpr double PI = 3.14159265358979323846;

// lines that are drawn flat and can't be picked: box, trail, scale bar
SoSeparator* lineGroup(const MoleculeScene::Colour& colour, float width, SoMaterial** material = nullptr) {
    auto* group = new SoSeparator;
    auto* unpickable = new SoPickStyle;
    unpickable->style = SoPickStyle::UNPICKABLE;
    auto* flat = new SoLightModel;
    flat->model = SoLightModel::BASE_COLOR;
    auto* paint = new SoMaterial;
    paint->diffuseColor.setValue(colour[0], colour[1], colour[2]);
    auto* style = new SoDrawStyle;
    style->style = SoDrawStyle::LINES;
    style->lineWidth = width;
    group->addChild(unpickable);
    group->addChild(flat);
    group->addChild(paint);
    group->addChild(style);
    if (material) *material = paint;
    return group;
}

}   // namespace

MoleculeScene::MoleculeScene() {
    SoDB::init();
    _root = new SoSeparator;
    _root->ref();

    // the shared sphere keeps its own ref: rebuilding the atoms removes every user of it
    _sphere = new SoSphere;
    _sphere->ref();
    _sphere->radius = float(_radius);

    // one cell: the wireframe box and the atoms in it
    _cell = new SoSeparator;
    _cell->ref();
    auto* box = lineGroup({0.7f, 0.7f, 0.7f}, 1.5f, &_boxMaterial);
    _boxCentre = new SoTranslation;   // SoCube spans [-L/2, L/2]; shifted to [0, L]
    _box = new SoCube;
    _box->width = _box->height = _box->depth = 0.0f;   // nothing until the first frame
    box->addChild(_boxCentre);
    box->addChild(_box);
    _cell->addChild(box);
    _atomNodes = new SoSeparator;
    _cell->addChild(_atomNodes);

    // the cell once per periodic image, the box itself among them
    _images = new SoSeparator;
    _root->addChild(_images);

    // the trail's style, kept by our own ref; it goes into the graph only
    // once setTrail() has given it points
    _trail = lineGroup(TRAIL, 2.0f);
    _trail->ref();

    placeImages();
}

MoleculeScene::~MoleculeScene() {
    _trail->unref();
    _cell->unref();
    _sphere->unref();
    _root->unref();   // deletes the rest of the graph
}

// ---------------------------------------------------------------- atoms

void MoleculeScene::buildAtoms(unsigned int n) {
    _atomNodes->removeAllChildren();
    _translations.clear();
    _materials.clear();
    _translations.reserve(n);
    _materials.reserve(n);
    for (unsigned int i = 0; i < n; ++i) {
        auto* atom = new SoSeparator;
        auto* paint = new SoMaterial;
        paint->specularColor.setValue(0.5f, 0.5f, 0.5f);
        paint->shininess = 0.4f;
        auto* place = new SoTranslation;
        atom->addChild(paint);
        atom->addChild(place);
        atom->addChild(_sphere);
        _atomNodes->addChild(atom);
        _materials.push_back(paint);
        _translations.push_back(place);
    }
    paintAtoms();
}

void MoleculeScene::showAtoms(const std::vector<Eigen::Vector3d>& positions, double boxLength) {
    if (positions.size() != _atoms) {
        _atoms = static_cast<unsigned int>(positions.size());
        _largest = 0;
        buildAtoms(_atoms);
    }
    if (boxLength > 0 && boxLength != _boxLength) resizeBox(boxLength);
    _largest = std::max(_largest, boxLength);

    for (size_t i = 0; i < positions.size(); ++i) {
        const auto& p = positions[i];
        _translations[i]->translation.setValue(float(p.x()), float(p.y()), float(p.z()));
    }
    if (_imagesFor != _boxLength || _imagesSide != _side) placeImages();
    placeBar();
}

void MoleculeScene::resizeBox(double L) {
    const float l = float(L);
    _box->width = _box->height = _box->depth = l;
    _boxCentre->translation.setValue(l / 2, l / 2, l / 2);
    _boxLength = L;
}

void MoleculeScene::setAtomRadius(double radius) {
    if (radius == _radius) return;
    _radius = radius;
    _sphere->radius = float(radius);   // one node, so every atom follows
}

double MoleculeScene::atomRadius() const {
    return _radius;
}

// ---------------------------------------------------------------- colour

void MoleculeScene::colourAtoms(const std::vector<Colour>& colours) {
    _colours = colours;
    paintAtoms();
}

void MoleculeScene::setBrightness(double brightness) {
    _brightness = std::max(0.0, brightness);
    paintAtoms();
}

void MoleculeScene::paintAtoms() {
    const bool coloured = _colours.size() == _materials.size();
    const float b = float(_brightness);
    for (size_t i = 0; i < _materials.size(); ++i) {
        const bool probed = int(i) == _selected;
        const Colour& c = probed ? PROBED : coloured ? _colours[i] : PLAIN;
        _materials[i]->diffuseColor.setValue(std::min(1.0f, b * c[0]), std::min(1.0f, b * c[1]), std::min(1.0f, b * c[2]));
        _materials[i]->emissiveColor.setValue(probed ? 0.45f : 0.0f, probed ? 0.45f : 0.0f, probed ? 0.45f : 0.0f);
        _materials[i]->transparency = _selected >= 0 && !probed ? 0.88f : 0.0f;   // the others fade while one is followed
    }
}

void MoleculeScene::setBoxColour(const Colour& colour) {
    _boxMaterial->diffuseColor.setValue(colour[0], colour[1], colour[2]);
}

// ---------------------------------------------------------------- scale

void MoleculeScene::setReferenceLength(double length) {
    _reference = length > 0 ? length : 0;
    placeBar();
}

void MoleculeScene::forgetScale() {
    _reference = 0;
    _largest = 0;
}

double MoleculeScene::roundLength(double nanometres) {
    if (!(nanometres > 0)) return 0;
    const double power = std::pow(10.0, std::floor(std::log10(nanometres)));
    const double digits = nanometres / power;
    return (digits >= 5 ? 5 : digits >= 2 ? 2 : 1) * power;
}

void MoleculeScene::setScaleBarShown(bool shown) {
    _barShown = shown;
    if (_barNode && !shown) {
        _root->removeChild(_barNode);
        _barNode = nullptr;
    }
    placeBar();
}

// The bar runs along the front bottom edge of what is shown, a little below it
void MoleculeScene::placeBar() {
    const double edge = _boxLength * _side;
    if (edge <= 0) return;
    const double seen = std::max(edge, referenceLength() * _side);
    _bar = roundLength(0.5 * seen * SIGMA_NM) / SIGMA_NM;
    if (!(_bar > 0) || !_barShown) return;

    const float lo = float(-0.5 * (_side - 1) * _boxLength);
    const float y = lo - float(0.05 * seen), tick = float(0.015 * seen);
    const float z = lo + float(edge), x0 = lo, x1 = lo + float(_bar);
    const SbVec3f points[6] = {{x0, y, z}, {x1, y, z}, {x0, y - tick, z}, {x0, y + tick, z}, {x1, y - tick, z}, {x1, y + tick, z}};
    if (_barNode) {
        _barPoints->point.setValues(0, 6, points);
        return;
    }
    // points first, then the line set, and only then into the graph
    _barNode = lineGroup({0.85f, 0.85f, 0.85f}, 2.0f);
    _barPoints = new SoCoordinate3;
    _barPoints->point.setValues(0, 6, points);
    auto* lines = new SoLineSet;
    const int32_t pieces[3] = {2, 2, 2};
    lines->numVertices.setValues(0, 3, pieces);
    _barNode->addChild(_barPoints);
    _barNode->addChild(lines);
    _root->addChild(_barNode);
}

// ---------------------------------------------------------------- images

void MoleculeScene::setImages(int boxesASide) {
    unsigned int side = boxesASide < 1 ? 1u : static_cast<unsigned int>(boxesASide);
    if (side % 2 == 0) ++side;
    _side = side;
    if (_imagesSide != _side) placeImages();
    placeBar();
}

// The same cell drawn once for every box of the side x side x side block;
// picking one of the copies still gives the atom's own index
void MoleculeScene::placeImages() {
    _images->removeAllChildren();
    const int half = int(_side) / 2;
    const float L = float(_boxLength);
    for (int i = -half; i <= half; ++i)
        for (int j = -half; j <= half; ++j)
            for (int k = -half; k <= half; ++k) {
                auto* copy = new SoSeparator;
                auto* shift = new SoTranslation;
                shift->translation.setValue(i * L, j * L, k * L);
                copy->addChild(shift);
                copy->addChild(_cell);
                _images->addChild(copy);
            }
    _imagesFor = _boxLength;
    _imagesSide = _side;
}

// ---------------------------------------------------------------- probe

void MoleculeScene::select(int atom) {
    _selected = atom;
    paintAtoms();
}

// pieces: the trail breaks where the atom crosses the edge of the box
void MoleculeScene::setTrail(const std::vector<Eigen::Vector3d>& positions) {
    _trailPieces = 0;
    if (_root->findChild(_trail) >= 0) _root->removeChild(_trail);
    while (_trail->getNumChildren() > 4) _trail->removeChild(4);   // keep the style, drop the old line
    if (positions.size() < 2 || _boxLength <= 0) return;

    std::vector<SbVec3f> points;
    std::vector<int32_t> pieces;
    int32_t run = 1;
    _trailPieces = 1;
    points.emplace_back(float(positions[0].x()), float(positions[0].y()), float(positions[0].z()));
    for (size_t i = 1; i < positions.size(); ++i) {
        if ((positions[i] - positions[i - 1]).cwiseAbs().maxCoeff() > 0.5 * _boxLength) {
            ++_trailPieces;
            if (run >= 2) pieces.push_back(run);
            else points.pop_back();   // a single point is no line
            run = 0;
        }
        points.emplace_back(float(positions[i].x()), float(positions[i].y()), float(positions[i].z()));
        ++run;
    }
    if (run >= 2) pieces.push_back(run);
    else points.pop_back();
    if (pieces.empty()) return;

    auto* coordinates = new SoCoordinate3;
    coordinates->point.setValues(0, int(points.size()), points.data());
    auto* lines = new SoLineSet;
    lines->numVertices.setValues(0, int(pieces.size()), pieces.data());
    _trail->addChild(coordinates);
    _trail->addChild(lines);
    _root->addChild(_trail);
}

int MoleculeScene::trailPieces() const {
    return _trailPieces;
}

// ---------------------------------------------------------------- camera

SoSeparator* MoleculeScene::withCamera(double azimuth, double elevation) const {
    auto* scene = new SoSeparator;
    scene->ref();

    // looking at the middle of the box from (azimuth, elevation), far enough
    // back that the whole of what is shown fits, at the reference scale
    const double L = _boxLength > 0 ? _boxLength : 1.0;
    const double seen = std::max(L, referenceLength()) * _side;
    const double a = azimuth * PI / 180, e = elevation * PI / 180;
    const SbVec3f towards(float(std::cos(e) * std::sin(a)), float(std::sin(e)), float(std::cos(e) * std::cos(a)));
    const SbVec3f middle(float(L / 2), float(L / 2), float(L / 2));
    const double reach = 0.5 * std::sqrt(3.0) * seen + _radius;   // round what is shown
    auto* camera = new SoPerspectiveCamera;
    camera->heightAngle = float(30 * PI / 180);
    const double distance = reach / std::sin(0.5 * camera->heightAngle.getValue());
    camera->position = middle + towards * float(distance);
    camera->pointAt(middle, SbVec3f(0, 1, 0));
    camera->focalDistance = float(distance);
    camera->nearDistance = float(std::max(0.01, distance - 1.5 * reach));
    camera->farDistance = float(distance + 1.5 * reach);

    auto* key = new SoDirectionalLight;   // from the camera
    key->direction = -towards;
    key->intensity = 0.85f;
    auto* fill = new SoDirectionalLight;  // from above
    fill->direction.setValue(0.3f, -1.0f, -0.2f);
    fill->intensity = 0.35f;

    scene->addChild(camera);
    scene->addChild(key);
    scene->addChild(fill);
    scene->addChild(_root);
    return scene;
}

// ---------------------------------------------------------------- picking

int MoleculeScene::pick(SoNode* scene, int width, int height, int x, int y, double radius) const {
    if (!scene || width <= 0 || height <= 0 || _atoms == 0) return -1;
    SoRayPickAction ray{SbViewportRegion(short(width), short(height))};
    ray.setPoint(SbVec2s(short(x), short(y)));   // pixels from the bottom left
    ray.setRadius(float(radius));
    ray.apply(scene);
    const SoPickedPoint* hit = ray.getPickedPoint();
    if (!hit) return -1;
    // ... -> _atomNodes -> the atom's separator -> sphere: its place under _atomNodes is its index
    const SoPath* path = hit->getPath();
    for (int k = 0; k + 1 < path->getLength(); ++k)
        if (path->getNode(k) == _atomNodes) return path->getIndex(k + 1);
    return -1;
}
