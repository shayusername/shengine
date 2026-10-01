#pragma once
#include <memory>
#include <glm/glm.hpp>

#include "texture.h"
#include "transform.h"

namespace sh
{
	struct Cube
	{
		Transform transform;
		glm::vec4 colour{ 1.f };
		std::shared_ptr<Texture> texture;
		float shininess{ 32.f };
	};
}