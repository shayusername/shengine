#pragma once
#include "tetris_grid.h"

#include <random>
#include <vector>
#include <array>

struct TetrominoSpawn
{
	std::array<glm::ivec2, 4> cells{};
	glm::vec3 colour{ 1.f };
};

class BlockFactory
{
public:
	BlockFactory();

	TetrominoSpawn create();

private:
	std::mt19937 rng;

	float spawnTimer = 0.f;
	float spawnInterval = 1.25f;
	float spawnY = 7.f;
};