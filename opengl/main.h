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
	// delta time
	float deltaTime = 0.f;
	float lastFrame = 0.f;
};