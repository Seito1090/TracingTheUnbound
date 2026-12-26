#include "../utils/utils.h"
#include "../render/shader.h"

struct BloomPipeline {
	GLuint sceneFramebuffer = 0;
	GLuint sceneColorTexture = 0;
	GLuint sceneDepthRenderbuffer = 0;
	GLuint pingpongFramebuffers[2] = { 0, 0 };
	GLuint pingpongTextures[2] = { 0, 0 };
	GLuint quadVertexArray = 0;
	GLuint quadVertexBuffer = 0;
	GLuint extractionProgram = 0;
	GLuint blurProgram = 0;
	GLuint compositeProgram = 0;
	GLint sceneTextureID = -1;
	GLint brightTextureID = -1;
	GLint blurTextureID = -1;
	GLint blurDirectionID = -1;
	GLint compositeSceneID = -1;
	GLint compositeBloomID = -1;
	GLint bloomStrengthID = -1;
	int width = 0;
	int height = 0;
	int bloomWidth = 0;
	int bloomHeight = 0;

	bool initialize(int width, int height) {
		extractionProgram = LoadShadersFromFile(
			"../src/render/shaders/fullscreen.vert",
			"../src/render/shaders/bloom_extract.frag");
		blurProgram = LoadShadersFromFile(
			"../src/render/shaders/fullscreen.vert",
			"../src/render/shaders/bloom_blur.frag");
		compositeProgram = LoadShadersFromFile(
			"../src/render/shaders/fullscreen.vert",
			"../src/render/shaders/bloom_composite.frag");
		if (extractionProgram == 0 || blurProgram == 0 ||
			compositeProgram == 0) {
			std::cerr << "Could not load bloom shaders" << std::endl;
			cleanup();
			return false;
		}

		sceneTextureID = glGetUniformLocation(extractionProgram, "sceneTexture");
		blurTextureID = glGetUniformLocation(blurProgram, "inputTexture");
		blurDirectionID = glGetUniformLocation(blurProgram, "horizontal");
		compositeSceneID = glGetUniformLocation(compositeProgram, "sceneTexture");
		compositeBloomID = glGetUniformLocation(compositeProgram, "bloomTexture");
		bloomStrengthID = glGetUniformLocation(compositeProgram, "bloomStrength");

		const GLfloat vertices[] = {
			-1.0f, -1.0f, 0.0f, 0.0f,
			 1.0f, -1.0f, 1.0f, 0.0f,
			-1.0f,  1.0f, 0.0f, 1.0f,
			 1.0f,  1.0f, 1.0f, 1.0f
		};
		glGenVertexArrays(1, &quadVertexArray);
		glBindVertexArray(quadVertexArray);
		glGenBuffers(1, &quadVertexBuffer);
		glBindBuffer(GL_ARRAY_BUFFER, quadVertexBuffer);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(
			0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), nullptr);
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(
			1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat),
			reinterpret_cast<void *>(2 * sizeof(GLfloat)));
		glBindVertexArray(0);

		glGenFramebuffers(1, &sceneFramebuffer);
		glGenTextures(1, &sceneColorTexture);
		glGenRenderbuffers(1, &sceneDepthRenderbuffer);
		glGenFramebuffers(2, pingpongFramebuffers);
		glGenTextures(2, pingpongTextures);

		if (!resize(width, height)) {
			cleanup();
			return false;
		}
		return true;
	}

	bool resize(int newWidth, int newHeight) {
		if (newWidth <= 0 || newHeight <= 0) {
			std::cerr << "Cannot create bloom targets with zero dimensions" << std::endl;
			return false;
		}
		if (newWidth == width && newHeight == height) {
			return true;
		}

		width = newWidth;
		height = newHeight;
		bloomWidth = std::max(1, width / 2);
		bloomHeight = std::max(1, height / 2);

		glBindFramebuffer(GL_FRAMEBUFFER, sceneFramebuffer);
		glBindTexture(GL_TEXTURE_2D, sceneColorTexture);
		configureColorTexture();
		glTexImage2D(
			GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0,
			GL_RGBA, GL_FLOAT, nullptr);
		glFramebufferTexture2D(
			GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
			sceneColorTexture, 0);

		glBindRenderbuffer(GL_RENDERBUFFER, sceneDepthRenderbuffer);
		glRenderbufferStorage(
			GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
		glFramebufferRenderbuffer(
			GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER,
			sceneDepthRenderbuffer);
		if (!framebufferComplete("HDR scene")) {
			glBindFramebuffer(GL_FRAMEBUFFER, 0);
			return false;
		}

		for (int i = 0; i < 2; ++i) {
			glBindFramebuffer(GL_FRAMEBUFFER, pingpongFramebuffers[i]);
			glBindTexture(GL_TEXTURE_2D, pingpongTextures[i]);
			configureColorTexture();
			glTexImage2D(
				GL_TEXTURE_2D, 0, GL_RGBA16F, bloomWidth, bloomHeight, 0,
				GL_RGBA, GL_FLOAT, nullptr);
			glFramebufferTexture2D(
				GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
				GL_TEXTURE_2D, pingpongTextures[i], 0);
			if (!framebufferComplete("Bloom blur")) {
				glBindFramebuffer(GL_FRAMEBUFFER, 0);
				return false;
			}
		}

		glBindTexture(GL_TEXTURE_2D, 0);
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		return true;
	}

	void bindSceneFramebuffer() const {
		glBindFramebuffer(GL_FRAMEBUFFER, sceneFramebuffer);
	}

	void render() const {
		const GLboolean depthTestEnabled = glIsEnabled(GL_DEPTH_TEST);
		const GLboolean cullingEnabled = glIsEnabled(GL_CULL_FACE);
		glDisable(GL_DEPTH_TEST);
		glDisable(GL_CULL_FACE);
		glBindVertexArray(quadVertexArray);

		glViewport(0, 0, bloomWidth, bloomHeight);
		glBindFramebuffer(GL_FRAMEBUFFER, pingpongFramebuffers[0]);
		glUseProgram(extractionProgram);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, sceneColorTexture);
		glUniform1i(sceneTextureID, 0);
		drawQuad();

		GLuint inputTexture = pingpongTextures[0];
		for (int i = 0; i < 5; ++i) {
			glUseProgram(blurProgram);
			glUniform1i(blurTextureID, 0);

			glBindFramebuffer(GL_FRAMEBUFFER, pingpongFramebuffers[1]);
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, inputTexture);
			glUniform1i(blurDirectionID, GL_TRUE);
			drawQuad();

			glBindFramebuffer(GL_FRAMEBUFFER, pingpongFramebuffers[0]);
			glBindTexture(GL_TEXTURE_2D, pingpongTextures[1]);
			glUniform1i(blurDirectionID, GL_FALSE);
			drawQuad();
			inputTexture = pingpongTextures[0];
		}

		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glViewport(0, 0, width, height);
		glUseProgram(compositeProgram);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, sceneColorTexture);
		glUniform1i(compositeSceneID, 0);
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, inputTexture);
		glUniform1i(compositeBloomID, 1);
		glUniform1f(bloomStrengthID, 0.8f);
		drawQuad();

		glBindVertexArray(0);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, 0);
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, 0);
		glActiveTexture(GL_TEXTURE0);
		if (depthTestEnabled) {
			glEnable(GL_DEPTH_TEST);
		}
		if (cullingEnabled) {
			glEnable(GL_CULL_FACE);
		}
	}

	void cleanup() {
		glDeleteProgram(extractionProgram);
		glDeleteProgram(blurProgram);
		glDeleteProgram(compositeProgram);
		glDeleteBuffers(1, &quadVertexBuffer);
		glDeleteVertexArrays(1, &quadVertexArray);
		glDeleteTextures(1, &sceneColorTexture);
		glDeleteRenderbuffers(1, &sceneDepthRenderbuffer);
		glDeleteTextures(2, pingpongTextures);
		glDeleteFramebuffers(2, pingpongFramebuffers);
		glDeleteFramebuffers(1, &sceneFramebuffer);
	}

private:
	static void configureColorTexture() {
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	}

	static bool framebufferComplete(const char *name) {
		if (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) {
			return true;
		}
		std::cerr << name << " framebuffer is incomplete" << std::endl;
		return false;
	}

	void drawQuad() const {
		glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	}
};
