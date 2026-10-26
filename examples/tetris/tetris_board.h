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
    void holdActivePiece();
    void togglePause();
    void reset();

    int getScore() const { return score; }
    int getHighScore() const { return highScore; }
    int getLines() const { return lines; }
    int getLevel() const { return level; }
    bool isPaused() const { return paused; }
    bool isGameOver() const { return gameOver; }

    const TetrominoSpawn& getNextPiece() const { return nextPiece; }
    const TetrominoSpawn* getHeldPiece() const { return hasHeldPiece ? &heldPiece : nullptr; }

private:
    void createBorders();
    void createGhostBlocks();
    void syncGhostBlocks();
    void spawnNextPiece();
    bool activatePiece(const TetrominoSpawn& piece);

    bool canPlace(const std::array<glm::ivec2, 4>& cells) const;
    bool canMoveActiveDown() const;
    bool tryMoveActive(int dx, int dy);
    bool tryRotateActive(bool clockwise);

    void syncActiveBlocks();
    void lockActivePiece();
    void clearFullRows();
    void addScore(int points);
    void removeActiveBlocks();

    static constexpr float FALL_INTERVAL = 0.5f;
    static constexpr float SOFT_DROP_DIVISOR = 20.f;
    static constexpr float MIN_FALL_INTERVAL = 0.06f;
    static constexpr float MIN_SOFT_DROP_INTERVAL = 0.02f;
    static constexpr float LOCK_DELAY = 0.45f;
    static constexpr int MAX_LOCK_RESETS = 15;

    // playable cubes and their logical grid positions
    std::vector<Block> blocks;
    std::vector<glm::ivec2> blockCells;

    // decorative boundaries never participate in gameplay
    std::vector<Block> borderBlocks;
    std::vector<Block> ghostBlocks;

    BlockFactory blockFactory;
    std::mt19937 spawnRng{ std::random_device{}() };

    std::array<std::array<bool, tetris_grid::BOARD_WIDTH>, tetris_grid::BOARD_HEIGHT> occupied{};

    TetrominoSpawn activePiece{};
    TetrominoSpawn nextPiece{};
    TetrominoSpawn heldPiece{};

    std::array<glm::ivec2, 4> activeCells{};
    std::array<std::size_t, 4> activeBlockIndices{};

    int activeShapeIndex = -1;
    int score = 0;
    int highScore = 0;
    int lines = 0;
    int level = 1;
    int lockResetCount = 0;

    float fallTimer = 0.f;
    float lockTimer = 0.f;

    bool softDropEnabled = false;
    bool hasActivePiece = false;
    bool hasHeldPiece = false;
    bool holdUsed = false;
    bool paused = false;
    bool gameOver = false;
};