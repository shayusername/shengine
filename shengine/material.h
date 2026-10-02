#pragma once
#include <glm/glm.hpp>
#include <utility>
#include <memory>

#include "texture.h"

namespace sh
{
	struct Material
	{
		glm::vec3 ambient{ 1.f };
		glm::vec3 diffuse{ 1.f };
		glm::vec3 specular{ 0.5f };
		float shininess{ 32.f };

		std::shared_ptr<Texture> diffuseMap;
		std::shared_ptr<Texture> specularMap;

		static Material fromColour(const glm::vec3& colour, const glm::vec3& specular = glm::vec3(0.5f), float shininess = 32.f)
		{
			return { colour, colour, specular, shininess };
		}

		static Material fromMaps(std::shared_ptr<Texture> diffuseMap, std::shared_ptr<Texture> specularMap = nullptr, float shininess = 32.f)
		{
			Material m;
			m.specular = specularMap ? glm::vec3(1.f) : glm::vec3(0.5f);
			m.shininess = shininess;
			m.diffuseMap = std::move(diffuseMap);
			m.specularMap = std::move(specularMap);
			return m;
		}
	};
}