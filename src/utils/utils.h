#pragma once

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include <vector>
#include <string>

// ====== Shared variables ======
// Main window
extern GLFWwindow *window;
extern bool menuOpen;

// Lighting and shadow map
extern const int shadowMapWidth;
extern const int shadowMapHeight;
extern const char depthFilename[];

// Character animation
extern bool showSkeleton;
extern bool playAnimation;
extern float playbackSpeed;

// Planets: add them in utils.cpp
struct Planet {
	glm::vec3 center;
	float radius;
	int type;
};
extern std::vector<Planet> planets;
void updatePlanets(const glm::vec3 &camera);
extern glm::vec3 heading;

// Camera
extern glm::vec3 cameraPosition;
extern glm::vec3 cameraUp;
extern glm::float32 FoV;
extern glm::float32 zFar;
extern float pitch;
extern float yaw;
extern float sensitivity;
extern float cameraSpeedMult;
extern glm::float32 zNear; 
extern bool rayTracing;

// ====== Common functions and structures ======
struct Sky;

glm::vec3 computeLookingDirection(float pitch);

GLuint LoadTextureTileBox(const char *texture_file_path);

void saveDepthTexture(GLuint fbo, const std::string &filename);

void showMenu(
	glm::vec3& lightPosition, 
	float& sensitivity, 
	float& cameraSpeedMult,
	float& depthNear, 
	float& depthFar);

void showStats(
	const glm::vec3 &cameraPosition,
	float FoV,
	float pitch,
	float yaw,
	float framerate,
	float avgFramerate,
	float deltaTime
);

void showSkyTextureMenu(Sky &b);

bool isVisible(const glm::mat4& vp, const glm::vec3& center, const glm::vec3& halfExtents);
bool isVisible(
	const glm::mat4 &vp,
	const glm::mat4 &modelMatrix,
	const glm::vec3 &localCenter,
	const glm::vec3 &localHalfExtents
);