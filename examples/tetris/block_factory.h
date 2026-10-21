#pragma once
#include "block.h"

#include <random>
#include <vector>
#include <array>

class BlockFactory
{
public:
	BlockFactory();

	// create a new random tetromino
	void spawn(std::vector<Block>& blocks);

	// spawn new tetrominoes
	void update(float dt, std::vector<Block>& blocks);

private:
	std::mt19937 rng;

	float spawnTimer = 0.f;
	float spawnInterval = 1.25f;
	float spawnY = 7.f;
};