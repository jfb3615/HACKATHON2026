#pragma once

namespace Visualization{
    inline constexpr double TARGET_FPS = 60.0;              // display rate, independent of the model's time step
    inline constexpr double FRAME_INTERVAL = 1.0 / TARGET_FPS;   // sec

    inline constexpr int WINDOW_SIZE = 1200;                // px
    inline constexpr double ATOM_RADIUS = 0.5;              // sigma (LJ units)
}
