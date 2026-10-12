#pragma once
#include "block.h"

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

	Block block1;

	float rotation = 0.f;
};