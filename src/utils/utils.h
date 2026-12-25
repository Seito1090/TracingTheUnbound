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

// Struct to share buffers between buildings
struct SharedBuffer {
	GLuint programID;
	GLuint textureID;
	GLuint mvpMatrixID;
	GLuint textureSamplerID; 
};

// ====== Same variables reused in multiple files ======

// Main window
extern GLFWwindow *window;
extern int windowWidth;
extern int windowHeight;

// Light
const glm::vec3 wave500(0.0f, 255.0f, 146.0f);
const glm::vec3 wave600(255.0f, 190.0f, 0.0f);
const glm::vec3 wave700(205.0f, 0.0f, 0.0f);
static glm::vec3 lightIntensity = 5.0f * (8.0f * wave500 + 15.6f * wave600 + 18.4f * wave700);
static glm::vec3 lightPosition(250.0f, 200.0f, 0.0f);

// Shadow mapping
static glm::vec3 lightUp(0, 0, 1);
static int shadowMapWidth = 0;
static int shadowMapHeight = 0;
static float depthFoV = 90.0f;
static float depthNear = 5.0f;
static float depthFar = 700.0f;

// Camera
extern glm::vec3 cameraPosition;
extern glm::vec3 cameraUp;
extern glm::vec3 cameraFront;

// Default values for the camara orientation
extern float pitch;
extern float yaw;
extern float cameraSpeedMult;
extern float sensitivity;
extern float deltaTime;	// Time between current frame and last frame
extern float lastFrame; // Time of last frame
extern float lastX, lastY;
extern bool firstMouse;
extern bool fastMovement;
extern glm::float32 FoV;
extern glm::float32 zNear; 
extern glm::float32 zFar;
extern glm::mat4 viewMatrix, projectionMatrix;

// ============ Menu ============
extern bool menuOpen;


// Helper flag and function to save depth maps for debugging
static bool saveDepth = true;
static const char *depthFilename = "depth_light.png";

// ====== Common functions and structures ======
struct Sky;

glm::vec3 computeLookingDirection(float pitch, float yaw);

GLuint LoadTextureTileBox(const char *texture_file_path);

void saveDepthTexture(GLuint fbo, std::string filename);

void showMenu(glm::vec3& cameraPosition, float& sensitivity, float& FoV,
	float& cameraSpeedMult, float& pitch, float& yaw, glm::vec3& lightPosition,
	float& depthNear, float& depthFar);

void showSkyTextureMenu(Sky &b);

void uploadUV(Sky &b);

bool isVisible(const glm::mat4& vp, const glm::vec3& center, const glm::vec3& halfExtents);