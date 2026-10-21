#pragma once
#include "../shengine.h"

class Block
{
public:
	Block(glm::vec3 pos, glm::vec3 col = glm::vec3(1.f));

	void update(float dt);
	void render(sh::Renderer& renderer);

	// getters
	glm::vec3 getPosition() const { return cube.transform.position; };

	// setters
	void setRotation(glm::vec3 rot) { cube.transform.rotation = rot; };
	void setPosition(glm::vec3 pos) { cube.transform.position = pos; };
	void setScale(glm::vec3 scale) { cube.transform.scale = scale; };

private:
	sh::Cube cube;

	static constexpr float FALL_SPEED = 2.f;
};