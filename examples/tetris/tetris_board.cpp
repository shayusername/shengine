#include "tetris_board.h"

TetrisBoard::TetrisBoard()
{
    createBorders();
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
    for (Block& block : blocks) block.render(renderer);
    for (Block& border : borderBlocks) border.render(renderer);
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
    // avoid an immediate burst of falling
    if (softDropEnabled != enabled) fallTimer = 0.f;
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

    // prevent spawning in occupied cell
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
        blockCells.push_back(cell);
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

    // check all four cells before moving any of them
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
        const std::size_t index = activeBlockIndices[i];

        blocks[activeBlockIndices[i]].setPosition(tetris_grid::gridToWorld(cell.x, cell.y));

        // keep the logical cell position in sync with the cube
        blockCells[index] = cell;
    }
}

void TetrisBoard::lockActivePiece()
{
    if (!hasActivePiece) return;

    // mark all four cells as occupied
    for (const glm::ivec2& cell : activeCells) occupied[cell.y][cell.x] = true;

    hasActivePiece = false;

    clearFullRows();
}

void TetrisBoard::clearFullRows()
{
    std::array<bool, tetris_grid::BOARD_HEIGHT> fullRows{};

    int rowsCleared = 0;

    // find every completely occupied row
    for (int row = 0; row < tetris_grid::BOARD_HEIGHT; ++row)
    {
        bool full = true;

        for (int column = 0; column < tetris_grid::BOARD_WIDTH; ++column)
        {
            if (!occupied[row][column])
            {
                full = false;
                break;
            }
        }

        if (full)
        {
            fullRows[row] = true;
            ++rowsCleared;
        }
    }

    if (rowsCleared == 0) return;

    // standard classic scoring; 1 row = 100, 2 = 300, 3 = 500, 4 = 800
    constexpr int lineScores[] = { 0, 100, 300, 500, 800 };
    score += lineScores[rowsCleared];

    // remove all cubes that belong to cleared rows
    for (std::size_t i = blocks.size(); i > 0; --i)
    {
        const std::size_t index = i - 1;
        const int row = blockCells[index].y;

        if (fullRows[row])
        {
            blocks.erase(blocks.begin() + static_cast<std::ptrdiff_t>(index));
            blockCells.erase(blockCells.begin() + static_cast<std::ptrdiff_t>(index));
        }
    }

    // shift remaining cubes down by the number of cleared rows
    for (std::size_t i = 0; i < blocks.size(); ++i)
    {
        const int oldRow = blockCells[i].y;
        int clearedRowsBelow = 0;

        for (int row = 0; row < oldRow; ++row) if (fullRows[row]) ++clearedRowsBelow;

        blockCells[i].y -= clearedRowsBelow;

        blocks[i].setPosition(tetris_grid::gridToWorld(blockCells[i].x, blockCells[i].y));
    }

    // rebuild the collision grid from the blocks' new positions
    for (auto& row : occupied) row.fill(false);
    for (const glm::ivec2& cell : blockCells) occupied[cell.y][cell.x] = true;
}

void TetrisBoard::createBorders()
{
    const glm::vec3 white(1.f);

    // vertical borders
    for (int row = 0; row < tetris_grid::BOARD_HEIGHT; ++row)
    {
        borderBlocks.emplace_back(tetris_grid::gridToWorld(-1, row), white);
        borderBlocks.emplace_back(tetris_grid::gridToWorld(tetris_grid::BOARD_WIDTH, row), white);
    }

    // bottom border
    for (int column = -1; column <= tetris_grid::BOARD_WIDTH; ++column)
    {
        borderBlocks.emplace_back(tetris_grid::gridToWorld(column, -1), white);
    }
}