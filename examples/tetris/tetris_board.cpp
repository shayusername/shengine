#include "tetris_board.h"

TetrisBoard::TetrisBoard()
{
    createBorders();
    createGhostBlocks();
    reset();
}

void TetrisBoard::update(float deltaTime)
{
    if (gameOver || paused || !hasActivePiece) return;

    // avoid large time spikes causing a sudden multi-row drop
    deltaTime = std::clamp(deltaTime, 0.f, 0.25f);

    const float levelFallInterval = std::max(MIN_FALL_INTERVAL, FALL_INTERVAL * std::pow(0.85f, static_cast<float>(level - 1)));

    const float fallInterval = softDropEnabled ? std::max(MIN_SOFT_DROP_INTERVAL, levelFallInterval / SOFT_DROP_DIVISOR) : levelFallInterval;

    fallTimer += deltaTime;

    while (fallTimer >= fallInterval && hasActivePiece)
    {
        fallTimer -= fallInterval;

        if (tryMoveActive(0, -1))
        {
            // one point per manually soft-dropped cell
            if (softDropEnabled) addScore(1); 
        }
        else
        {
            // let the lock-delay timer handle landing
            fallTimer = 0.f;
            break;
        }
    }

    if (!hasActivePiece || gameOver) return;

    if (!canMoveActiveDown())
    {
        lockTimer += deltaTime;

        if (lockTimer >= LOCK_DELAY) lockActivePiece();
    }
    else
    {
        lockTimer = 0.f;
        lockResetCount = 0;
    }
}

void TetrisBoard::render(sh::Renderer& renderer)
{
    for (Block& block : blocks) block.render(renderer);

    // the ghost shows where the active piece would land if hard dropped
    if (hasActivePiece && !gameOver)
    {
        syncGhostBlocks();
        for (Block& ghost : ghostBlocks) ghost.render(renderer);
    }

    for (Block& border : borderBlocks) border.render(renderer);
}

void TetrisBoard::moveHorizontal(int direction)
{
    if (paused || gameOver || !hasActivePiece) return;

    if (direction == -1 || direction == 1) tryMoveActive(direction, 0);
}

void TetrisBoard::rotateActive(bool clockwise)
{
    if (paused || gameOver || !hasActivePiece) return;

    tryRotateActive(clockwise);
}

void TetrisBoard::setSoftDrop(bool enabled)
{
    if (paused || gameOver) enabled = false;

    // avoid an immediate burst of falling
    if (softDropEnabled != enabled) fallTimer = 0.f;
    softDropEnabled = enabled;
}

void TetrisBoard::hardDrop()
{
    if (paused || gameOver || !hasActivePiece) return;

    int droppedRows = 0;
    while (tryMoveActive(0, -1)) ++droppedRows;

    addScore(droppedRows * 2); // tow points per hard-dropped cell
    lockActivePiece();
}

void TetrisBoard::holdActivePiece()
{
    if (paused || gameOver || !hasActivePiece || holdUsed) return;

    const TetrominoSpawn outgoingPiece = activePiece;
    removeActiveBlocks();

    fallTimer = 0.f;
    lockTimer = 0.f;
    lockResetCount = 0;

    if (!hasHeldPiece)
    {
        heldPiece = outgoingPiece;
        hasHeldPiece = true;

        // the empty hold slot is filled and the next queued piece enters
        spawnNextPiece();
    }
    else
    {
        const TetrominoSpawn incomingPiece = heldPiece;
        heldPiece = outgoingPiece;
        activatePiece(incomingPiece);
    }

    // holding may only be used once until this piece locks
    holdUsed = true;
}

void TetrisBoard::togglePause()
{
    if (gameOver) return;

    paused = !paused;
    fallTimer = 0.f;

    // do not let a held soft-drop key survive a pause transition
    softDropEnabled = false;
}

void TetrisBoard::reset()
{
    blocks.clear();
    blockCells.clear();

    for (auto& row : occupied) row.fill(false);

    score = 0;
    lines = 0;
    level = 1;

    fallTimer = 0.f;
    lockTimer = 0.f;
    lockResetCount = 0;

    activeShapeIndex = -1;
    hasActivePiece = false;
    hasHeldPiece = false;
    holdUsed = false;
    softDropEnabled = false;
    paused = false;
    gameOver = false;

    blockFactory.reset();
    nextPiece = blockFactory.create();
    spawnNextPiece();
}

