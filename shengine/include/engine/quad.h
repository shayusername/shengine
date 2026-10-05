#pragma once
#include "game_object.h"
#include "primitives.h"

namespace sh
{
	class Quad : public GameObject
	{
	public:
		// 2d shape with 4 corners
		explicit Quad(Transform t = {}, Material m = {})
			: GameObject(primitives::quad(), Bounds{ glm::vec3(-0.5f, -0.5f, 0.f), glm::vec3(0.5f, 0.5f, 0.f) }, ColliderShape::Box, std::move(t), std::move(m)) {}
	};
}