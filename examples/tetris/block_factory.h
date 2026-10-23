#pragma once
#include "tetris_grid.h"

#include <random>
#include <vector>
#include <array>

struct TetrominoSpawn
{
	std::array<glm::ivec2, 4> cells{};
	glm::vec3 colour{ 1.f };
	int shapeIndex = 0;
};

class BlockFactory
{
public:
	BlockFactory();

	TetrominoSpawn create();

private:
	std::mt19937 rng;
};