#pragma once
#include <glm/glm.hpp>

namespace sh
{
	struct Light
	{
		glm::vec3 position{ 0.f };
		glm::vec3 ambient{ 0.2f };
		glm::vec3 diffuse{ 0.5f };
		glm::vec3 specular{ 1.f };
	};
}