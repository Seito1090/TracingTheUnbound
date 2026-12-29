#pragma once

#include <glad/gl.h>
#include <GLFW/glfw3.h>

void input_process(GLFWwindow *window, float deltaTime, GLuint depthFBO);
void mouse_callback(GLFWwindow *window, double xpos, double ypos);
void scroll_callback(GLFWwindow *window, double xoffset, double yoffset);