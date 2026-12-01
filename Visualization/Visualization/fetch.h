#pragma once

#include "Model/Model/Model.h"
#include <vector>

struct Box { float Lx, Ly, Lz; }; // Box & size

namespace Fetch {
    Box  box();                                  // called once at build
    void positions(std::vector<float>& xyz);     // called every frame, fills xyz as x0,y0,z0,x1,...
}  