#include "game.h"

Game::Game() : window(1920, 1080, "tetris"), input(window), camera(glm::vec3(0.f, 0.f, 17.5f)) {}

void Game::handleInput()
{
    dt = window.deltaTime();
    inputHandler.handleInput(input, window, board, dt);
}

void Game::update()
{
    board.update(dt);
}

void Game::render()
{
    // start renderer
    renderer.clear(glm::vec4(0.f, 0.f, 0.f, 1.f));
    renderer.begin(camera, window.aspectRatio());

    // draw objects
    board.render(renderer);
    ui.render(renderer, board);
}