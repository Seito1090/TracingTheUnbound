#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION

#include <render/shader.h>
#include <utils/utils.h>
#include <utils/movement.h>
#include <models/testing.cpp>
#include <models/skybox.cpp>
#include <models/duck.cpp>
#include <models/ground.cpp>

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
	glEnable(GL_CULL_FACE);

	// Prepare shadow map size for shadow mapping. Usually this is the size of the window itself, but on some platforms like Mac this can be 2x the size of the window. Use glfwGetFramebufferSize to get the shadow map size properly. 
    glfwGetFramebufferSize(window, &shadowMapWidth, &shadowMapHeight);

	// ============== Light camera setup ============== 
	GLuint depthTextureID;
	glGenTextures(1, &depthTextureID);
	glBindTexture(GL_TEXTURE_2D, depthTextureID);
	
	glTexImage2D(
		GL_TEXTURE_2D, 
		0,
		GL_DEPTH_COMPONENT,
		shadowMapWidth,
		shadowMapHeight,
		0,
		GL_DEPTH_COMPONENT,
		GL_FLOAT, 
		nullptr
	);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
	const float shadowBorderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glTexParameterfv(
		GL_TEXTURE_2D,
		GL_TEXTURE_BORDER_COLOR,
		shadowBorderColor
	);

	GLuint depthFBO;
	glGenFramebuffers(1, &depthFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);

	glFramebufferTexture2D(
		GL_FRAMEBUFFER, 
		GL_DEPTH_ATTACHMENT, 
		GL_TEXTURE_2D,
		depthTextureID,
		0
	);	

	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		std::cout << "Shadow framebuffer is incomplete\n" << std::endl;
	}

	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	GLuint depthProgram = LoadShadersFromFile("../src/render/depth.vert", "../src/render/depth.frag");
	GLuint depthMVPID = glGetUniformLocation(depthProgram, "MVP");

	// ============== Normal, from camera ==============  
	// Camera setup
	projectionMatrix = glm::perspective(glm::radians(FoV), (float)windowWidth / windowHeight, zNear, zFar);
	
	// ============== Models used ============== 
	TestStructure test;
	char vertexShaderPath[] = "../src/render/test.vert";
	char fragmentShaderPath[] = "../src/render/test.frag";
	test.initialize(glm::vec3(10, 0, 0), glm::vec3(1, 1, 1), false, vertexShaderPath, fragmentShaderPath);

	// Sky box
	Sky skybox;
	char vertexSkyPath[] = "../src/render/sky.vert";
	char fragmentSkyPath[] = "../src/render/sky.frag";
	skybox.initialize(cameraPosition, glm::vec3(500, 500, 500), false, vertexSkyPath, fragmentSkyPath);

	// Duck model
	DuckModel duck;
	if (!duck.loadGeometry("../assets/duck/duck.bin") ||
		!duck.initialize(
			"../assets/duck/textures/duck_diff_4k.jpg",
			"../src/render/duck.vert",
			"../src/render/duck.frag")) {
		duck.cleanup();
		skybox.cleanup();
		glfwTerminate();
		return -1;
	}
	glm::mat4 duckModelMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -1.0f, 0.0f));
	duckModelMatrix = glm::scale(duckModelMatrix, glm::vec3(5.0f));

	// Snow ground
	Floor snowGround;
	if (!snowGround.initialize("../assets/snow/textures/snow_02_diff_4k.jpg")) {
		snowGround.cleanup();
		duck.cleanup();
		test.cleanup();
		skybox.cleanup();
		glfwTerminate();
		return -1;
	}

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
		
		// Light and shadows part
		glm::mat4 lightView = glm::lookAt(
			lightPosition,
			glm::vec3(-278.0f, 250.0f, -280.0f), // Change this, original from cornells box
			lightUp
		);
		glm::mat4 lightProjection = glm::perspective(
			glm::radians(depthFoV),
			(float)shadowMapWidth / shadowMapHeight,
			depthNear,
			depthFar
		);
		glm::mat4 lightMVP = lightProjection * lightView;

		glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
		glViewport(0, 0, shadowMapWidth, shadowMapHeight);
		glClear(GL_DEPTH_BUFFER_BIT);
		glDisable(GL_CULL_FACE);
		test.renderDepth(lightMVP, depthProgram, depthMVPID);
		//duck.renderDepth(lightMVP, depthProgram, depthMVPID);
		glEnable(GL_CULL_FACE);
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glViewport(0, 0, windowWidth, windowHeight);

		// Actual render of the different models
		skybox.update_centerpoint(cameraPosition);
		skybox.render(vp);

		snowGround.render(vp, cameraPosition);
		test.render(vp);

		duck.render(vp * duckModelMatrix);

		if (menuOpen) {
			ImGui_ImplOpenGL3_NewFrame();
			ImGui_ImplGlfw_NewFrame();
			ImGui::NewFrame();

			showMenu(cameraPosition, sensitivity, FoV, cameraSpeedMult, pitch, yaw);
			showSkyTextureMenu(skybox);

			ImGui::Render();
			ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
		}

		if (saveDepth) {
           saveDepthTexture(depthFBO, depthFilename);
           std::cout << "Depth texture saved to " << depthFilename << std::endl;
           saveDepth = false;
        }

		// Swap buffers
		glfwSwapBuffers(window);
		glfwPollEvents();

	} // Check if the ESC key was pressed or the window was closed
	while (!glfwWindowShouldClose(window));

	// Clean up
	snowGround.cleanup();
	duck.cleanup();
	test.cleanup();
	skybox.cleanup();

	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();


	// Close OpenGL window and terminate GLFW
	glfwTerminate();

	return 0;
}