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
void input_process(GLFWwindow *window, float deltaTime, GLuint& depthFBO)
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

	// Sprint and WASD movement
	if (keyPressed(window, GLFW_KEY_LEFT_SHIFT))
	{
		if (!fastMovement) {
			cameraSpeedMult *= 1.5;
		} else {
			cameraSpeedMult /= 1.5;
		}
		fastMovement = !fastMovement;
	}
	float movementSpeed = cameraSpeedMult * deltaTime;
	glm::vec3 forward = glm::normalize(glm::vec3(cameraFront.x, 0.0f, cameraFront.z));
	glm::vec3 right = glm::normalize(glm::cross(cameraUp, forward));
	if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cameraPosition += movementSpeed * forward;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cameraPosition -= movementSpeed * forward;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPosition -= movementSpeed * right;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPosition += movementSpeed * right;
	if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
		cameraPosition += movementSpeed * cameraUp;
	if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
		cameraPosition -= movementSpeed * cameraUp;

	// Camera rotation with the arrow keys as in the template
	float rotationSpeed = 90.0f * deltaTime;
	if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
	{
    	pitch += rotationSpeed;
		if(pitch > 89.0f)
			pitch = 89.0f;
		if(pitch < -89.0f)
			pitch = -89.0f;
	}
	if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
	{
		pitch -= rotationSpeed;
		if(pitch > 89.0f)
			pitch = 89.0f;
		if(pitch < -89.0f)
			pitch = -89.0f;
	}
	if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
		yaw -= rotationSpeed;
	if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
		yaw += rotationSpeed;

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
		cameraPosition = glm::vec3(0, 0, -4);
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
