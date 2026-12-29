// Limit STB implementation macros to these header inclusions.
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION

// Utilities
#include <render/shader.h>
#include <utils/input.h>
#include <utils/utils.h>
#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <stb/stb_image.h>
#include <stb/stb_image_write.h>
#undef STB_IMAGE_IMPLEMENTATION
#undef STB_IMAGE_WRITE_IMPLEMENTATION

#include <cmath>
#include <iostream>

// Modelst
#include <models/bloom.cpp>
#include <models/character.cpp>
#include <models/duck.cpp>
#include <models/planet.cpp>
#include <models/mirror.cpp>
#include <models/sky.cpp>
#include <models/ssao.cpp>
#include <models/station.cpp>
#include <models/sun.cpp>

// Key and mouse input functions
int main(void){
	constexpr int windowWidth = 1024;
	constexpr int windowHeight = 768;
	float framerate = 0.0f;
	float avgFramerate = 0.0f;
	glm::vec3 lightPosition(250.0f, 200.0f, 0.0f);
	const glm::vec3 lightIntensity = 5.0f * (
		8.0f * glm::vec3(0.0f, 255.0f, 146.0f)
		+ 15.6f * glm::vec3(255.0f, 190.0f, 0.0f)
		+ 18.4f * glm::vec3(205.0f, 0.0f, 0.0f)
	);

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

	// Screen size in pixels, needed for the bloom render targets
	int framebufferWidth = 0;
	int framebufferHeight = 0;
	glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);

	float depthNear = 5.0f;
	float depthFar = 700.0f;
	bool saveDepth = true;
	const float shadowBorderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};

	// ============== Light camera setup ============== 
	GLuint depthTextureID;
	glGenTextures(1, &depthTextureID);
	glBindTexture(GL_TEXTURE_2D, depthTextureID);

	GLuint depthFBO;
	glGenFramebuffers(1, &depthFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
	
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
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

	glTexParameterfv(
		GL_TEXTURE_2D,
		GL_TEXTURE_BORDER_COLOR,
		shadowBorderColor
	);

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

	// ============== Models used ============== 
	// Different classes
	AnimatedCharacter character;
	BloomPipeline bloom;
	DuckModel duck;
	Mirror mirror;
	Planets homePlanet;
	Sky skybox;
	Station iss;
	Sun sun;
	SSAOPass ssao;

	// Sky box
	char vertexSkyPath[]   = "../src/render/shaders/sky.vert";
	char fragmentSkyPath[] = "../src/render/shaders/sky.frag";
	skybox.initialize(cameraPosition, glm::vec3(500, 500, 500), false, vertexSkyPath, fragmentSkyPath);

	// Visible representation of the scene light
	if (!sun.initialize()) {
		skybox.cleanup();
		glfwTerminate();
		return -1;
	}

	// Duck model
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

	// Main planet with snow ground
	if (!homePlanet.initialize("../assets/snow/textures/snow_02_diff_4k.jpg")) {
		homePlanet.cleanup();
		duck.cleanup();
		sun.cleanup();
		skybox.cleanup();
		glfwTerminate();
		return -1;
	}

	// Animated character (non fatal if it fails to load)
	if (!character.initialize("../assets/bot/bot.gltf")) std::cerr << "Failed to initialize the character." << std::endl;
	glm::mat4 characterMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(1.0f, -2.2f, 0.0f));
	characterMatrix = glm::scale(characterMatrix, glm::vec3(0.03f));

	// ISS
	if (!iss.initialize("../assets/ISS_stationary.glb")) std::cerr << "No ISS" << std::endl;
	
	// Mirror
	if (!mirror.initialize()) std::cerr << "No mirror" << std::endl;

	// Bloom
	if (!bloom.initialize(framebufferWidth, framebufferHeight)) {
		homePlanet.cleanup();
		duck.cleanup();
		sun.cleanup();
		skybox.cleanup();
		glfwTerminate();
		return -1;
	}

	// SSAO
	if (!ssao.initialize()) std::cerr << "SSAO failed to load" << std::endl;

	// Rest of planets procedurally generated
	updatePlanets(cameraPosition);

	// Time and frame rate tracking
	static double lastTime = glfwGetTime();
	float fTime = 0.0f;
	unsigned long frameCount = 0;

	// Rotation of sun and ISS variables 
	const glm::vec3 homeCenter(0.0f, -51.0f, 0.0f);
	const float homeRadius = 50.0f;
	static float orbitAngle = 0.0f;
	static float sunAngle = 0.0f;

	// Main loop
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
		const double currentTime = glfwGetTime();
		const float deltaTime = static_cast<float>(currentTime - lastTime);
		lastTime = currentTime;
		framerate = deltaTime > 0.0f ? 1.0f / deltaTime : 0.0f;

		// Check new input
		input_process(window, deltaTime, depthFBO);

		updatePlanets(cameraPosition);

		// Circle around the scene at a constant height
		if (playAnimation) {
			sunAngle += 0.2f * deltaTime;
			orbitAngle += 0.1f * deltaTime;
			lightPosition = glm::vec3(
				250.0f * cos(sunAngle),
				200.0f,
				250.0f * sin(sunAngle)
			);
		}

		glm::vec3 issPosition = homeCenter
			+ (homeRadius + 8.0f) * glm::vec3(sin(orbitAngle), cos(orbitAngle), 0.0f);
		glm::mat4 issMatrix = glm::translate(glm::mat4(1.0f), issPosition);
		issMatrix = glm::rotate(issMatrix, -orbitAngle, glm::vec3(0, 0, 1));
		issMatrix = glm::scale(issMatrix, glm::vec3(6.0f));

		// Compute the new camera looking direction 
		const glm::mat4 projectionMatrix = glm::perspective(
			glm::radians(FoV),
			static_cast<float>(framebufferWidth) / framebufferHeight,
			zNear,
			zFar
		);
		const glm::vec3 cameraFront = computeLookingDirection(pitch);
		const glm::mat4 viewMatrix = glm::lookAt(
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

		character.update(deltaTime);

		// 1. Render the shadow map from the sun.
		glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
		glViewport(0, 0, shadowMapWidth, shadowMapHeight);
		glClear(GL_DEPTH_BUFFER_BIT);
		glDisable(GL_CULL_FACE);
		glEnable(GL_POLYGON_OFFSET_FILL);
		glPolygonOffset(2.0f, 4.0f);

		duck.renderDepth(lightMVP, duckModelMatrix, depthProgram, depthMVPID);
		character.renderDepth(lightMVP, characterMatrix);
		iss.renderDepth(lightMVP, issMatrix, depthProgram, depthMVPID);
		if (rayTracing) mirror.renderDepth(lightMVP, depthProgram, depthMVPID);

		glDisable(GL_POLYGON_OFFSET_FILL);
		glEnable(GL_CULL_FACE);

		// 2. Capture the camera-depth buffer used by SSAO.
		ssao.resize(framebufferWidth, framebufferHeight);
		ssao.beginDepthPass();

		if (rayTracing &&
			isVisible(vp, mirror.center, glm::abs(mirror.right) + glm::abs(mirror.up))) {
			mirror.renderDepth(vp, depthProgram, depthMVPID);
		}
		if (duck.visibleIn(vp, duckModelMatrix)) {
			duck.renderDepth(vp, duckModelMatrix, depthProgram, depthMVPID);
		}
		if (iss.visibleIn(vp, issMatrix)) {
			iss.renderDepth(vp, issMatrix, depthProgram, depthMVPID);
		}
		if (character.visibleIn(vp, characterMatrix)) {
			character.renderDepth(vp, characterMatrix);
		}
		homePlanet.renderDepth(vp);

		// 3. Generate SSAO and return to the bloom scene framebuffer.
		ssao.compute(projectionMatrix, bloom.quadVertexArray);
		bloom.bindSceneFramebuffer();
		glViewport(0, 0, framebufferWidth, framebufferHeight);

		// Actual render of the different models
		skybox.update_centerpoint(cameraPosition);
		skybox.render(vp);
		if (isVisible(vp, lightPosition, glm::vec3(30.0f))) {
			sun.render(vp, lightPosition);
		}

		homePlanet.render(
			vp, lightPosition, lightMVP, depthTextureID);

		if (duck.visibleIn(vp, duckModelMatrix)) {
			duck.render(
				vp, duckModelMatrix, lightPosition, lightMVP, depthTextureID);
		}

		if (character.visibleIn(vp, characterMatrix)) {
			character.render(vp, characterMatrix, lightPosition, lightIntensity);
		}
		if (iss.visibleIn(vp, issMatrix)) {
			iss.render(vp, issMatrix, lightPosition, lightMVP, depthTextureID);
		}

		if (rayTracing &&
			isVisible(vp, mirror.center, glm::abs(mirror.right) + glm::abs(mirror.up))) {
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

		frameCount++;
		fTime += deltaTime;
		if (fTime > 2.0f) {
			avgFramerate = frameCount / fTime;
			frameCount = 0;
			fTime = 0.0f;
		}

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
				avgFramerate,
				deltaTime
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
	ssao.cleanup();
	character.cleanup();
	homePlanet.cleanup();
	duck.cleanup();
	sun.cleanup();
	skybox.cleanup();
	iss.cleanup();
	mirror.cleanup();

	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();

	glDeleteTextures(1, &depthTextureID);
	glDeleteFramebuffers(1, &depthFBO);
	glDeleteProgram(depthProgram);

	// Close OpenGL window and terminate GLFW
	glfwTerminate();

	return renderTargetsReady ? 0 : -1;
}