#pragma once
#include "game_object.h"
#include "primitives.h"

namespace sh
{
	class Cube : public GameObject
	{
	public:
		// 3d shape with 8 corners
		explicit Cube(Transform t = {}, Material m = {}) 
			: GameObject(primitives::cube(), Bounds{ glm::vec3(-0.5f), glm::vec3(0.5f) }, ColliderShape::Box, std::move(t), std::move(m)) {}
	};
}