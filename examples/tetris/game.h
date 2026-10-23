#pragma once

#include "../shengine.h"
#include "tetris_board.h"
#include "tetris_input_handler.h"

#include <cstddef>

class Game
{
public:
	Game();

	void handleInput();
	void update();
	void render();

	sh::Window& getWindow() { return window; }

private:
    sh::Window window;
    sh::Camera camera;
    sh::Renderer renderer;
    sh::Input input;

	TetrisBoard board;
	TetrisInputHandler inputHandler;
};