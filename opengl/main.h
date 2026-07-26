#pragma once
#include <iostream>

#include "shader.h"
#include "camera.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

class main
{
public:
	main();

	void processInput(GLFWwindow* window);


private:
	// create shader 
	shader m_shader;
	camera m_camera;

	// window dimensions
	const unsigned int WIDTH = 800;
	const unsigned int HEIGHT = 800;

	// delta time
	float deltaTime = 0.f;
	float lastFrame = 0.f;
}