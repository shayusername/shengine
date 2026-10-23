#include "tetris_board.h"

TetrisBoard::TetrisBoard()
{
    spawnPiece();
}

void TetrisBoard::update(float deltaTime)
{
    if (gameOver || !hasActivePiece) return;

    const float fallInterval = softDropEnabled ? SOFT_DROP_INTERVAL : FALL_INTERVAL;

    fallTimer += deltaTime;

    while (fallTimer >= fallInterval && hasActivePiece && !gameOver)
    {
        fallTimer -= fallInterval;

        if (!tryMoveActive(0, -1))
        {
            lockActivePiece();
            spawnPiece();
            fallTimer = 0.f;
            break;
        }
    }
}

void TetrisBoard::render(sh::Renderer& renderer)
{
    for (Block& block : blocks)
    {
        block.render(renderer);
    }
}

void TetrisBoard::moveHorizontal(int direction)
{
    if (direction != -1 && direction != 1) return;

    tryMoveActive(direction, 0);
}

void TetrisBoard::rotateActive(bool clockwise)
{
    tryRotateActive(clockwise);
}

void TetrisBoard::setSoftDrop(bool enabled)
{
    softDropEnabled = enabled;
}

void TetrisBoard::hardDrop()
{
    if (gameOver || !hasActivePiece) return;

    while (tryMoveActive(0, -1)) {}

    lockActivePiece();
    spawnPiece();
    fallTimer = 0.f;
}

void TetrisBoard::spawnPiece()
{
    if (gameOver) return;

    const TetrominoSpawn piece = blockFactory.create();

    if (!canPlace(piece.cells))
    {
        gameOver = true;
        hasActivePiece = false;
        return;
    }

    activeCells = piece.cells;
    activeShapeIndex = piece.shapeIndex;

    for (std::size_t i = 0; i < activeCells.size(); ++i)
    {
        const glm::ivec2 cell = activeCells[i];
        activeBlockIndices[i] = blocks.size();
        blocks.emplace_back(tetris_grid::gridToWorld(cell.x, cell.y), piece.colour);
    }

    hasActivePiece = true;
    fallTimer = 0.f;
}

bool TetrisBoard::canPlace(const std::array<glm::ivec2, 4>& cells) const
{
    for (const glm::ivec2& cell : cells)
    {
        if (cell.x < 0 || cell.x >= tetris_grid::BOARD_WIDTH || cell.y < 0 || cell.y >= tetris_grid::BOARD_HEIGHT) return false;
        if (occupied[cell.y][cell.x]) return false;
    }

    return true;
}

bool TetrisBoard::tryMoveActive(int dx, int dy)
{
    if (gameOver || !hasActivePiece) return false;

    auto candidateCells = activeCells;

    for (glm::ivec2& cell : candidateCells)
    {
        cell.x += dx;
        cell.y += dy;
    }

    if (!canPlace(candidateCells)) return false;

    activeCells = candidateCells;
    syncActiveBlocks();

    return true;
}

bool TetrisBoard::tryRotateActive(bool clockwise)
{
    if (gameOver || !hasActivePiece) return false;

    // the O tetromino looks the same after rotation
    if (activeShapeIndex == 1) return false;

    // use the second cell as the rotation pivot
    const glm::ivec2 pivot = activeCells[1];

    std::array<glm::ivec2, 4> rotatedCells{};

    for (std::size_t i = 0; i < activeCells.size(); ++i)
    {
        const int offsetX = activeCells[i].x - pivot.x;
        const int offsetY = activeCells[i].y - pivot.y;

        if (clockwise) rotatedCells[i] = glm::ivec2(pivot.x + offsetY, pivot.y - offsetX);
        else rotatedCells[i] = glm::ivec2(pivot.x - offsetY, pivot.y + offsetX);
    }

    // try nearby positions if the rotation hits a wall or stack
    const std::array<glm::ivec2, 9> kicks = {{ {0, 0}, {1, 0}, {-1, 0}, {2, 0}, {-2, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, 1} }};

    for (const glm::ivec2& kick : kicks)
    {
        auto candidateCells = rotatedCells;

        for (glm::ivec2& cell : candidateCells) cell += kick;

        if (canPlace(candidateCells))
        {
            activeCells = candidateCells;
            syncActiveBlocks();
            return true;
        }
    }

    // keep the original shape if all rotation attempts fail
    return false;
}

void TetrisBoard::syncActiveBlocks()
{
    for (std::size_t i = 0; i < activeCells.size(); ++i)
    {
        const glm::ivec2 cell = activeCells[i];
        blocks[activeBlockIndices[i]].setPosition(tetris_grid::gridToWorld(cell.x, cell.y));
    }
}

void TetrisBoard::lockActivePiece()
{
    if (!hasActivePiece) return;

    for (const glm::ivec2& cell : activeCells) occupied[cell.y][cell.x] = true;
    hasActivePiece = false;
}