#include "block_factory.h"

namespace
{
    struct Shape
    {
        std::array<glm::ivec2, 4> offsets;
        int width;
        int height;
    };

    // shape coordinates are relative to their bottom-left corner
    const std::array<Shape, 7> shapes =
    {{
        Shape{ std::array<glm::ivec2, 4>{glm::ivec2{0, 0}, glm::ivec2{1, 0}, glm::ivec2{2, 0}, glm::ivec2{3, 0}}, 4, 1 }, // I
        Shape{ std::array<glm::ivec2, 4>{glm::ivec2{0, 0}, glm::ivec2{1, 0}, glm::ivec2{0, 1}, glm::ivec2{1, 1}}, 2, 2 }, // O
        Shape{ std::array<glm::ivec2, 4>{glm::ivec2{0, 0}, glm::ivec2{1, 0}, glm::ivec2{2, 0}, glm::ivec2{1, 1}}, 3, 2 }, // T
        Shape{ std::array<glm::ivec2, 4>{glm::ivec2{0, 0}, glm::ivec2{1, 0}, glm::ivec2{2, 0}, glm::ivec2{0, 1}}, 3, 2 }, // J
        Shape{ std::array<glm::ivec2, 4>{glm::ivec2{0, 0}, glm::ivec2{1, 0}, glm::ivec2{2, 0}, glm::ivec2{2, 1}}, 3, 2 }, // L
        Shape{ std::array<glm::ivec2, 4>{glm::ivec2{0, 0}, glm::ivec2{1, 0}, glm::ivec2{1, 1}, glm::ivec2{2, 1}}, 3, 2 }, // S
        Shape{ std::array<glm::ivec2, 4>{glm::ivec2{1, 0}, glm::ivec2{2, 0}, glm::ivec2{0, 1}, glm::ivec2{1, 1}}, 3, 2 }  // Z
    }};

    const std::array<glm::vec3, 7> colours =
    {{
        {0.0f, 0.85f, 1.0f},  // cyan
        {1.0f, 0.85f, 0.05f}, // yellow
        {0.7f, 0.2f, 0.95f},  // purple
        {0.1f, 0.3f, 1.0f},   // blue
        {1.0f, 0.45f, 0.05f}, // orange
        {0.1f, 0.85f, 0.25f}, // green
        {0.95f, 0.1f, 0.15f}  // red
    }};
}

BlockFactory::BlockFactory() : rng(std::random_device{}()) {}

TetrominoSpawn BlockFactory::create()
{
    // randomly select a shape, position and colour
    std::uniform_int_distribution<int> shapeDist(0, static_cast<int>(shapes.size()) - 1);
    std::uniform_int_distribution<int> colourDist(0, static_cast<int>(colours.size()) - 1);

    const int shapeIndex = shapeDist(rng);
    const Shape& shape = shapes[shapeIndex];

    // pick only columns that can fit the entire shape
    std::uniform_int_distribution<int> columnDist(0, tetris_grid::BOARD_WIDTH - shape.width);

    const int baseCol = columnDist(rng);
    const int baseRow = tetris_grid::BOARD_HEIGHT - shape.height;

    TetrominoSpawn result;
    result.colour = colours[colourDist(rng)];
    result.shapeIndex = shapeIndex;

    for (std::size_t i = 0; i < shape.offsets.size(); ++i)
    {
        result.cells[i] = glm::ivec2(baseCol + shape.offsets[i].x, baseRow + shape.offsets[i].y);
    }

    return result;
}