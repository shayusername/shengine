#pragma once

#include <glad/glad.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "input.h"

namespace sh 
{
	enum Movement 
	{
		Forward,
		Backward,
		Left,
		Right,
	};

	class Camera
	{
	public:
		// what a camera starts with
		static constexpr float kDefaultYaw = -90.f;
		static constexpr float kDefaultPitch = 0.f;
		static constexpr float kDefaultSpeed = 12.f;
		static constexpr float kDefaultSensitivity = 0.1f;
		static constexpr float kDefaultZoom = 45.f;

		Camera(glm::vec3 pos = glm::vec3(0.f, 0.f, 0.f), glm::vec3 u = glm::vec3(0.f, 1.f, 0.f), float s = kDefaultSpeed, float y = kDefaultYaw, float p = kDefaultPitch);
		Camera(float posX, float posY, float posZ, float upX, float upY, float upZ, float s, float y, float p);

		void processKeyboard(Movement direction, float deltaTime);
		void processInput(const Input& input, float deltaTime);
		void processMouseMovement(double xoffset, double yoffset, bool constrainPitch = true);	// false lets the camera look past straight up or down and flip over
		void processMouseScroll(double yoffset);
		void processLook(const Input& input);

		// setters
		void setPos(const glm::vec3& p) { position = p; }
		void setRotation(float yawDegrees, float pitchDegrees);

		// getters
		glm::mat4 getViewMatrix() const { return glm::lookAt(position, position + front, up); }
		glm::vec3 getPos() const { return position; }
		glm::vec3 getRight() const { return right; }
		glm::vec3 getFront() const { return front; }
		glm::vec3 getUp() const { return up; }
		float getZoom() const { return zoom; }
		float getYaw() const { return yaw; }
		float getPitch() const { return pitch; }

	private:
		void updateCamera();

		// create camera attributes
		glm::vec3 position, front, up, right, worldUp;
		float yaw, pitch, speed, sensitivity, zoom;
	};
}