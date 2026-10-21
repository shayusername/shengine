#include "block.h"
#include "game.h"

Block::Block(glm::vec3 pos, glm::vec3 col) 
	: cube(sh::Transform{ .position = pos, .scale = glm::vec3(0.9f) }, sh::Material{ col }) {}

void Block::update(float dt)
{
	// move down at a constant speed
	cube.transform.position.y -= FALL_SPEED * dt;
}

void Block::render(sh::Renderer& renderer)
{
	renderer.draw(cube);
}