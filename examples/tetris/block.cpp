#include "block.h"
#include "game.h"

Block::Block(glm::vec3 pos, glm::vec3 col) 
	: cube(sh::Transform{ .position = pos, .scale = glm::vec3(tetris_grid::CELL_SIZE * 0.9f) }, sh::Material{ col }) {}

void Block::render(sh::Renderer& renderer)
{
	renderer.draw(cube);
}