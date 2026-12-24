#pragma once
#include <glm/glm.hpp>

namespace sh
{
	// how Renderer::drawOutline draws a border
	struct Outline
	{
		glm::vec3 colour{ 1.f, 0.6f, 0.1f };
		float width = 4.f;	// pixels, the same at any distance
		bool onTop = true;	// true shows through walls, false is hidden by whatever is in front
	};
}
