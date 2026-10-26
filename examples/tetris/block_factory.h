#pragma once
#include "tetris_grid.h"

#include <random>
#include <vector>
#include <array>

// offsets are local grid co-ords, not board positions
struct TetrominoSpawn
{
	std::array<glm::ivec2, 4> offsets{};
	glm::vec3 colour{ 1.f };
	int shapeIndex = 0;
};

class BlockFactory
{
public:
	BlockFactory();

	// returns the next piece
	TetrominoSpawn create();

	// starts a fresh sequence
	void reset();

private:
	int nextShapeIndex();
	void refillBag();

	std::mt19937 rng;
	std::array<int, 7> bag{};
	std::size_t bagIndex = bag.size();
};