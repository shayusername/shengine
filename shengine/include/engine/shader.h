#pragma once
#include <string>
#include <unordered_map>
#include <glad/glad.h>
#include <glm/glm.hpp>

namespace sh
{
	class Shader
	{
	public:
		Shader(const std::string& vertexSource, const std::string& fragmentSource);
		static Shader fromFiles(const std::string& vertexPath, const std::string& fragmentPath);
		static Shader fromName(const std::string& name, const std::string& folder = "", const std::string& defines = "");
		~Shader();
		Shader(const Shader&) = delete;
		Shader& operator=(const Shader&) = delete;
		Shader(Shader&& other) noexcept;
		Shader& operator=(Shader&& other) noexcept;

		void use() const;
		unsigned int id() const { return m_id; }

		// the shader must be in use (call use() first) before setting uniforms
		void setInt(const std::string& name, int value) const;
		void setFloat(const std::string& name, float value) const;
		void setVec3(const std::string& name, const glm::vec3& value) const;
		void setVec4(const std::string& name, const glm::vec4& value) const;
		void setMat3(const std::string& name, const glm::mat3& value) const;
		void setMat4(const std::string& name, const glm::mat4& value) const;

	private:
		int location(const std::string& name) const;

		unsigned int m_id = 0;
		mutable std::unordered_map<std::string, int> m_locations;
	};
}