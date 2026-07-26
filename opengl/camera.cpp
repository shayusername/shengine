#include "camera.h"

camera::camera(const unsigned int w, const unsigned int h)
{
	lastX = static_cast<float>(w) / 2.f;
	lastY = static_cast<float>(h) / 2.f;
	pitch = 0.f;
}

void camera::mouseCallback(GLFWwindow* window, double xpos, double ypos)
{
	// check if first movement to circumvent from jumping
	if (firstMouse)
	{
		lastX = xpos;
		lastY = ypos;
		firstMouse = false;
	}

	// calculate offset between last and current frames
	float xoffset = xpos - lastX;
	float yoffset = lastY - ypos;
	lastX = xpos;
	lastY = ypos;

	// apply sensitivity
	const float sensitivity = 0.1f;
	xoffset *= sensitivity;
	yoffset *= sensitivity;

	// add offset to pitch and yaw
	yaw += xoffset;
	pitch += yoffset;

	// add constraints 
	if (pitch > 89.f) pitch = 89.f;
	if (pitch < -89.f) pitch = -89.f;

	// calculate direction vector
	glm::vec3 direction;
	direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
	direction.y = sin(glm::radians(pitch));
	direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
	front = glm::normalize(direction);
}

void camera::scrollCallback(GLFWwindow* window, double xoffset, double yoffset)
{
	// create scrolling zoom
	fov -= (float)yoffset;
	if (fov < 1.f) fov = 1.f;
	if (fov > 90.f) fov = 90.f;
}