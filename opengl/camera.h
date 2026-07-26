#pragma once
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

class camera
{
public:
	camera(const unsigned int w, const unsigned int h);

	void mouseCallback(GLFWwindow* window, double xpos, double ypos);
	void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);

	// getters
	glm::vec3 getPos() { return pos; }
	glm::vec3 getFront() { return front; }
	glm::vec3 getUp() { return up; }
	float getFOV() { return fov; }

private:
	// create camera
	glm::vec3 pos = glm::vec3(0.f, 0.f, 3.f);
	glm::vec3 front = glm::vec3(0.f, 0.f, -1.f);
	glm::vec3 up = glm::vec3(0.f, 1.f, 0.f);

	// mouse movement
	bool firstMouse = true;
	float pitch, lastX, lastY;
	float yaw = -90.f;
	float fov = 45.f;
};

