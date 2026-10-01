#pragma once
#include <glm/glm.hpp>

namespace sh
{
	// a single point light
	struct Light
	{
		glm::vec3 position{ 0.f };
		glm::vec3 colour{ 1.f };
		float ambientStrength{ 0.1f };
		float specularStrength{ 0.5f };
	};
}