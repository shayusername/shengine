#pragma once
#include "../shengine.h"

class Block
{
public:
	Block();

	void update();
	void render(sh::Renderer& renderer);

	// setters
	void setRotation(glm::vec3 val) { cube.transform = { .rotation = val }; };

private:
	sh::Cube cube;
};