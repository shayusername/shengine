#pragma once
#include "../shengine.h"

class Block
{
public:
	Block(glm::vec3 pos);

	void update();
	void render(sh::Renderer& renderer);

	// getters
	glm::vec3 getPosition() { return cube.transform.position; };

	// setters
	void setRotation(glm::vec3 rot) { cube.transform.rotation = rot; };
	void setPosition(glm::vec3 pos) { cube.transform.position = pos; };
	void setScale(glm::vec3 scale) { cube.transform.scale = scale; };

private:
	sh::Cube cube;
};