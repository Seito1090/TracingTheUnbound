#include "input.h"
#include "utils.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>

static double lastX = 0.0;
static double lastY = 0.0;
static bool firstMouse = true;
static bool fastMovement = false;

static bool keyPressed(GLFWwindow *window, int key)
{
	if (key < 0 || key > GLFW_KEY_LAST) return false;

	static bool previousState[GLFW_KEY_LAST + 1] = {false};
	const bool isDown = glfwGetKey(window, key) == GLFW_PRESS;
	const bool justPressed = isDown && !previousState[key];
	previousState[key] = isDown;
	return justPressed;
}

static bool gravityOn = true;
static float fallSpeed = 0.0f;
static float lastYaw = 90.0f;
static const float eyeHeight = 1.0f;

static glm::vec3 rotateAround(const glm::vec3 &v, float angle, const glm::vec3 &axis) {
	return glm::mat3(glm::rotate(glm::mat4(1.0f), angle, axis)) * v;
}

// The planet with the closest surface, if it is within one radius
static const Planet *nearestPlanet() {
	const Planet *best = nullptr;
	float bestDistance = 0.0f;
	for (const Planet &p : planets) {
		const float distanceFromSurface = glm::length(cameraPosition - p.center) - p.radius;
		if (distanceFromSurface < p.radius &&
			(!best || distanceFromSurface < bestDistance)) {
			best = &p;
			bestDistance = distanceFromSurface;
		}
	}
	return best;
}

// Turn "up" smoothly toward the target, carrying the heading with it
static void alignUp(const glm::vec3 &target, float deltaTime) {
	const float angle = std::acos(glm::clamp(glm::dot(cameraUp, target), -1.0f, 1.0f));
	if (angle > 0.0001f) {
		glm::vec3 axis = glm::cross(cameraUp, target);
		if (glm::length(axis) < 0.0001f) axis = glm::cross(cameraUp, heading);
		axis = glm::normalize(axis);
		float step = std::min(angle, 3.0f * deltaTime);
		cameraUp = glm::normalize(rotateAround(cameraUp, step, axis));
		heading = rotateAround(heading, step, axis);
	}
	heading = glm::normalize(heading - cameraUp * glm::dot(heading, cameraUp));
}

