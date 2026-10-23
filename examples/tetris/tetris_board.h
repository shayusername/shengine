#pragma once

#include "block.h"
#include "block_factory.h"
#include "tetris_grid.h"

#include <array>
#include <cstddef>
#include <vector>

class TetrisBoard
{
public:
    TetrisBoard();

    void update(float deltaTime);
    void render(sh::Renderer& renderer);

    // gameplay actions called by the input handler
    void moveHorizontal(int direction);
    void rotateActive(bool clockwise);
    void setSoftDrop(bool enabled);
    void hardDrop();

    int getScore() const { return score; }

private:
    void spawnPiece();

    bool canPlace(const std::array<glm::ivec2, 4>& cells) const;
    bool tryMoveActive(int dx, int dy);
    bool tryRotateActive(bool clockwise);

    void syncActiveBlocks();
    void lockActivePiece();
    void clearFullRows();
    void createBorders();

    static constexpr float FALL_INTERVAL = 0.5f;
    static constexpr float SOFT_DROP_INTERVAL = 0.05f;

    std::vector<Block> blocks; // playable cubes
    std::vector<Block> borderBlocks; // decorative cubes
    std::vector<glm::ivec2> blockCells; // grid pos corresponding to each playable block
    BlockFactory blockFactory;

    std::array<std::array<bool, tetris_grid::BOARD_WIDTH>, tetris_grid::BOARD_HEIGHT> occupied{};

    std::array<glm::ivec2, 4> activeCells{};
    std::array<std::size_t, 4> activeBlockIndices{};

    int activeShapeIndex = -1;
    int score = 0;

    float fallTimer = 0.f;

    bool softDropEnabled = false;
    bool hasActivePiece = false;
    bool gameOver = false;
};