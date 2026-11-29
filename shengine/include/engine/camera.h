#pragma once

#include <glad/glad.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "input.h"

enum movement {
	FORWARD,
	BACKWARD,
	LEFT,
	RIGHT,
};

const float YAW = -90.f;
const float PITCH = 0.f;
const float SPEED = 5.f;
const float SENSITIVITY = 0.1f;
const float ZOOM = 45.f;

namespace sh 
{
	class Camera
	{
	public:
		Camera(glm::vec3 pos = glm::vec3(0.f, 0.f, 0.f), glm::vec3 u = glm::vec3(0.f, 1.f, 0.f), float s = SPEED, float y = YAW, float p = PITCH);
		Camera(float posX, float posY, float posZ, float upX, float upY, float upZ, float s, float y, float p);

		void processKeyboard(movement direction, float deltaTime);
		void processInput(const Input& input, float deltaTime);
		void processMouseMovement(double xoffset, double yoffset, GLboolean constrainPitch = true);
		void processMouseScroll(double yoffset);
		void processLook(const Input& input);

		// setters
		void setPos(const glm::vec3& p) { position = p; }

		// getters
		glm::mat4 getViewMatrix() const { return glm::lookAt(position, position + front, up); }
		glm::vec3 getPos() const { return position; }
		glm::vec3 getRight() const { return right; }
		glm::vec3 getFront() { return front; }
		glm::vec3 getUp() { return up; }
		float getZoom() const { return zoom; }

	private:
		void updateCamera();

		// create camera attributes
		glm::vec3 position, front, up, right, worldUp;
		float yaw, pitch, speed, sensitivity, zoom;
	};
}