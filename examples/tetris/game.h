#pragma once
#include "block_factory.h"

#include <algorithm>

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

	std::vector<Block> blocks;
	BlockFactory blockFactory;
};