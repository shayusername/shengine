#include "game.h"

#include <chrono>
#include <thread>

Game::Game() : window(1920, 1080, "tetris"), input(window), camera(glm::vec3(0.f, 0.f, 15.f)) {}

void Game::handleInput()
{
    // close game
    if (input.isKeyPressed(sh::Key::Escape)) window.close();
}

void Game::update()
{
    block1.setPosition(block1.getPosition() - glm::vec3(0.f, 1.f, 0.f));

    std::this_thread::sleep_for(std::chrono::nanoseconds(10));
    std::this_thread::sleep_until(std::chrono::system_clock::now() + std::chrono::seconds(1));
}

void Game::render()
{
    // start renderer
    renderer.clear(glm::vec4(0.f, 0.f, 0.f, 1.f));
    renderer.begin(camera, window.aspectRatio());

    // draw objects
    block1.render(renderer);
}