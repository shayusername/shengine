#pragma once
#include <memory>
#include <glm/glm.hpp>

#include "texture.h"
#include "transform.h"
#include "material.h"

namespace sh
{
	struct Cube
	{
		Transform transform;
		Material material;
		std::shared_ptr<Texture> texture;
	};
}