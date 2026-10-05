#pragma once
#include <algorithm>

#include "game_object.h"
#include "primitives.h"

namespace sh
{
	class Sphere : public GameObject
	{
	public:
		// 3d shape with however many corners a sphere has
		explicit Sphere(Transform t = {}, Material m = {});
		Sphere(int segments, int rings, Transform t = {}, Material m = {});
		float radius() const;
	};

}