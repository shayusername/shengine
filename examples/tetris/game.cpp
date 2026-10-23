#include "game.h"

#include <chrono>
#include <thread>

Game::Game() : window(1920, 1080, "tetris"), input(window), camera(glm::vec3(0.f, 0.f, 15.f)) 
{
    // spawn the first block on init
    spawnPiece();
}

void Game::handleInput()
{
    if (input.isKeyPressed(sh::Key::Escape)) window.close();

    const float deltaTime = window.deltaTime();
    const bool leftDown = input.isKeyPressed(sh::Key::Left);
    const bool rightDown = input.isKeyPressed(sh::Key::Right);
    const bool rotateCWDown = input.isKeyPressed(sh::Key::Up);
    const bool rotateCCWDown = input.isKeyPressed(sh::Key::Z);
    const bool hardDropDown = input.isKeyPressed(sh::Key::Space);

    if (!gameOver && hasActivePiece)
    {
        // handle horizontal movement with an initial move, a repeat delay, and then continuous repeated movement
        auto processHorizontalInput = [&](bool isDown, bool& wasDown, float& heldTime, float& repeatTimer, int direction)
            {
                if (!isDown)
                {
                    wasDown = false;
                    heldTime = 0.f;
                    repeatTimer = 0.f;
                    return;
                }

                if (!wasDown)
                {
                    // move immediately when the key is first pressed.
                    tryMoveActive(direction, 0);
                    heldTime = 0.f;
                    repeatTimer = 0.f;
                }
                else
                {
                    heldTime += deltaTime;

                    if (heldTime >= HORIZONTAL_REPEAT_DELAY)
                    {
                        repeatTimer += deltaTime;

                        if (repeatTimer >= HORIZONTAL_REPEAT_INTERVAL)
                        {
                            tryMoveActive(direction, 0);
                            repeatTimer = 0.f;
                        }
                    }
                }

                wasDown = true;
            };

        // if both directions are held, avoid moving in both directions during the same frame
        if (leftDown && rightDown)
        {
            leftWasDown = true;
            rightWasDown = true;
            leftHeldTime = 0.f;
            rightHeldTime = 0.f;
            leftRepeatTimer = 0.f;
            rightRepeatTimer = 0.f;
        }
        else
        {
            processHorizontalInput(leftDown, leftWasDown, leftHeldTime, leftRepeatTimer, -1);
            processHorizontalInput(rightDown, rightWasDown, rightHeldTime, rightRepeatTimer, 1);
        }

        // rotate clockwise on the initial Up press
        if (rotateCWDown && !rotateCWWasDown) tryRotateActive(true);

        // rotate counter-clockwise on the initial Z press
        if (rotateCCWDown && !rotateCCWWasDown) tryRotateActive(false);

        // hard drop on the initial Space press
        if (hardDropDown && !hardDropWasDown) hardDropActive();
    }
    else
    {
        // keep horizontal key state synchronised
        leftWasDown = leftDown;
        rightWasDown = rightDown;
        leftHeldTime = 0.f;
        rightHeldTime = 0.f;
        leftRepeatTimer = 0.f;
        rightRepeatTimer = 0.f;
    }

    rotateCWWasDown = rotateCWDown;
    rotateCCWWasDown = rotateCCWDown;
    hardDropWasDown = hardDropDown;
}

void Game::update()
{
    if (gameOver || !hasActivePiece) return;

    const float dt = window.deltaTime();
    const bool softDrop = input.isKeyPressed(sh::Key::Down);
    const float fallInterval = softDrop ? SOFT_DROP_INTERVAL : FALL_INTERVAL;
    fallTimer += dt;

    while (fallTimer >= fallInterval && hasActivePiece && !gameOver)
    {
        fallTimer -= fallInterval;

        if (tryMoveActive(0, -1))
        {
            // the active piece moved down one grid row
        }
        else
        {
            // lock all four cells and spawn the next piece
            lockActivePiece();
            spawnPiece();

            // give the new piece a fresh fall interval
            fallTimer = 0.f;
            break;
        }
    }
}

