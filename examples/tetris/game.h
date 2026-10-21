#pragma once
#include "block.h"
#include "block_factory.h"

#include <cstddef>

class Game
{
public:
	Game();

	void handleInput();
	void update();
	void render();

	sh::Window& getWindow() { return window; }

private:
    void spawnPiece();
    bool canMoveActiveDown() const;
    void moveActiveDown();
    void lockActivePiece();

    static constexpr float FALL_INTERVAL = 0.5f;

    sh::Window window;
    sh::Camera camera;
    sh::Renderer renderer;
    sh::Input input;

    // all cubes currently in the game
    std::vector<Block> blocks;

    BlockFactory blockFactory;

    // true means the grid cell already contains a landed block
    std::array<std::array<bool, tetris_grid::BOARD_WIDTH>, tetris_grid::BOARD_HEIGHT> occupied{};

    // the four cells belonging to the currently falling piece
    std::array<glm::ivec2, 4> activeCells{};

    // indices of those four cubes in the blocks vector
    std::array<std::size_t, 4> activeBlockIndices{};

    float fallTimer = 0.f;

    bool hasActivePiece = false;
    bool gameOver = false;
};