#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION

#include <render/shader.h>
#include <utils/utils.h>
#include <utils/input.h>
#include <models/testing.cpp>
#include <models/skybox.cpp>
#include <models/duck.cpp>
#include <models/ground.cpp>
#include <models/sun.cpp>
#include <models/bloom.cpp>
#include <models/character.cpp>
#include <models/ssao.cpp>
#include <models/station.cpp>
#include <models/mirror.cpp>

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

	// Screen size in pixels, needed for the bloom render targets
	int framebufferWidth = 0;
	int framebufferHeight = 0;
	glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);

	// The shadow map resolution is independent of the window
	shadowMapWidth = 4096;
	shadowMapHeight = 4096;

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

	// Using GL_LINEAR for smoother shadows, this links to hardware PCF
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(
		GL_TEXTURE_2D,
		GL_TEXTURE_COMPARE_MODE,
		GL_COMPARE_REF_TO_TEXTURE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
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

	GLuint depthProgram = LoadShadersFromFile(
		"../src/render/shaders/depth.vert", 
		"../src/render/shaders/depth.frag");
	GLuint depthMVPID = glGetUniformLocation(depthProgram, "MVP");

	// ============== Normal, from camera ==============  
	// Camera setup
	projectionMatrix = glm::perspective(glm::radians(FoV), (float)windowWidth / windowHeight, zNear, zFar);
	
	// ============== Models used ============== 
	TestStructure test;
	char vertexShaderPath[]   = "../src/render/shaders/test.vert";
	char fragmentShaderPath[] = "../src/render/shaders/test.frag";
	test.initialize(glm::vec3(10, 0, 0), glm::vec3(1, 1, 1), false, vertexShaderPath, fragmentShaderPath);

	// Sky box
	Sky skybox;
	char vertexSkyPath[]   = "../src/render/shaders/sky.vert";
	char fragmentSkyPath[] = "../src/render/shaders/sky.frag";
	skybox.initialize(cameraPosition, glm::vec3(500, 500, 500), false, vertexSkyPath, fragmentSkyPath);

	// Visible representation of the scene light
	Sun sun;
	if (!sun.initialize()) {
		skybox.cleanup();
		test.cleanup();
		glfwTerminate();
		return -1;
	}

	// Duck model
	DuckModel duck;
	if (!duck.loadGeometry("../assets/duck/duck.bin") ||
		!duck.initialize(
			"../assets/duck/textures/duck_diff_4k.jpg",
			"../src/render/shaders/duck.vert",
			"../src/render/shaders/duck.frag")) {
		sun.cleanup();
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
		sun.cleanup();
		test.cleanup();
		skybox.cleanup();
		glfwTerminate();
		return -1;
	}

	// Animated character (non fatal if it fails to load)
	AnimatedCharacter character;
	if (!character.initialize("../assets/bot/bot.gltf")) {
		std::cerr << "Failed to initialize the character." << std::endl;
	}
	// The model is about 100x bigger than the scene units
	glm::mat4 characterMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(3.0f, -1.0f, 0.0f));
	characterMatrix = glm::scale(characterMatrix, glm::vec3(0.01f));

	BloomPipeline bloom;
	if (!bloom.initialize(framebufferWidth, framebufferHeight)) {
		snowGround.cleanup();
		duck.cleanup();
		sun.cleanup();
		test.cleanup();
		skybox.cleanup();
		glfwTerminate();
		return -1;
	}
	SSAOPass ssao;
	if (!ssao.initialize()) std::cerr << "SSAO failed to load" << std::endl;
	Station iss;
	if (!iss.initialize("../assets/ISS_stationary.glb")) std::cerr << "No ISS" << std::endl;
	Mirror mirror;
	if (!mirror.initialize()) std::cerr << "No mirror" << std::endl;

	updatePlanets(cameraPosition);

	// Loop for render
	cameraFront = computeLookingDirection(pitch, yaw);
	bool renderTargetsReady = true;

	do
	{
		glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
		if (framebufferWidth <= 0 || framebufferHeight <= 0) {
			glfwWaitEvents();
			continue;
		}
		if (!bloom.resize(framebufferWidth, framebufferHeight)) {
			renderTargetsReady = false;
			break;
		}
		bloom.bindSceneFramebuffer();
		glViewport(0, 0, framebufferWidth, framebufferHeight);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		// camera information for input management
		float currentFrame = glfwGetTime();
		frametime = currentFrame - lastFrame;
		lastFrame = currentFrame;
		framerate = 1.0 / frametime;
		cameraFront = computeLookingDirection(pitch, yaw);
		input_process(window, frametime, depthFBO);
		updatePlanets(cameraPosition);

		// Circle around the scene at a constant height
		if(playAnimation){
			static float sunAngle = 0.0f;
			sunAngle += 0.2f * frametime;   // radians per second, ~31 s per turn
			lightPosition = glm::vec3(250.0f * cos(sunAngle),
									200.0f,
									250.0f * sin(sunAngle));
		}
		static float orbit = 0.0f;
		orbit += 0.1f * frametime;
		const glm::vec3 homeCenter(0.0f, -51.0f, 0.0f);
		const float homeRadius = 50.0f;
		glm::vec3 issPosition = homeCenter
			+ (homeRadius + 8.0f) * glm::vec3(sin(orbit), cos(orbit), 0.0f);
		glm::mat4 issMatrix = glm::translate(glm::mat4(1.0f), issPosition);
		issMatrix = glm::rotate(issMatrix, -orbit, glm::vec3(0, 0, 1));
		issMatrix = glm::scale(issMatrix, glm::vec3(6.0f));   // its longest side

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
		glm::vec3 sunDirection = glm::normalize(lightPosition);
		glm::vec3 focus = cameraPosition + cameraFront * 15.0f;   // center it where you look
		glm::vec3 up = std::abs(sunDirection.y) < 0.99f ? glm::vec3(0, 1, 0)
														: glm::vec3(0, 0, 1);
		glm::mat4 lightView = glm::lookAt(focus + sunDirection * 300.0f, focus, up);

		const float halfSize = 65.0f;
		glm::mat4 lightProjection = glm::ortho(
			-halfSize, halfSize, -halfSize, halfSize, depthNear, depthFar);
		glm::mat4 lightMVP = lightProjection * lightView;

		character.update(frametime);

		glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
		glViewport(0, 0, shadowMapWidth, shadowMapHeight);
		glClear(GL_DEPTH_BUFFER_BIT);
		glDisable(GL_CULL_FACE);
		glEnable(GL_POLYGON_OFFSET_FILL);
		glPolygonOffset(2.0f, 4.0f); 
		test.renderDepth(lightMVP, depthProgram, depthMVPID);
		duck.renderDepth(lightMVP, duckModelMatrix, depthProgram, depthMVPID);
		character.renderDepth(lightMVP, characterMatrix);
		iss.renderDepth(lightMVP, issMatrix, depthProgram, depthMVPID);
		if (rayTracing) mirror.renderDepth(lightMVP, depthProgram, depthMVPID);   
		glDisable(GL_POLYGON_OFFSET_FILL);
		glEnable(GL_CULL_FACE);
		ssao.resize(framebufferWidth, framebufferHeight);
		ssao.beginDepthPass();
		if (rayTracing) mirror.renderDepth(vp, depthProgram, depthMVPID);         
		test.renderDepth(vp, depthProgram, depthMVPID);
		duck.renderDepth(vp, duckModelMatrix, depthProgram, depthMVPID);
		iss.renderDepth(vp, issMatrix, depthProgram, depthMVPID);
		character.renderDepth(vp, characterMatrix);
		snowGround.renderDepth(vp, cameraPosition);
		ssao.compute(projectionMatrix, bloom.quadVertexArray);
		bloom.bindSceneFramebuffer();
		glViewport(0, 0, framebufferWidth, framebufferHeight);
		
		// Actual render of the different models
		skybox.update_centerpoint(cameraPosition);
		skybox.render(vp);
		sun.render(vp);

		snowGround.render(
			vp, lightPosition, lightMVP, depthTextureID);
		test.render(vp, lightMVP, depthTextureID);

		duck.render(
			vp, duckModelMatrix, lightPosition, lightMVP, depthTextureID);

		character.render(vp, characterMatrix, lightPosition, lightIntensity);
		iss.render(vp, issMatrix, lightPosition, lightMVP, depthTextureID);

		if (rayTracing) {
			double start = glfwGetTime();
			const glm::mat4 I(1.0f);
			TriangleScene &scene = mirror.scene;
			scene.begin();
			scene.capture({0.9f, 0.7f, 0.1f}, [&] {          // duck
				duck.renderDepth(I, duckModelMatrix, depthProgram, depthMVPID);
			});
			scene.capture({0.6f, 0.6f, 0.7f}, [&] {          // character
				character.renderDepth(I, characterMatrix);
			}, &character.skinObjects[0].jointMatrices);     // animated pose
			scene.capture({0.8f, 0.8f, 0.8f}, [&] {          // ISS
				iss.renderDepth(I, issMatrix, depthProgram, depthMVPID);
			});
			scene.build();		
			mirror.update(cameraPosition, lightPosition);
			mirror.render(vp);
			std::cout << "Ray tracing: " << glfwGetTime() - start << " s, "
					<< mirror.scene.triangles.size() << " triangles" << std::endl;
		}
		bloom.render();
		
		// ssao.showDebug();

		if (menuOpen) {
			ImGui_ImplOpenGL3_NewFrame();
			ImGui_ImplGlfw_NewFrame();
			ImGui::NewFrame();

			showMenu(
				lightPosition,
				sensitivity,
				cameraSpeedMult,
				depthNear,
				depthFar
			);
			showSkyTextureMenu(skybox);
			showStats(
				cameraPosition,
				FoV,
				pitch,
				yaw,
				framerate,
				frametime
			);

			ImGui::Render();
			ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
		}

		if (saveDepth) {
           saveDepthTexture(depthFBO, depthFilename);
           saveDepth = false;
        }

		// Swap buffers
		glfwSwapBuffers(window);
		glfwPollEvents();

	} // Check if the ESC key was pressed or the window was closed
	while (!glfwWindowShouldClose(window));

	// Clean up
	bloom.cleanup();
	character.cleanup();
	snowGround.cleanup();
	duck.cleanup();
	sun.cleanup();
	test.cleanup();
	skybox.cleanup();
	iss.cleanup();
	mirror.cleanup();                               

	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();


	// Close OpenGL window and terminate GLFW
	glfwTerminate();

	return renderTargetsReady ? 0 : -1;
}