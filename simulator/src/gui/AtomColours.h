// Visualization: what colour each atom gets, from a frame
#ifndef ATOMCOLOURS_H
#define ATOMCOLOURS_H
#include "Frame.h"
#include "Visualization/MoleculeScene.h"
#include <vector>

enum class Colouring { SPEED, DENSITY, MOTION, PLAIN };

namespace AtomColours {

// The colour scale of a mode, for a value from 0 (left end) to 1 (right end)
MoleculeScene::Colour scale(Colouring mode, double value);

// What the two ends of that scale stand for
const char* lowLabel(Colouring mode);
const char* highLabel(Colouring mode);
const char* name(Colouring mode);

// One colour per atom
std::vector<MoleculeScene::Colour> of(const Frame& frame, Colouring mode);

}   // namespace AtomColours

#endif
