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
    bool canPlace(const std::array<glm::ivec2, 4>& cells) const;
    bool tryMoveActive(int dx, int dy);
    bool tryRotateActive(bool clockwise);
    void syncActiveBlocks();
    void lockActivePiece();
    void hardDropActive();

    static constexpr float FALL_INTERVAL = 0.5f;
    static constexpr float SOFT_DROP_INTERVAL = 0.05f;

    // horizontal movement repeat settings.
    static constexpr float HORIZONTAL_REPEAT_DELAY = 0.16f;
    static constexpr float HORIZONTAL_REPEAT_INTERVAL = 0.05f;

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

    // the original shape type
    int activeShapeIndex = -1;

    float fallTimer = 0.f;

    // key state tracking for one-shot actions.
    bool rotateCWWasDown = false;
    bool rotateCCWWasDown = false;
    bool hardDropWasDown = false;

    // horizontal repeat state.
    bool leftWasDown = false;
    bool rightWasDown = false;

    float leftHeldTime = 0.f;
    float rightHeldTime = 0.f;

    float leftRepeatTimer = 0.f;
    float rightRepeatTimer = 0.f;

    bool hasActivePiece = false;
    bool gameOver = false;
};