// Process keyboard inputs
void input_process(GLFWwindow *window, float deltaTime, GLuint depthFBO)
{
	// Management 
	if (keyPressed(window, GLFW_KEY_ESCAPE))
	{
		if (menuOpen) {
			menuOpen = false;
			glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
			firstMouse = true;
		} else {
			glfwSetWindowShouldClose(window, GL_TRUE);
		}
	}

	// Menu toggle 
	if (keyPressed(window, GLFW_KEY_B))
	{
		menuOpen = !menuOpen;
		glfwSetInputMode(window, GLFW_CURSOR, menuOpen ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
		if (menuOpen) firstMouse = true;
	}
	
	if (keyPressed(window, GLFW_KEY_M)) rayTracing = !rayTracing;

	// Sprint and WASD movement
	if (keyPressed(window, GLFW_KEY_LEFT_SHIFT))
	{
		if (!fastMovement) {
			cameraSpeedMult *= 1.5f;
		} else {
			cameraSpeedMult /= 1.5f;
		}
		fastMovement = !fastMovement;
	}
	// Avoid huge jumps after loading or a stall
	const float dt = std::min(deltaTime, 0.05f);
	if (keyPressed(window, GLFW_KEY_G)) {
		gravityOn = !gravityOn;
		fallSpeed = 0.0f;
	}
	const Planet *planet = gravityOn ? nearestPlanet() : nullptr;
	if (planet) alignUp(glm::normalize(cameraPosition - planet->center), dt);

	const float movementSpeed = cameraSpeedMult * dt;
	const glm::vec3 forward = heading;
	const glm::vec3 right = glm::normalize(glm::cross(cameraUp, forward));
	if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
		cameraPosition += movementSpeed * forward;
	if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
		cameraPosition -= movementSpeed * forward;
	if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
		cameraPosition -= movementSpeed * right;
	if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
		cameraPosition += movementSpeed * right;

	const bool jumpKey = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
	if (planet) {
		const float height = glm::length(cameraPosition - planet->center) - planet->radius;
		if (jumpKey && height <= eyeHeight + 0.05f) fallSpeed = -5.0f;
		fallSpeed += 9.8f * dt;
		cameraPosition -= cameraUp * fallSpeed * dt;
	} else {
		fallSpeed = 0.0f;
		if (jumpKey) cameraPosition += movementSpeed * cameraUp;
		if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
			cameraPosition -= movementSpeed * cameraUp;
	}

	// Planets are solid, with or without gravity
	for (const Planet &p : planets) {
		const glm::vec3 offset = cameraPosition - p.center;
		const float distance = glm::length(offset);
		if (distance < p.radius + eyeHeight) {
			cameraPosition = p.center + offset / distance * (p.radius + eyeHeight);
			fallSpeed = std::min(fallSpeed, 0.0f);
		}
	}

	// Camera rotation with the arrow keys as in the template
	const float rotationSpeed = 90.0f * deltaTime;
	if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
	{
		pitch += rotationSpeed;
		if (pitch > 89.0f)
			pitch = 89.0f;
		if (pitch < -89.0f)
			pitch = -89.0f;
	}
	if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
	{
		pitch -= rotationSpeed;
		if (pitch > 89.0f)
			pitch = 89.0f;
		if (pitch < -89.0f)
			pitch = -89.0f;
	}
	if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
		yaw -= rotationSpeed;
	if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
		yaw += rotationSpeed;

	// Apply the yaw change (mouse or arrows) to the heading
	heading = rotateAround(heading, glm::radians(lastYaw - yaw), cameraUp);
	lastYaw = yaw;

	// Character animation
	if (keyPressed(window, GLFW_KEY_K)) showSkeleton = !showSkeleton;
	if (keyPressed(window, GLFW_KEY_N)) playAnimation = !playAnimation;
	if (keyPressed(window, GLFW_KEY_RIGHT_BRACKET)) playbackSpeed = std::min(playbackSpeed + 0.5f, 10.0f);
	if (keyPressed(window, GLFW_KEY_LEFT_BRACKET)) playbackSpeed = std::max(playbackSpeed - 0.5f, 0.5f);

	// Depth screenshot
	if (keyPressed(window, GLFW_KEY_P)){
		saveDepthTexture(depthFBO, depthFilename);
		std::cout << "Depth texture saved to " << depthFilename << std::endl;
	}
	// Reset
	if (keyPressed(window, GLFW_KEY_R))
	{
		cameraPosition = glm::vec3(0.0f, 0.0f, -4.0f);
		pitch = 0.0f;
		yaw = lastYaw = 90.0f;
		cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);
		heading = glm::vec3(0.0f, 0.0f, 1.0f);
		fallSpeed = 0.0f;
		zNear = 0.1f;
		zFar = 1000.0f;
		std::cout << "Reset." << std::endl;
	}
}

// Mouse to camera movement 
void mouse_callback(GLFWwindow*, double xpos, double ypos)
{
	// Ignore camera movement when menu open
	if (menuOpen) return;

	// Avoid sudden jumps when mouse first enters the window area
	if (firstMouse) {
		lastX = xpos;
		lastY = ypos;
		firstMouse = false;
	}

	const double xoffset = (xpos - lastX) * sensitivity;
	const double yoffset = (lastY - ypos) * sensitivity;
	lastX = xpos;
	lastY = ypos;

	yaw += static_cast<float>(xoffset);
	pitch += static_cast<float>(yoffset);
	pitch = std::clamp(pitch, -89.0f, 89.0f);
}

// Zoom ish behaviour
void scroll_callback(GLFWwindow*, double, double yoffset)
{
	FoV = std::clamp(FoV - static_cast<float>(yoffset), 5.0f, 100.0f);
}
