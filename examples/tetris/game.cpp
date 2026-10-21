#include "game.h"

#include <chrono>
#include <thread>

Game::Game() : window(1920, 1080, "tetris"), input(window), camera(glm::vec3(0.f, 0.f, 15.f)) 
{
    // spawn one shape on game init
    blockFactory.spawn(blocks);
}

void Game::handleInput()
{
    // close game
    if (input.isKeyPressed(sh::Key::Escape)) window.close();
}

void Game::update()
{
    // get elapsed time for this frame
    const float dt = window.deltaTime();

    // update every cube in the game
    for (Block& block : blocks) block.update(dt);

    // spawn new shapes
    blockFactory.update(dt, blocks);

    // remove cubes that have fallen off screen
    constexpr float bottomY = -8.5f;
    blocks.erase(std::remove_if(blocks.begin(), blocks.end(), [](const Block& block) {return block.getPosition().y < bottomY; }), blocks.end());
}

void Game::render()
{
    // start renderer
    renderer.clear(glm::vec4(0.f, 0.f, 0.f, 1.f));
    renderer.begin(camera, window.aspectRatio());

    // draw objects
    for (Block& block : blocks) block.render(renderer);
}