#include "shengine/camera.h"

namespace sh
{
	Camera::Camera(glm::vec3 pos, glm::vec3 u, float s, float y, float p) : front(glm::vec3(0.f, 0.f, -1.f)), sensitivity(kDefaultSensitivity), zoom(kDefaultZoom)
	{
		position = pos;
		worldUp = u;
		speed = s;
		yaw = y;
		pitch = p;
		updateCamera();
	}

	Camera::Camera(float posX, float posY, float posZ, float upX, float upY, float upZ, float s, float y, float p) : front(glm::vec3(0.f, 0.f, -1.f)), sensitivity(kDefaultSensitivity), zoom(kDefaultZoom)
	{
		position = glm::vec3(posX, posY, posZ);
		worldUp = glm::vec3(upX, upY, upZ);
		speed = s;
		yaw = y;
		pitch = p;
		updateCamera();
	}

	void Camera::setRotation(float yawDegrees, float pitchDegrees)
	{
		yaw = yawDegrees;
		pitch = glm::clamp(pitchDegrees, -89.f, 89.f);
		updateCamera();
	}

	void Camera::processKeyboard(Movement direction, float deltaTime)
	{
		// camera input
		float velocity = speed * deltaTime;
		if (direction == Movement::Forward) position += front * velocity;
		if (direction == Movement::Backward) position -= front * velocity;
		if (direction == Movement::Left) position -= right * velocity;
		if (direction == Movement::Right) position += right * velocity;
	}

	void Camera::processInput(const Input& input, float deltaTime)
	{
		const glm::vec3 move = input.moveAxis();
		const float velocity = speed * deltaTime;
		position += front * (move.y * velocity);
		position += right * (move.x * velocity);
		position += up * (move.z * velocity);

		const glm::vec2 look = input.mouseDelta();
		processMouseMovement(look.x, look.y);
		processMouseScroll(input.scrollDelta());
	}

	void Camera::processMouseMovement(double xoffset, double yoffset, bool constrainPitch)
	{
		// apply sensitivity
		xoffset *= sensitivity;
		yoffset *= sensitivity;

		// add offset to pitch and yaw
		yaw += static_cast<float>(xoffset);
		pitch += static_cast<float>(yoffset);

		// add constraints 
		if (constrainPitch)
		{
			if (pitch > 89.f) pitch = 89.f;
			if (pitch < -89.f) pitch = -89.f;
		}

		updateCamera();
	}

	void Camera::processMouseScroll(double yoffset)
	{
		// create scrolling zoom
		zoom -= (float)yoffset;
		if (zoom < 1.f) zoom = 1.f;
		if (zoom > 90.f) zoom = 90.f;
	}

	void Camera::processLook(const Input& input)
	{
		const glm::vec2 look = input.mouseDelta();
		processMouseMovement(look.x, look.y);
		processMouseScroll(input.scrollDelta());
	}

	void Camera::updateCamera()
	{
		// calculate new front vector
		glm::vec3 f;
		f.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
		f.y = sin(glm::radians(pitch));
		f.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
		front = glm::normalize(f);

		// calculate new up and right vectors
		right = glm::normalize(glm::cross(front, worldUp));
		up = glm::normalize(glm::cross(right, front));
	}
}