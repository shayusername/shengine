#pragma once
#include <memory>
#include <vector>
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <glm/gtc/constants.hpp>

#include "mesh.h"

namespace sh
{
	// raw geometry
	struct MeshData
	{
		std::vector<Vertex> vertices;
		std::vector<unsigned int> indices;
	};

	namespace primitives
	{
		// appends one quad
		void appendQuad(MeshData& data, const glm::vec3& origin, const glm::vec3& u, const glm::vec3& v);

		MeshData makeTri(const glm::vec3& a = glm::vec3(-0.5f, -0.5f, 0.f), const glm::vec3& b = glm::vec3(0.5f, -0.5f, 0.f), const glm::vec3& c = glm::vec3(0.f, 0.5f, 0.f));
		MeshData makeQuad();
		MeshData makeCube();
		MeshData makeSphere(int segments = 32, int rings = 16, float radius = 0.5f);
		MeshData makePlane(float width, float depth, int cellsX, int cellsZ, const std::vector<float>& heights = {}, float uvRepeat = 1.f);

		// built once and reused for everything that uses them
		std::shared_ptr<const Mesh> tri();
		std::shared_ptr<const Mesh> quad();
		std::shared_ptr<const Mesh> cube();
		std::shared_ptr<const Mesh> sphere();
	}
}