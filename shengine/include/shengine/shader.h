#pragma once
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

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

		// does nothing if this shader is already the one in use
		void use() const;
		unsigned int id() const { return m_id; }

		// a uniform is found by name once
		int location(std::string_view name) const;

		// the shader must be in use before setting uniforms
		void setInt(int location, int value) const { glUniform1i(location, value); }
		void setFloat(int location, float value) const { glUniform1f(location, value); }
		void setFloats(int location, const float* values, int count) const { glUniform1fv(location, count, values); }
		void setVec2(int location, const glm::vec2& value) const { glUniform2fv(location, 1, glm::value_ptr(value)); }
		void setVec3(int location, const glm::vec3& value) const { glUniform3fv(location, 1, glm::value_ptr(value)); }
		void setVec4(int location, const glm::vec4& value) const { glUniform4fv(location, 1, glm::value_ptr(value)); }
		void setMat3(int location, const glm::mat3& value) const { glUniformMatrix3fv(location, 1, GL_FALSE, glm::value_ptr(value)); }
		void setMat4(int location, const glm::mat4& value) const { glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(value)); }

		// set same by name which looks the uniform up every time
		void setInt(std::string_view name, int value) const { setInt(location(name), value); }
		void setFloat(std::string_view name, float value) const { setFloat(location(name), value); }
		void setVec2(std::string_view name, const glm::vec2& value) const { setVec2(location(name), value); }
		void setVec3(std::string_view name, const glm::vec3& value) const { setVec3(location(name), value); }
		void setVec4(std::string_view name, const glm::vec4& value) const { setVec4(location(name), value); }
		void setMat3(std::string_view name, const glm::mat3& value) const { setMat3(location(name), value); }
		void setMat4(std::string_view name, const glm::mat4& value) const { setMat4(location(name), value); }

	private:
		// lets the cache be search with a string view 
		struct NameHash
		{
			using is_transparent = void;
			std::size_t operator()(std::string_view s) const { return std::hash<std::string_view>{}(s); }
		};

		unsigned int m_id = 0;
		mutable std::unordered_map<std::string, int, NameHash, std::equal_to<>> m_locations;
	};
}