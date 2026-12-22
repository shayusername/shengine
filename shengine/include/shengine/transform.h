#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

namespace sh
{
	struct Transform
	{
		glm::vec3 position{ 0.f };
		glm::vec3 rotation{ 0.f }; // euler angles in degrees
		glm::vec3 scale{ 1.f };

		glm::mat4 matrix() const
		{
			// most objects aren't rotated
			if (rotation == glm::vec3(0.f))
			{
				glm::mat4 m(1.f);
				m[0][0] = scale.x;
				m[1][1] = scale.y;
				m[2][2] = scale.z;
				m[3] = glm::vec4(position, 1.f);
				return m;
			}

			glm::mat4 m = glm::translate(glm::mat4(1.f), position);
			m *= glm::mat4_cast(glm::quat(glm::radians(rotation)));
			return glm::scale(m, scale);
		}
	};
}