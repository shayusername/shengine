#ifndef SHADER_H
#define SHADER_H

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

class shader
{
public:
	// constructor reads and builds the shader
	shader(const char* vertexPath, const char* fragmentPath);

	// use/active the shader
	void use() { glUseProgram(id); }

	// utility uniform functions
	void setBool(const std::string& name, bool val) const { glUniform1i(glGetUniformLocation(id, name.c_str()), (int)val); }
	void setInt(const std::string& name, int val) const { glUniform1i(glGetUniformLocation(id, name.c_str()), val); }
	void setFloat(const std::string& name, float val) const { glUniform1f(glGetUniformLocation(id, name.c_str()), val); }
	void setMat4(const std::string& name, glm::mat4 &mat) const { glUniformMatrix4fv(glGetUniformLocation(id, name.c_str()), 1, GL_FALSE, &mat[0][0]); }

	// get shader id
	unsigned int getID() const { return id; }

private:
	// the program id
	unsigned int id;
};

#endif