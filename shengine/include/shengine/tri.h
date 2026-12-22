#pragma once
#include "game_object.h"
#include "primitives.h"

namespace sh
{
	class Tri : public GameObject
	{
	public:
		// 2d shape with 3 corners
		explicit Tri(Transform t = {}, Material m = {});
		Tri(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, Transform t = {}, Material m = {});
	};
}