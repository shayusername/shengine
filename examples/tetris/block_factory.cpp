#include "block_factory.h"

BlockFactory::BlockFactory() : rng(std::random_device{}()) {}

void BlockFactory::spawn(std::vector<Block>& blocks)
{
	// each shape contains four positions relative to its centre
    static const std::array<std::array<glm::vec2, 4>, 7> shapes =
    {{
        // I
        {{
            {-1.5f, 0.f},
            {-0.5f, 0.f},
            { 0.5f, 0.f},
            { 1.5f, 0.f}
        }},

        // O
        {{
            {-0.5f, -0.5f},
            { 0.5f, -0.5f},
            {-0.5f,  0.5f},
            { 0.5f,  0.5f}
        }},

        // T
        {{
            {-1.f, 0.f},
            { 0.f, 0.f},
            { 1.f, 0.f},
            { 0.f, 1.f}
        }},

        // J
        {{
            {-1.f, 1.f},
            {-1.f, 0.f},
            { 0.f, 0.f},
            { 1.f, 0.f}
        }},

        // L
        {{
            { 1.f, 1.f},
            {-1.f, 0.f},
            { 0.f, 0.f},
            { 1.f, 0.f}
        }},

        // S
        {{
            { 0.f, 1.f},
            { 1.f, 1.f},
            {-1.f, 0.f},
            { 0.f, 0.f}
        }},

        // Z
        {{
            {-1.f, 1.f},
            { 0.f, 1.f},
            { 0.f, 0.f},
            { 1.f, 0.f}
        }}
    } };

    // array of the colours for the tetrominoes
    static const std::array<glm::vec3, 7> colours =
    {{
        {0.0f, 0.85f, 1.0f}, // cyan
        {1.0f, 0.85f, 0.05f}, // yellow
        {0.7f, 0.2f, 0.95f}, // purple
        {0.1f, 0.3f, 1.0f}, // blue
        {1.0f, 0.45f, 0.05f}, // orange
        {0.1f, 0.85f, 0.25f}, // green
        {0.95f, 0.1f, 0.15f} // red
    }};

    // randomly select a shape, position and colour
    std::uniform_int_distribution<int> shapeDist(0, static_cast<int>(shapes.size()) - 1);
    std::uniform_int_distribution<int> xDist(-3, 3);
    std::uniform_int_distribution<int> colourDist(0, static_cast<int>(colours.size()) - 1);

    const auto& shape = shapes[shapeDist(rng)];
    const float spawnX = static_cast<float>(xDist(rng));
    const glm::vec3 colour = colours[colourDist(rng)];

    // add the four cubes of the selected shape to the game
    for (const glm::vec2& offset : shape)
    {
        const glm::vec3 position(spawnX + offset.x, spawnY + offset.y, 0.f);
        blocks.emplace_back(position, colour);
    }
}

void BlockFactory::update(float dt, std::vector<Block>& blocks)
{
    spawnTimer += dt;

    // account for longer frames
    while (spawnTimer >= spawnInterval)
    {
        spawnTimer -= spawnInterval;
        spawn(blocks);
    }
}