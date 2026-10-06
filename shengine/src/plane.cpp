#include "../include/engine/plane.h"

namespace sh
{
	Plane::Plane(const PlaneSettings& settings, Transform t, Material m) : GameObject(nullptr, Bounds{}, ColliderShape::Heightfield, std::move(t), std::move(m)), m_settings(settings)
	{
		if (settings.width <= 0.f || settings.depth <= 0.f) throw std::invalid_argument("the plane width and depth must be positive");
		if (settings.cellsX < 1 || settings.cellsZ < 1) throw std::invalid_argument("the plane needs at least 1 cell in each direction");

		m_heights.assign(static_cast<size_t>(settings.cellsX + 1) * (settings.cellsZ + 1), 0.f);
		rebuild();
	}

	void Plane::rebuild()
	{
		MeshData data = primitives::makePlane(m_settings.width, m_settings.depth, m_settings.cellsX, m_settings.cellsZ, m_heights, m_settings.uvRepeat);

		const auto [lowest, highest] = std::minmax_element(m_heights.begin(), m_heights.end());
		const Bounds bounds{ glm::vec3(-m_settings.width * 0.5f, *lowest, -m_settings.depth * 0.5f), glm::vec3(m_settings.width * 0.5f, *highest, m_settings.depth * 0.5f) };

		setGeometry(std::make_shared<Mesh>(std::move(data.vertices), std::move(data.indices)), bounds);
	}

	void Plane::generate(const std::function<float(float, float)>& height)
	{
		const int vx = m_settings.cellsX + 1;
		const float dx = m_settings.width / m_settings.cellsX;
		const float dz = m_settings.depth / m_settings.cellsZ;

		for (int z = 0; z <= m_settings.cellsZ; ++z)
			for (int x = 0; x <= m_settings.cellsX; ++x) 
				m_heights[static_cast<size_t>(z) * vx + x] = height(-m_settings.width * 0.5f + x * dx, -m_settings.depth * 0.5f + z * dz);

		rebuild();
	}

	void Plane::loadHeights(const std::string& imagePath, float heightScale)
	{
		stbi_set_flip_vertically_on_load(false);

		int w = 0, h = 0, channels = 0;
		std::unique_ptr<unsigned char, decltype(&stbi_image_free)> pixels(stbi_load(imagePath.c_str(), &w, &h, &channels, 1), stbi_image_free);	// 1 = convert to greyscale
		if (!pixels) throw std::runtime_error("failed to load heightmap '" + imagePath + "': " + stbi_failure_reason());

		auto brightness = [&](int px, int py)
			{
				px = std::clamp(px, 0, w - 1);
				py = std::clamp(py, 0, h - 1);
				return pixels.get()[static_cast<size_t>(py) * w + px] / 255.f;
			};

		const int vx = m_settings.cellsX + 1;
		for (int z = 0; z <= m_settings.cellsZ; ++z)
		{
			for (int x = 0; x <= m_settings.cellsX; ++x)
			{
				// where this grid point falls in the image, then blend the four nearest pixels
				const float fx = static_cast<float>(x) / m_settings.cellsX * (w - 1);
				const float fz = static_cast<float>(z) / m_settings.cellsZ * (h - 1);
				const int x0 = static_cast<int>(fx);
				const int z0 = static_cast<int>(fz);
				const float tx = fx - x0;
				const float tz = fz - z0;

				const float top = glm::mix(brightness(x0, z0), brightness(x0 + 1, z0), tx);
				const float bottom = glm::mix(brightness(x0, z0 + 1), brightness(x0 + 1, z0 + 1), tx);
				m_heights[static_cast<size_t>(z) * vx + x] = glm::mix(top, bottom, tz) * heightScale;
			}
		}
		rebuild();
	}

	void Plane::setHeights(std::vector<float> heights)
	{
		const size_t expected = static_cast<size_t>(m_settings.cellsX + 1) * (m_settings.cellsZ + 1);
		if (heights.size() != expected) throw std::invalid_argument("expected " + std::to_string(expected) + " values but got " + std::to_string(heights.size()));
		m_heights = std::move(heights);
		rebuild();
	}

	void Plane::flatten()
	{
		std::fill(m_heights.begin(), m_heights.end(), 0.f);
		rebuild();
	}

	std::optional<Plane::Cell> Plane::locate(float worldX, float worldZ) const
	{
		// world -> the plane's own units (position and scale only), then -> grid coordinates 0..cells
		const float lx = (worldX - transform.position.x) / transform.scale.x;
		const float lz = (worldZ - transform.position.z) / transform.scale.z;
		const float gx = (lx / m_settings.width + 0.5f) * m_settings.cellsX;
		const float gz = (lz / m_settings.depth + 0.5f) * m_settings.cellsZ;

		if (gx < 0.f || gz < 0.f || gx > m_settings.cellsX || gz > m_settings.cellsZ)
			return std::nullopt;

		Cell cell;
		cell.x0 = std::min(static_cast<int>(gx), m_settings.cellsX - 1);
		cell.z0 = std::min(static_cast<int>(gz), m_settings.cellsZ - 1);
		cell.tx = gx - cell.x0;
		cell.tz = gz - cell.z0;
		return cell;
	}

	std::optional<float> Plane::heightAt(float worldX, float worldZ) const
	{
		const std::optional<Cell> cell = locate(worldX, worldZ);
		if (!cell) return std::nullopt;

		const int vx = m_settings.cellsX + 1;
		auto at = [&](int dx, int dz) { return m_heights[static_cast<size_t>(cell->z0 + dz) * vx + cell->x0 + dx]; };
		const float h00 = at(0, 0), h10 = at(1, 0), h01 = at(0, 1), h11 = at(1, 1);
		const float h = (cell->tz >= cell->tx) ? h00 + (cell->tz - cell->tx) * (h01 - h00) + cell->tx * (h11 - h00)
			: h00 + cell->tz * (h11 - h00) + (cell->tx - cell->tz) * (h10 - h00);

		return transform.position.y + transform.scale.y * h;
	}

	std::optional<glm::vec3> Plane::normalAt(float worldX, float worldZ) const
	{
		const std::optional<Cell> cell = locate(worldX, worldZ);
		if (!cell) return std::nullopt;

		const int vx = m_settings.cellsX + 1;
		auto at = [&](int dx, int dz) { return m_heights[static_cast<size_t>(cell->z0 + dz) * vx + cell->x0 + dx]; };

		// the cell's four corners in world-sized units, relative to its first corner
		const float dx = m_settings.width / m_settings.cellsX * std::abs(transform.scale.x);
		const float dz = m_settings.depth / m_settings.cellsZ * std::abs(transform.scale.z);
		const float s = transform.scale.y;
		const glm::vec3 p00(0.f, s * at(0, 0), 0.f), p10(dx, s * at(1, 0), 0.f);
		const glm::vec3 p01(0.f, s * at(0, 1), dz), p11(dx, s * at(1, 1), dz);

		// the same triangle split as the mesh and as heightAt
		glm::vec3 n = (cell->tz >= cell->tx) ? glm::cross(p01 - p00, p11 - p00) : glm::cross(p11 - p00, p10 - p00);
		if (n.y < 0.f) n = -n;
		return glm::normalize(n);
	}

	bool Plane::sampleSurface(float worldX, float worldZ, SurfaceSample& out) const
	{
		const std::optional<float> height = heightAt(worldX, worldZ);
		if (!height) return false;

		out.height = *height;
		out.normal = *normalAt(worldX, worldZ);	// the point is on the plane, so this has a value
		return true;
	}
}