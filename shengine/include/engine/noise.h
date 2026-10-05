#pragma once
#include <array>
#include <cmath>
#include <numeric>
#include <random>
#include <utility>
#include <glm/glm.hpp>

namespace sh
{
	// randomness
	class PerlinNoise
	{
	public:
		explicit PerlinNoise(unsigned int seed = 0);

		float noise(float x, float y) const; // one layer of noise
		float fbm(float x, float y, int octaves = 4, float lacunarity = 2.f, float gain = 0.5f) const; // several layers added together

	private:
		std::array<int, 512> m_perm;
	};
}