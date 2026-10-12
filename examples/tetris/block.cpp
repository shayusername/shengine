#include "block.h"
#include "game.h"

Block::Block()
{
}

void Block::update()
{
}

void Block::render(sh::Renderer& renderer)
{
	renderer.draw(cube);
}