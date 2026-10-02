#pragma once
#include <glm/glm.hpp>

namespace sh
{
	// parallel rays from infinitely far away, like the sun
	struct DirectionalLight
	{
		glm::vec3 direction{ 0.f, -1.f, 0.f };
		glm::vec3 ambient{ 0.2f };
		glm::vec3 diffuse{ 0.5f };
		glm::vec3 specular{ 1.f };
	};

	// shines in all directions from a position and fades with distance
	struct PointLight
	{
		glm::vec3 position{ 0.f };
		glm::vec3 ambient{ 0.2f };
		glm::vec3 diffuse{ 0.5f };
		glm::vec3 specular{ 1.f };

		float constant{ 1.f };
		float linear{ 0.09f };
		float quadratic{ 0.032f };
	};

	// a point light restricted to a cone
	struct SpotLight
	{
		glm::vec3 position{ 0.f };
		glm::vec3 direction{ 0.f, 0.f, -1.f };
		glm::vec3 ambient{ 0.2f };
		glm::vec3 diffuse{ 0.5f };
		glm::vec3 specular{ 1.f };

		float constant{ 1.f };
		float linear{ 0.09f };
		float quadratic{ 0.032f };

		float innerAngle{ 12.5f };
		float outerAngle{ 17.5f };
	};
}