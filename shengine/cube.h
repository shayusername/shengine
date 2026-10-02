#pragma once
#include <memory>
#include <glm/glm.hpp>

#include "transform.h"
#include "material.h"

namespace sh
{
	struct Cube
	{
		Transform transform;
		Material material;
	};
}