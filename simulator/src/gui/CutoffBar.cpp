#include "CutoffBar.h"
#include "System.h"
#include "Theme.h"
#include "Visualization/MoleculeScene.h"
#include <Inventor/nodes/SoCoordinate3.h>
#include <Inventor/nodes/SoDrawStyle.h>
#include <Inventor/nodes/SoLightModel.h>
#include <Inventor/nodes/SoLineSet.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoPickStyle.h>
#include <Inventor/nodes/SoSeparator.h>
#include <algorithm>

CutoffBar::CutoffBar() : _node(new SoSeparator), _points(new SoCoordinate3) {
    _node->ref();
    auto* unpickable = new SoPickStyle;
    unpickable->style = SoPickStyle::UNPICKABLE;
    auto* flat = new SoLightModel;
    flat->model = SoLightModel::BASE_COLOR;
    auto* paint = new SoMaterial;
    paint->diffuseColor.setValue(float(Theme::TEXT.redF()), float(Theme::TEXT.greenF()), float(Theme::TEXT.blueF()));
    auto* style = new SoDrawStyle;
    style->lineWidth = 2.5f;
    _node->addChild(unpickable);
    _node->addChild(flat);
    _node->addChild(paint);
    _node->addChild(style);
    _points->point.setNum(6);   // filled in by place() before anything is drawn
    _node->addChild(_points);
    auto* lines = new SoLineSet;
    const int32_t pieces[3] = {2, 2, 2};
    lines->numVertices.setValues(0, 3, pieces);
    _node->addChild(lines);
}

CutoffBar::~CutoffBar() {
    _node->unref();
}

// where MoleculeScene::placeBar puts its scale bar, which is turned off here
void CutoffBar::place(const MoleculeScene& scene) {
    const double L = scene.boxLength();
    const int side = scene.images();
    const double seen = std::max(L, scene.referenceLength()) * side;
    const float lo = float(-0.5 * (side - 1) * L);
    const float y = lo - float(0.05 * seen), tick = float(0.015 * seen);
    const float z = lo + float(L * side), x0 = lo, x1 = lo + float(System::CUTOFF);
    const SbVec3f points[6] = {{x0, y, z}, {x1, y, z}, {x0, y - tick, z}, {x0, y + tick, z}, {x1, y - tick, z}, {x1, y + tick, z}};
    _points->point.setValues(0, 6, points);
}
