#pragma once
#include <glm/glm.hpp>

namespace sh
{
	struct Material
	{
		glm::vec3 ambient{ 1.f };
		glm::vec3 diffuse{ 1.f };
		glm::vec3 specular{ 0.5f };
		float shininess{ 32.f };

		static Material fromColour(const glm::vec3& colour, const glm::vec3& specular = glm::vec3(0.5f), float shininess = 32.f)
		{
			return { colour, colour, specular, shininess };
		}
	};
}