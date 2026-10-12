#include "game.h"

Game::Game() : window(1920, 1080, "tetris"), input(window), camera(glm::vec3(0.f, 0.f, 5.f)) {}

void Game::handleInput()
{
    // close game
    if (input.isKeyPressed(sh::Key::Escape)) window.close();
}

void Game::update()
{
    // spin cube
    rotation += 1.f;
    block1.setRotation(glm::vec3(rotation));
}

void Game::render()
{
    // start renderer
    renderer.clear(glm::vec4(0.f, 0.f, 0.f, 1.f));
    renderer.begin(camera, window.aspectRatio());

    // draw objects
    block1.render(renderer);
}