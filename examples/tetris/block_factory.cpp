#include "block_factory.h"

namespace
{
    struct Shape
    {
        std::array<glm::ivec2, 4> offsets;
    };

    // shape coordinates are relative to their bottom-left corner
    const std::array<Shape, 7> shapes =
    {{
        Shape{ std::array<glm::ivec2, 4>{glm::ivec2{0, 0}, glm::ivec2{1, 0}, glm::ivec2{2, 0}, glm::ivec2{3, 0} }}, // I
        Shape{ std::array<glm::ivec2, 4>{glm::ivec2{0, 0}, glm::ivec2{1, 0}, glm::ivec2{0, 1}, glm::ivec2{1, 1} }}, // O
        Shape{ std::array<glm::ivec2, 4>{glm::ivec2{0, 0}, glm::ivec2{1, 0}, glm::ivec2{2, 0}, glm::ivec2{1, 1} }}, // T
        Shape{ std::array<glm::ivec2, 4>{glm::ivec2{0, 0}, glm::ivec2{1, 0}, glm::ivec2{2, 0}, glm::ivec2{0, 1} }}, // J
        Shape{ std::array<glm::ivec2, 4>{glm::ivec2{0, 0}, glm::ivec2{1, 0}, glm::ivec2{2, 0}, glm::ivec2{2, 1} }}, // L
        Shape{ std::array<glm::ivec2, 4>{glm::ivec2{0, 0}, glm::ivec2{1, 0}, glm::ivec2{1, 1}, glm::ivec2{2, 1} }}, // S
        Shape{ std::array<glm::ivec2, 4>{glm::ivec2{1, 0}, glm::ivec2{2, 0}, glm::ivec2{0, 1}, glm::ivec2{1, 1} }}  // Z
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

void BlockFactory::reset()
{
    // the next create() call will shuffle a fresh seven-piece bag
    bagIndex = bag.size();
}

void BlockFactory::refillBag()
{
    std::iota(bag.begin(), bag.end(), 0);
    std::shuffle(bag.begin(), bag.end(), rng);
    bagIndex = 0;
}

int BlockFactory::nextShapeIndex()
{
    if (bagIndex >= bag.size()) refillBag();
    return bag[bagIndex++];
}

TetrominoSpawn BlockFactory::create()
{
    const int shapeIndex = nextShapeIndex();

    std::uniform_int_distribution<int> colourDist(0, static_cast<int>(colours.size()) - 1);

    TetrominoSpawn result;
    result.offsets = shapes[shapeIndex].offsets;
    result.colour = colours[colourDist(rng)];
    result.shapeIndex = shapeIndex;

    return result;
}