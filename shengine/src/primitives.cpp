#include "../include/engine/primitives.h"

namespace
{
	// returns the live shared mesh in slot or builds one and remembers it
	template <typename Build>
	std::shared_ptr<const sh::Mesh> shared(std::weak_ptr<const sh::Mesh>& slot, Build build)
	{
		if (std::shared_ptr<const sh::Mesh> existing = slot.lock()) return existing;

		sh::MeshData data = build();
		std::shared_ptr<const sh::Mesh> mesh = std::make_shared<sh::Mesh>(std::move(data.vertices), std::move(data.indices));
		slot = mesh;
		return mesh;
	}
}

namespace sh::primitives
{
	void appendQuad(MeshData& data, const glm::vec3& origin, const glm::vec3& u, const glm::vec3& v)
	{
		const glm::vec3 normal = glm::normalize(glm::cross(u, v));
		const unsigned int base = static_cast<unsigned int>(data.vertices.size());

		data.vertices.push_back({ origin, normal, {0.f, 0.f} });
		data.vertices.push_back({ origin + u, normal, {1.f, 0.f} });
		data.vertices.push_back({ origin + u + v, normal, {1.f, 1.f} });
		data.vertices.push_back({ origin + v, normal, {0.f, 1.f} });

		data.indices.insert(data.indices.end(), { base, base + 1, base + 2, base, base + 2, base + 3 });
	}

	MeshData makeTri(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c)
	{
		const glm::vec3 n = glm::cross(b - a, c - a);
		if (glm::length(n) < 1e-8f) throw std::invalid_argument("the three triangle corners lie on a line");
		const glm::vec3 normal = glm::normalize(n);

		MeshData data;
		data.vertices = { { a, normal, {0.f, 0.f} }, { b, normal, {1.f, 0.f} }, { c, normal, {0.5f, 1.f} } };
		data.indices = { 0, 1, 2 };
		return data;
	}

	MeshData makeQuad()
	{
		MeshData data;
		appendQuad(data, glm::vec3(-0.5f, -0.5f, 0.f), glm::vec3(1.f, 0.f, 0.f), glm::vec3(0.f, 1.f, 0.f));
		return data;
	}

	MeshData makeCube()
	{
		const glm::vec3 X(1.f, 0.f, 0.f), Y(0.f, 1.f, 0.f), Z(0.f, 0.f, 1.f);
		const glm::vec3 faces[6][2] = { {  X, Y }, { -X, Y }, { -Z, Y }, {  Z, Y }, {  X, -Z }, { X, Z }, };

		MeshData data;
		data.vertices.reserve(24);
		data.indices.reserve(36);

		for (const auto& face : faces)
		{
			const glm::vec3 normal = glm::cross(face[0], face[1]);
			appendQuad(data, 0.5f * (normal - face[0] - face[1]), face[0], face[1]);
		}
		return data;
	}

	MeshData makeSphere(int segments, int rings, float radius)
	{
		if (segments < 3 || rings < 2) throw std::invalid_argument("the sphere needs at least 3 segments and 2 rings");

		const float pi = glm::pi<float>();
		MeshData data;
		data.vertices.reserve(static_cast<size_t>(segments + 1) * (rings + 1));

		// rings run from the top pole to the bottom pole
		for (int r = 0; r <= rings; r++)
		{
			const float theta = pi * r / rings;
			for (int s = 0; s <= segments; ++s)
			{
				const float phi = 2.f * pi * s / segments;
				const glm::vec3 normal(std::sin(theta) * std::cos(phi), std::cos(theta), std::sin(theta) * std::sin(phi));
				data.vertices.push_back({ normal * radius, normal, { 1.f - static_cast<float>(s) / segments, 1.f - static_cast<float>(r) / rings } });
			}
		}

		const int stride = segments + 1;
		for (int r = 0; r < rings; ++r)
		{
			for (int s = 0; s < segments; ++s)
			{
				const unsigned int a = r * stride + s;
				const unsigned int b = a + stride;
				const unsigned int c = b + 1;
				const unsigned int d = a + 1;

				// at the poles one of the two triangles has zero area; leave it out
				if (r != 0) data.indices.insert(data.indices.end(), { a, d, c });
				if (r != rings - 1) data.indices.insert(data.indices.end(), { a, c, b });
			}
		}
		return data;
	}

	MeshData makePlane(float width, float depth, int cellsX, int cellsZ, const std::vector<float>& heights, float uvRepeat)
	{
		if (cellsX < 1 || cellsZ < 1) throw std::invalid_argument("the grid needs at least 1 cell in each direction");

		const int vx = cellsX + 1;
		const int vz = cellsZ + 1;
		if (!heights.empty() && heights.size() != static_cast<size_t>(vx) * vz) throw std::invalid_argument("the grid heights must have (cellsX+1)*(cellsZ+1) values");

		const float dx = width / cellsX;
		const float dz = depth / cellsZ;

		auto height = [&](int x, int z) { return heights.empty() ? 0.f : heights[static_cast<size_t>(z) * vx + x]; };

		MeshData data;
		data.vertices.reserve(static_cast<size_t>(vx) * vz);

		for (int z = 0; z < vz; ++z)
		{
			for (int x = 0; x < vx; ++x)
			{
				// surface normal from the slope toward the neighbours (one-sided at the edges)
				const int xl = std::max(x - 1, 0), xr = std::min(x + 1, cellsX);
				const int zd = std::max(z - 1, 0), zu = std::min(z + 1, cellsZ);
				const float slopeX = (height(xr, z) - height(xl, z)) / ((xr - xl) * dx);
				const float slopeZ = (height(x, zu) - height(x, zd)) / ((zu - zd) * dz);

				Vertex vertex;
				vertex.position = glm::vec3(-width * 0.5f + x * dx, height(x, z), -depth * 0.5f + z * dz);
				vertex.normal = glm::normalize(glm::vec3(-slopeX, 1.f, -slopeZ));
				vertex.uv = glm::vec2(static_cast<float>(x) / cellsX, static_cast<float>(z) / cellsZ) * uvRepeat;
				data.vertices.push_back(vertex);
			}
		}

		data.indices.reserve(static_cast<size_t>(cellsX) * cellsZ * 6);
		for (int z = 0; z < cellsZ; ++z)
		{
			for (int x = 0; x < cellsX; ++x)
			{
				const unsigned int i00 = z * vx + x;
				const unsigned int i10 = i00 + 1;
				const unsigned int i01 = i00 + vx;
				const unsigned int i11 = i01 + 1;
				// counter-clockwise from above
				data.indices.insert(data.indices.end(), { i00, i01, i11, i00, i11, i10 });
			}
		}
		return data;
	}

	std::shared_ptr<const Mesh> tri()
	{
		static std::weak_ptr<const Mesh> slot;
		return shared(slot, [] { return makeTri(); });
	}

	std::shared_ptr<const Mesh> quad()
	{
		static std::weak_ptr<const Mesh> slot;
		return shared(slot, [] { return makeQuad(); });
	}

	std::shared_ptr<const Mesh> cube()
	{
		static std::weak_ptr<const Mesh> slot;
		return shared(slot, [] { return makeCube(); });
	}

	std::shared_ptr<const Mesh> sphere()
	{
		static std::weak_ptr<const Mesh> slot;
		return shared(slot, [] { return makeSphere(); });
	}
}