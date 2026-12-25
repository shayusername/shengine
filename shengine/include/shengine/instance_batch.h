#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>

#include "material.h"
#include "mesh.h"
#include "transform.h"

namespace sh
{
	class InstanceBatch
	{
	public:
		// what the GPU reads for each copy
		struct Instance
		{
			glm::mat4 model{ 1.f };
			glm::vec3 ambient{ 1.f };
			glm::vec3 diffuse{ 1.f };
			float opacity = 1.f; // only seen when the batch's material is transparent
		};

		// the GPU reads vertex arrays as raw bytes, so the layout must be exactly 23 tightly packed floats
		static_assert(sizeof(Instance) == 23 * sizeof(float), "Instance must have no padding");

		explicit InstanceBatch(std::shared_ptr<const Mesh> mesh = nullptr, Material material = {});
		~InstanceBatch();

		// copying copies the instances and makes its own GPU buffers when drawn
		InstanceBatch(const InstanceBatch& other);
		InstanceBatch& operator=(const InstanceBatch& other);
		InstanceBatch(InstanceBatch&& other) noexcept;
		InstanceBatch& operator=(InstanceBatch&& other) noexcept;

		void setMesh(std::shared_ptr<const Mesh> mesh);
		const Mesh* mesh() const { return m_mesh.get(); }

		// adding and removing
		void reserve(std::size_t count) { m_instances.reserve(count); }
		void clear();
		std::size_t add(const Transform& transform, const glm::vec3& ambient, const glm::vec3& diffuse);
		std::size_t add(const Transform& transform, const glm::vec3& colour) { return add(transform, colour, colour); }

		// change a copy in place
		void set(std::size_t index, const Transform& transform, const glm::vec3& ambient, const glm::vec3 diffuse);
		void setTransform(std::size_t index, const Transform& transform);
		void setColour(std::size_t index, const glm::vec3& ambient, const glm::vec3& diffuse);
		void setOpacity(std::size_t index, float opacity);

		// reorders the copies farthest first, so indices returned by add() no longer match
		void sortBackToFront(const glm::mat4& view);

		// the average position of the copies
		glm::vec3 centre() const;

		std::size_t size() const { return m_instances.size(); }
		bool empty() const{ return m_instances.empty(); }
		std::vector<Instance>& instances() { m_dirty = true; return m_instances; }

		// uploads anything that changed and draws all copies
		void draw() const;

		Material m_material;

	private:
		void createBuffers() const;
		void upload() const;
		void release();

		std::shared_ptr<const Mesh> m_mesh;
		std::vector<Instance> m_instances;

		// mutable so a const batch can still upload when its drawn
		mutable unsigned int m_vao = 0;
		mutable unsigned int m_instanceVbo = 0;
		mutable bool m_dirty = true;
	};
}