void TetrisBoard::spawnNextPiece()
{
    if (gameOver) return;

    const TetrominoSpawn pieceToSpawn = nextPiece;
    nextPiece = blockFactory.create();

    if (activatePiece(pieceToSpawn)) holdUsed = false;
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

bool TetrisBoard::canMoveActiveDown() const
{
    if (!hasActivePiece) return false;

    auto candidateCells = activeCells;
    for (glm::ivec2& cell : candidateCells) --cell.y;

    return canPlace(candidateCells);
}

bool TetrisBoard::tryMoveActive(int dx, int dy)
{
    if (gameOver || !hasActivePiece) return false;

    const bool wasGrounded = !canMoveActiveDown();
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

    if (dy < 0)
    {
        lockTimer = 0.f;
        if (!wasGrounded) lockResetCount = 0;
    }
    else if (dx != 0 && wasGrounded && lockResetCount < MAX_LOCK_RESETS)
    {
        lockTimer = 0.f;
        ++lockResetCount;
    }

    return true;
}

bool TetrisBoard::tryRotateActive(bool clockwise)
{
    if (gameOver || !hasActivePiece) return false;

    // the O tetromino looks the same after rotation
    if (activeShapeIndex == 1) return false;

    const bool wasGrounded = !canMoveActiveDown();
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

        if (!canPlace(candidateCells)) continue;
        
        activeCells = candidateCells;
        syncActiveBlocks();

        if (wasGrounded && lockResetCount < MAX_LOCK_RESETS)
        {
            lockTimer = 0.f;
            ++lockResetCount;
        }

        return true;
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

        blocks[index].setPosition(tetris_grid::gridToWorld(cell.x, cell.y));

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

    fallTimer = 0.f;
    lockTimer = 0.f;
    lockResetCount = 0;

    spawnNextPiece();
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
    const int scoreIndex = std::min(rowsCleared, 4);
    addScore(lineScores[scoreIndex] * level);

    // count all cleared rows before updating the level
    lines += rowsCleared;
    level = lines / 10 + 1;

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
        int rowsBelow = 0;

        for (int row = 0; row < oldRow; ++row) if (fullRows[row]) ++rowsBelow;

        blockCells[i].y -= rowsBelow;
        blocks[i].setPosition(tetris_grid::gridToWorld(blockCells[i].x, blockCells[i].y));
    }

    // rebuild the collision grid from the blocks' new positions
    for (auto& row : occupied) row.fill(false);
    for (const glm::ivec2& cell : blockCells) occupied[cell.y][cell.x] = true;
}

void TetrisBoard::addScore(int points)
{
    if (points <= 0) return;

    score += points;
    highScore = std::max(highScore, score);
}

void TetrisBoard::removeActiveBlocks()
{
    if (!hasActivePiece) return;

    if (blocks.size() >= activeCells.size())
    {
        const auto firstActive = blocks.end() - static_cast<std::ptrdiff_t>(activeCells.size());
        blocks.erase(firstActive, blocks.end());
    }

    if (blockCells.size() >= activeCells.size())
    {
        const auto firstActiveCell = blockCells.end() - static_cast<std::ptrdiff_t>(activeCells.size());
        blockCells.erase(firstActiveCell, blockCells.end());
    }

    hasActivePiece = false;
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

void TetrisBoard::createGhostBlocks()
{
    const glm::vec3 ghostColour(0.38f, 0.38f, 0.42f);

    for (int i = 0; i < 4; ++i)
    {
        ghostBlocks.emplace_back(tetris_grid::gridToWorld(0, 0), ghostColour);
        ghostBlocks.back().setScale(glm::vec3(tetris_grid::CELL_SIZE * 0.42f));
    }
}

void TetrisBoard::syncGhostBlocks()
{
    auto ghostCells = activeCells;

    while (true)
    {
        auto candidateCells = ghostCells;
        for (glm::ivec2& cell : candidateCells) --cell.y;

        if (!canPlace(candidateCells)) break;

        ghostCells = candidateCells;
    }

    for (std::size_t i = 0; i < ghostCells.size(); ++i)
    {
        ghostBlocks[i].setPosition(tetris_grid::gridToWorld(ghostCells[i].x, ghostCells[i].y));
    }
}

bool TetrisBoard::activatePiece(const TetrominoSpawn& piece)
{
    int minX = piece.offsets[0].x;
    int maxX = piece.offsets[0].x;
    int maxY = piece.offsets[0].y;

    for (const glm::ivec2& offset : piece.offsets)
    {
        minX = std::min(minX, offset.x);
        maxX = std::max(maxX, offset.x);
        maxY = std::max(maxY, offset.y);
    }

    const int minColumn = -minX;
    const int maxColumn = tetris_grid::BOARD_WIDTH - 1 - maxX;

    if (minColumn > maxColumn)
    {
        gameOver = true;
        hasActivePiece = false;
        return false;
    }

    // keep the original random horizontal spawn position behaviour
    std::uniform_int_distribution<int> columnDist(minColumn, maxColumn);
    const int baseColumn = columnDist(spawnRng);
    const int baseRow = tetris_grid::BOARD_HEIGHT - 1 - maxY;

    std::array<glm::ivec2, 4> candidateCells{};
    for (std::size_t i = 0; i < piece.offsets.size(); ++i) candidateCells[i] = glm::ivec2(baseColumn + piece.offsets[i].x, baseRow + piece.offsets[i].y);

    if (!canPlace(candidateCells))
    {
        gameOver = true;
        hasActivePiece = false;
        return false;
    }

    activePiece = piece;
    activeShapeIndex = piece.shapeIndex;
    activeCells = candidateCells;

    for (std::size_t i = 0; i < activeCells.size(); ++i)
    {
        const glm::ivec2 cell = activeCells[i];
        activeBlockIndices[i] = blocks.size();

        blocks.emplace_back(tetris_grid::gridToWorld(cell.x, cell.y), piece.colour);
        blockCells.push_back(cell);
    }

    hasActivePiece = true;
    fallTimer = 0.f;
    lockTimer = 0.f;
    lockResetCount = 0;
    return true;
}