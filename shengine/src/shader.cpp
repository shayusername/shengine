#include "../include/engine/shader.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <glm/gtc/type_ptr.hpp>

namespace
{
	std::string readFile(const std::string& path)
	{
		std::ifstream file(path);
		if (!file) throw std::runtime_error("failed to open shader file '" + path + "'");
		std::stringstream ss;
		ss << file.rdbuf();
		return ss.str();
	}

	unsigned int compile(GLenum type, const std::string& source)
	{
		unsigned int shader = glCreateShader(type);
		const char* src = source.c_str();
		glShaderSource(shader, 1, &src, nullptr);
		glCompileShader(shader);

		int success;
		glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
		if (!success)
		{
			char log[1024];
			glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
			glDeleteShader(shader);
			throw std::runtime_error(std::string("shader compilation failed:\n") + log);
		}
		return shader;
	}
}

namespace sh
{
	Shader::Shader(const std::string& vertexSource, const std::string& fragmentSource)
	{
		unsigned int vertex = compile(GL_VERTEX_SHADER, vertexSource);
		unsigned int fragment;
		try { fragment = compile(GL_FRAGMENT_SHADER, fragmentSource); }
		catch (...) { glDeleteShader(vertex); throw; }

		m_id = glCreateProgram();
		glAttachShader(m_id, vertex);
		glAttachShader(m_id, fragment);
		glLinkProgram(m_id);

		glDeleteShader(vertex);
		glDeleteShader(fragment);

		int success;
		glGetProgramiv(m_id, GL_LINK_STATUS, &success);
		if (!success)
		{
			char log[1024];
			glGetProgramInfoLog(m_id, sizeof(log), nullptr, log);
			glDeleteProgram(m_id);
			throw std::runtime_error(std::string("shader linking failed:\n") + log);
		}
	}

	Shader Shader::fromFiles(const std::string& vertexPath, const std::string& fragmentPath)
	{
		return Shader(readFile(vertexPath), readFile(fragmentPath));
	}

	Shader::~Shader() { glDeleteProgram(m_id); }

	Shader::Shader(Shader&& o) noexcept
		: m_id(std::exchange(o.m_id, 0)), m_locations(std::move(o.m_locations)) {
	}

	Shader& Shader::operator=(Shader&& o) noexcept
	{
		if (this != &o)
		{
			glDeleteProgram(m_id);
			m_id = std::exchange(o.m_id, 0);
			m_locations = std::move(o.m_locations);
		}
		return *this;
	}

	void Shader::use() const { glUseProgram(m_id); }

	int Shader::location(const std::string& name) const
	{
		auto it = m_locations.find(name);
		if (it != m_locations.end()) return it->second;
		int loc = glGetUniformLocation(m_id, name.c_str());
		m_locations.emplace(name, loc);
		return loc;
	}

	void Shader::setInt(const std::string& n, int v) const { glUniform1i(location(n), v); }
	void Shader::setFloat(const std::string& n, float v) const { glUniform1f(location(n), v); }
	void Shader::setVec3(const std::string& n, const glm::vec3& v) const { glUniform3fv(location(n), 1, glm::value_ptr(v)); }
	void Shader::setVec4(const std::string& n, const glm::vec4& v) const { glUniform4fv(location(n), 1, glm::value_ptr(v)); }
	void Shader::setMat3(const std::string& n, const glm::mat3& v) const { glUniformMatrix3fv(location(n), 1, GL_FALSE, glm::value_ptr(v)); }
	void Shader::setMat4(const std::string& n, const glm::mat4& v) const { glUniformMatrix4fv(location(n), 1, GL_FALSE, glm::value_ptr(v)); }
}