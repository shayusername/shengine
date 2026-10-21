#pragma once
#include "../shengine.h"

namespace tetris_grid
{
    inline constexpr int BOARD_WIDTH = 10;
    inline constexpr int BOARD_HEIGHT = 16;

    // world-space size of one grid cell
    inline constexpr float CELL_SIZE = 0.75f;

    // the bottom edge of the board in world space
    inline constexpr float BOARD_BOTTOM = -6.0f;

    // convert a grid cell into the centre position of a cube
    inline glm::vec3 gridToWorld(int column, int row)
    {
        const float x = (static_cast<float>(column) - (BOARD_WIDTH - 1) * 0.5f) * CELL_SIZE;
        const float y = BOARD_BOTTOM + (static_cast<float>(row) + 0.5f) * CELL_SIZE;

        return glm::vec3(x, y, 0.f);
    }
}