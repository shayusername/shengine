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
    // close game
    if (input.isKeyPressed(sh::Key::Escape)) window.close();
}

void Game::update()
{
    if (gameOver || !hasActivePiece) return;

    // accumulate frame time instead of pausing the program
    fallTimer += window.deltaTime();

    // advance by whole grid rows when enough time has elapsed
    while (fallTimer >= FALL_INTERVAL && hasActivePiece && !gameOver)
    {
        fallTimer -= FALL_INTERVAL;

        if (canMoveActiveDown()) moveActiveDown();
        else
        {
            // the entire shape has landed
            lockActivePiece();

            // create the next shape
            spawnPiece();

            // give the new shape a full fall interval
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

    // check the entire spawn area before creating any cubes
    for (const glm::ivec2& cell : piece.cells)
    {
        if (cell.x < 0 || cell.x >= tetris_grid::BOARD_WIDTH || cell.y < 0 || cell.y >= tetris_grid::BOARD_HEIGHT || occupied[cell.y][cell.x])
        {
            gameOver = true;
            hasActivePiece = false;
            return;
        }
    }

    // create the four cubes and remember their grid cells
    for (std::size_t i = 0; i < piece.cells.size(); ++i)
    {
        const glm::ivec2 cell = piece.cells[i];
        
        activeCells[i] = cell;
        activeBlockIndices[i] = blocks.size();

        blocks.emplace_back(tetris_grid::gridToWorld(cell.x, cell.y), piece.colour);
    }

    hasActivePiece = true;
    fallTimer = 0.f;
}

bool Game::canMoveActiveDown() const
{
    for (const glm::ivec2& cell : activeCells)
    {
        const int nextRow = cell.y - 1;

        // the bottom of the board is row zero
        if (nextRow < 0) return false;

        // a landed block directly underneath prevents movement
        if (occupied[nextRow][cell.x]) return false;
    }

    // all four cells have room to move down
    return true;
}

void Game::moveActiveDown()
{
    for (std::size_t i = 0; i < activeCells.size(); ++i)
    {
        // move the logical cell by exactly one row
        --activeCells[i].y;

        // snap the corresponding cube to the cells world pos
        const glm::ivec2 cell = activeCells[i];

        blocks[activeBlockIndices[i]].setPosition(tetris_grid::gridToWorld(cell.x, cell.y));
    }
}

void Game::lockActivePiece()
{
    // mark all four cells as occupied together
    for (const glm::ivec2& cell : activeCells) occupied[cell.y][cell.x] = true;
    
    hasActivePiece = false;
}