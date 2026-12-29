#pragma once

#define _USE_MATH_DEFINES

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>

#include <stb/stb_image.h>
#include <stb/stb_image_write.h>

#include <vector>
#include <algorithm>
#include <iostream>
#include <math.h>
#include <string>
#include <ctime>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <filesystem>

// ====== Different directories paths ======
namespace paths {
	inline const std::filesystem::path models = "../src/models";
	inline const std::filesystem::path assets = "../assets";
	inline const std::filesystem::path shader = "../src/render/shaders";
	inline const std::filesystem::path render = "../src/render";
	inline const std::filesystem::path utils = "../src/utils";
};

// ====== Struct to share buffers between objects ======
struct SharedBuffer {
	GLuint programID;
	GLuint textureID;
	GLuint mvpMatrixID;
	GLuint textureSamplerID; 
};

// ====== Shared variables ======
// Performance metrics 
extern float framerate;
extern float frametime;	// Time between current frame and last frame
extern float lastFrame; // Time of last frame

// Main window
extern GLFWwindow *window;
extern int windowWidth;
extern int windowHeight;
extern bool menuOpen;

// Light and shadows
const glm::vec3 wave500(0.0f, 255.0f, 146.0f);
const glm::vec3 wave600(255.0f, 190.0f, 0.0f);
const glm::vec3 wave700(205.0f, 0.0f, 0.0f);
static glm::vec3 lightIntensity = 5.0f * (8.0f * wave500 + 15.6f * wave600 + 18.4f * wave700);
static glm::vec3 lightPosition(250.0f, 200.0f, 0.0f);
static glm::vec3 lightUp(0, 0, 1);
static int shadowMapWidth = 0;
static int shadowMapHeight = 0;
static float depthFoV = 90.0f;
static float depthNear = 5.0f;
static float depthFar = 700.0f;
static bool saveDepth = true;
// TODO come back to this one
static const char *depthFilename = "depth_light.png";
//std::ifstream in(paths::render / "depth_light.png");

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
extern glm::vec3 heading; // forward direction, flat on the ground

// Camera
extern glm::vec3 cameraPosition;
extern glm::vec3 cameraUp;
extern glm::vec3 cameraFront;
extern glm::float32 FoV;
extern glm::float32 zFar;
extern float pitch;
extern float yaw;
extern float sensitivity;
extern float cameraSpeedMult;

extern float lastX, lastY;
extern bool firstMouse;
extern bool fastMovement;
extern glm::float32 zNear; 
extern glm::mat4 viewMatrix, projectionMatrix;
extern bool rayTracing;


// ====== Common functions and structures ======
struct Sky;

glm::vec3 computeLookingDirection(float pitch, float yaw);

GLuint LoadTextureTileBox(const char *texture_file_path);

void saveDepthTexture(GLuint fbo, std::string filename);

void showMenu(
	glm::vec3& lightPosition, 
	float& sensitivity, 
	float& cameraSpeedMult,
	float& depthNear, 
	float& depthFar);

void showStats(glm::vec3& cameraPosition,
    float& FoV,
    float& pitch,
    float& yaw,
    float& framerate, 
    float& frametime);

void showSkyTextureMenu(Sky &b);

void uploadUV(Sky &b);

bool isVisible(const glm::mat4& vp, const glm::vec3& center, const glm::vec3& halfExtents);