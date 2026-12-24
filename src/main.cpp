#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION

#include <render/shader.h>
#include <utils/utils.h>
#include <utils/movement.h>
#include <models/testing.cpp>
#include <models/skybox.cpp>
#include <models/duck.cpp>

// Key and mouse input functions
int main(void){

	// Initialise GLFW
	if (!glfwInit()){
		std::cerr << "Failed to initialize GLFW." << std::endl;
		return -1;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // For MacOS
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	// Open a window and create its OpenGL context
	window = glfwCreateWindow(windowWidth, windowHeight, "Borealis Caelum", NULL, NULL);
	if (window == NULL){
		std::cerr << "Failed to open a GLFW window." << std::endl;
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);

	// Ensure we can capture the escape key being pressed below
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	glfwSetCursorPosCallback(window, mouse_callback);
	glfwSetScrollCallback(window, scroll_callback); 

	// Load OpenGL functions, gladLoadGL returns the loaded version, 0 on error.
	int version = gladLoadGL(glfwGetProcAddress);
	if (version == 0)
	{
		std::cerr << "Failed to initialize OpenGL context." << std::endl;
		return -1;
	}

	 // Imgui menu
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init("#version 330");

	// Background
	glClearColor(0.2f, 0.2f, 0.25f, 0.0f);

	glEnable(GL_DEPTH_TEST);
	//glEnable(GL_CULL_FACE);

	TestStructure test;
	char vertexShaderPath[] = "../src/render/test.vert";
	char fragmentShaderPath[] = "../src/render/test.frag";
	test.initialize(glm::vec3(0, 0, 0), glm::vec3(1, 1, 1), false, vertexShaderPath, fragmentShaderPath);

	// Sky box
	Sky skybox;
	char vertexSkyPath[] = "../src/render/sky.vert";
	char fragmentSkyPath[] = "../src/render/sky.frag";
	skybox.initialize(cameraPosition, glm::vec3(500, 500, 500), false, vertexSkyPath, fragmentSkyPath);

	// Duck model
	DuckModel duck;
	duck.loadGeometry("../assets/rubber_duck_toy_4k.gltf/rubber_duck_toy.bin");
	duck.initialize("../assets/rubber_duck_toy_4k.gltf/textures/rubber_duck_toy_diff_4k.jpg");

	// =============== Normal, from camera ===============  
	// Camera setup
	projectionMatrix = glm::perspective(glm::radians(FoV), (float)windowWidth / windowHeight, zNear, zFar);

	// Loop for render
	cameraFront = computeLookingDirection(pitch, yaw);
	do
	{
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		// camera information for input management
		float currentFrame = glfwGetTime();
		deltaTime = currentFrame - lastFrame;
		lastFrame = currentFrame;
		cameraFront = computeLookingDirection(pitch, yaw);
		input_process(window, deltaTime);

		// Compute the new camera looking direction 
		projectionMatrix = glm::perspective(glm::radians(FoV), 4.0f/ 3.0f, zNear, zFar);
		cameraFront = computeLookingDirection(pitch, yaw);
		viewMatrix = glm::lookAt(
			cameraPosition, 
			cameraFront + cameraPosition, 
			cameraUp
		);
		glm::mat4 vp = projectionMatrix * viewMatrix;
		
		skybox.update_centerpoint(cameraPosition);
		skybox.render(vp);

		test.render(vp);

		if (menuOpen) {
			ImGui_ImplOpenGL3_NewFrame();
			ImGui_ImplGlfw_NewFrame();
			ImGui::NewFrame();

			showMenu(cameraPosition, sensitivity, FoV, cameraSpeedMult, pitch, yaw);
			showSkyTextureMenu(skybox);

			ImGui::Render();
			ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
		}

		// Swap buffers
		glfwSwapBuffers(window);
		glfwPollEvents();

	} // Check if the ESC key was pressed or the window was closed
	while (!glfwWindowShouldClose(window));

	// Clean up
	test.cleanup();
	skybox.cleanup();

	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();


	// Close OpenGL window and terminate GLFW
	glfwTerminate();

	return 0;
}