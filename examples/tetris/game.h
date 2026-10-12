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

	Block block1{ glm::vec3(0.f, 5.f, 0.f) };
};