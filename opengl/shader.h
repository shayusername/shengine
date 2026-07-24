#ifndef SHADER_H
#define SHADER_H

#include <glad/glad.h>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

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

	// get shader id
	unsigned int getID() const { return id; }

private:
	// the program id
	unsigned int id;
};

#endif