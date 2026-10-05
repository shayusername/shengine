#include "../include/engine/noise.h"

namespace
{
	// eases the blend between lattice points so the result has no visible grid
	float fade(float t) { return t * t * t * (t * (t * 6.f - 15.f) + 10.f); }

	// the dot product of the offset (x, y) with one of four diagonal directions, picked by the hash
	float grad(int hash, float x, float y)
	{
		switch (hash & 3)
		{
		case 0:  return  x + y;
		case 1:  return -x + y;
		case 2:  return  x - y;
		default: return -x - y;
		}
	}
}

namespace sh
{
	PerlinNoise::PerlinNoise(unsigned int seed)
	{
		std::array<int, 256> p;
		std::iota(p.begin(), p.end(), 0);
		std::mt19937 rng(seed);
		for (int i = 255; i > 0; --i) std::swap(p[i], p[rng() % (i + 1)]);
		for (int i = 0; i < 512; ++i) m_perm[i] = p[i & 255];
	}

	float PerlinNoise::noise(float x, float y) const
	{
		const float fx = std::floor(x);
		const float fy = std::floor(y);
		const int xi = static_cast<int>(fx) & 255;
		const int yi = static_cast<int>(fy) & 255;
		x -= fx;
		y -= fy;
		const float u = fade(x);
		const float v = fade(y);

		// a pseudo-random hash for each of the cell's four corners
		const int aa = m_perm[m_perm[xi] + yi];
		const int ab = m_perm[m_perm[xi] + yi + 1];
		const int ba = m_perm[m_perm[xi + 1] + yi];
		const int bb = m_perm[m_perm[xi + 1] + yi + 1];

		const float x1 = glm::mix(grad(aa, x, y), grad(ba, x - 1.f, y), u);
		const float x2 = glm::mix(grad(ab, x, y - 1.f), grad(bb, x - 1.f, y - 1.f), u);
		return glm::mix(x1, x2, v);
	}

	float PerlinNoise::fbm(float x, float y, int octaves, float lacunarity, float gain) const
	{
		float sum = 0.f, total = 0.f, amplitude = 1.f, frequency = 1.f;
		for (int i = 0; i < octaves; ++i)
		{
			sum += amplitude * noise(x * frequency, y * frequency);
			total += amplitude;
			amplitude *= gain;
			frequency *= lacunarity;
		}
		return total > 0.f ? sum / total : 0.f;
	}
}