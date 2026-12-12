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
static GLFWwindow *window;
static int windowWidth = 1024;
static int windowHeight = 768;

// Light
const glm::vec3 wave500(0.0f, 255.0f, 146.0f);
const glm::vec3 wave600(255.0f, 190.0f, 0.0f);
const glm::vec3 wave700(205.0f, 0.0f, 0.0f);
static glm::vec3 lightIntensity = 5.0f * (8.0f * wave500 + 15.6f * wave600 + 18.4f * wave700);
static glm::vec3 lightPosition(-275.0f, 500.0f, -275.0f);

// Shadow mapping
static glm::vec3 lightUp(0, 0, 1);
static int shadowMapWidth = 0;
static int shadowMapHeight = 0;
static float depthFoV = 90.0f;
static float depthNear = 10.0f;
static float depthFar = 1000.0f; 

// Camera
static glm::vec3 eye_center(-278.0f, 273.0f, 800.0f);
static glm::vec3 lookat(-278.0f, 273.0f, 0.0f);
static glm::vec3 up(0.0f, 1.0f, 0.0f);
static float FoV = 39.3f;
static float zNear = 0.1f;
static float zFar = 1500.0f; 

// Helper flag and function to save depth maps for debugging
static bool saveDepth = false;
static const char *depthFilename = "depth_light.png";

// ====== Common functions ======

glm::vec3 computeLookingDirection(float pitch, float yaw);

GLuint LoadTextureTileBox(const char *texture_file_path);

static void saveDepthTexture(GLuint fbo, std::string filename);