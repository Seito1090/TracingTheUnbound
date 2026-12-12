#include "utils.h"

// Make sure the when the key is pressed once only one input is treated 
bool keyPressed(GLFWwindow *w, int key)
{
    static bool prev[GLFW_KEY_LAST + 1] = {false};
    bool down = glfwGetKey(w, key) == GLFW_PRESS;
    bool fired = down && !prev[key];
    prev[key] = down;
    return fired;
}

// Process keyboard inputs
void input_process(GLFWwindow *window, float deltaTime)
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

	// if (menuOpen) return; // TODO: decide if I keep this or not

	// Sprint and wasd movement
	if (keyPressed(window, GLFW_KEY_LEFT_SHIFT))
	{
		if (!fastMovement) {
			cameraSpeedMult *= 1.5;
		} else {
			cameraSpeedMult /= 1.5;
		}
		fastMovement = !fastMovement;
	}
	if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cameraPosition += cameraSpeedMult * cameraFront * glm::vec3(1,0,1);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cameraPosition -= cameraSpeedMult * cameraFront * glm::vec3(1,0,1);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPosition -= glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeedMult;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPosition += glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeedMult;
	if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
		cameraPosition += cameraSpeedMult * cameraUp;
	if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
		cameraPosition -= cameraSpeedMult * cameraUp;

	// Camera rotation with the arrow keys as in the template
	if (glfwGetKey(window, GLFW_KEY_UP) == (GLFW_REPEAT || GLFW_PRESS))
	{
    	pitch += cameraSpeedMult;
		if(pitch > 89.0f)
			pitch = 89.0f;
		if(pitch < -89.0f)
			pitch = -89.0f;
	}
	if (glfwGetKey(window, GLFW_KEY_DOWN) == (GLFW_REPEAT || GLFW_PRESS))
	{
		pitch -= cameraSpeedMult;
		if(pitch > 89.0f)
			pitch = 89.0f;
		if(pitch < -89.0f)
			pitch = -89.0f;
	}
	if (glfwGetKey(window, GLFW_KEY_LEFT) == (GLFW_REPEAT || GLFW_PRESS))
		yaw -= cameraSpeedMult;
	if (glfwGetKey(window, GLFW_KEY_RIGHT) == (GLFW_REPEAT || GLFW_PRESS))
		yaw += cameraSpeedMult;

	// Reset
	if (keyPressed(window, GLFW_KEY_R))
	{
		pitch = 0.0f;
		yaw = 45.0f;
		cameraPosition.y = 0;
		cameraPosition.x = 2;
		cameraPosition.z = 3;
		pitch = 0.0f;
		yaw = 90.0f;
        zNear = 0.1f; 
        zFar = 1000.0f;
		std::cout << "Reset." << std::endl;
	}
};

// Mouse to camera movement 
void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
	// Ignore camera movement when menu open
	if (menuOpen) return;

	// Avoid sudden jumps when mouse first enters the window area
	if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }
  
    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; 
    lastX = xpos;
    lastY = ypos;

    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw   += xoffset;
    pitch += yoffset;

    if(pitch > 89.0f)
        pitch = 89.0f;
    if(pitch < -89.0f)
        pitch = -89.0f;
};

// Zoom ish behaviour
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    FoV -= (float)yoffset;
    if (FoV < 5.0f)
        FoV = 5.0f;
    if (FoV > 100.0f)
        FoV = 100.0f; 
}