void Game::render()
{
    // start renderer
    renderer.clear(glm::vec4(0.f, 0.f, 0.f, 1.f));
    renderer.begin(camera, window.aspectRatio());

    // draw objects
    for (Block& block : blocks) block.render(renderer);
}

void Game::spawnPiece()
{
    if (gameOver) return;

    const TetrominoSpawn piece = blockFactory.create();

    // do not spawn a piece into occupied cells or outside the board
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

bool Game::canPlace(const std::array<glm::ivec2, 4>& cells) const
{
    for (const glm::ivec2& cell : cells)
    {
        if (cell.x < 0 || cell.x >= tetris_grid::BOARD_WIDTH || cell.y < 0 || cell.y >= tetris_grid::BOARD_HEIGHT) return false;
        if (occupied[cell.y][cell.x]) return false;
    }

    return true;
}

bool Game::tryMoveActive(int dx, int dy)
{
    if (!hasActivePiece || gameOver) return false;

    std::array<glm::ivec2, 4> candidateCells = activeCells;

    for (glm::ivec2& cell : candidateCells)
    {
        cell.x += dx;
        cell.y += dy;
    }

    // validate the entire piece before changing any positions
    if (!canPlace(candidateCells)) return false;

    activeCells = candidateCells;
    syncActiveBlocks();

    return true;
}

bool Game::tryRotateActive(bool clockwise)
{
    if (!hasActivePiece || gameOver) return false;

    // the O piece is unchanged by rotation
    if (activeShapeIndex == 1) return false;

    // use the second cell as the rotation pivot
    const glm::ivec2 pivot = activeCells[1];
    std::array<glm::ivec2, 4> rotatedCells{};

    for (std::size_t i = 0; i < activeCells.size(); ++i)
    {
        const int offsetX = activeCells[i].x - pivot.x;
        const int offsetY = activeCells[i].y - pivot.y;

        // clockwise rotation in a grid where Y increases upward
        if (clockwise) rotatedCells[i] = glm::ivec2( pivot.x + offsetY, pivot.y - offsetX);
        // counter clockwise rotation
        else rotatedCells[i] = glm::ivec2(pivot.x - offsetY, pivot.y + offsetX);
    }

    // basic wall kicks: try the rotation in place first, then adjust horizontally or vertically if necessary
    const std::array<glm::ivec2, 9> kicks =
    { {
        glm::ivec2(0, 0),
        glm::ivec2(1, 0),
        glm::ivec2(-1, 0),
        glm::ivec2(2, 0),
        glm::ivec2(-2, 0),
        glm::ivec2(0, 1),
        glm::ivec2(0, -1),
        glm::ivec2(1, 1),
        glm::ivec2(-1, 1)
    } };

    for (const glm::ivec2& kick : kicks)
    {
        std::array<glm::ivec2, 4> candidateCells = rotatedCells;

        for (glm::ivec2& cell : candidateCells) cell += kick;

        if (canPlace(candidateCells))
        {
            activeCells = candidateCells;
            syncActiveBlocks();
            return true;
        }
    }

    // every rotation candidate collided, so leave the piece unchanged
    return false;
}

void Game::syncActiveBlocks()
{
    for (std::size_t i = 0; i < activeCells.size(); ++i)
    {
        const glm::ivec2 cell = activeCells[i];

        blocks[activeBlockIndices[i]].setPosition(tetris_grid::gridToWorld(cell.x, cell.y));
    }
}

void Game::lockActivePiece()
{
    if (!hasActivePiece) return;

    // mark all four cells as occupied together
    for (const glm::ivec2& cell : activeCells) occupied[cell.y][cell.x] = true;
    
    hasActivePiece = false;
}

void Game::hardDropActive()
{
    if (!hasActivePiece || gameOver) return;

    // drop until the next row would collide
    while (tryMoveActive(0, -1)) {}

    lockActivePiece();
    spawnPiece();

    fallTimer = 0.f;
}