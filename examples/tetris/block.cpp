#include "block.h"
#include "game.h"

Block::Block(glm::vec3 pos)
{
	cube.transform.position = pos;
}

void Block::update()
{
}

void Block::render(sh::Renderer& renderer)
{
	renderer.draw(cube);
}