#pragma once

#include <render/shader.h>
#include <utils/utils.h>
#include <glm/gtc/type_ptr.hpp>

#include <cstdlib>
#include <vector>

struct SSAOPass {
	GLuint depthFBO = 0, depthTexture = 0;
	GLuint fbo[2] = { 0, 0 };      // 0: raw AO, 1: blurred AO
	GLuint texture[2] = { 0, 0 };
	GLuint aoProgram = 0, blurProgram = 0;
	std::vector<glm::vec3> kernel;
	int width = 0, height = 0;

	bool initialize() {
		aoProgram = LoadShadersFromFile(
			"../src/render/shaders/fullscreen.vert",
			"../src/render/shaders/ssao.frag");
		blurProgram = LoadShadersFromFile(
			"../src/render/shaders/fullscreen.vert",
			"../src/render/shaders/ssao_blur.frag");
		if (aoProgram == 0 || blurProgram == 0) return false;

		// Random points in a hemisphere, denser near the center
		auto random = [] { return rand() / (float)RAND_MAX; };
		for (int i = 0; i < 32; ++i) {
			glm::vec3 s(random() * 2 - 1, random() * 2 - 1, random());
			float t = i / 32.0f;
			kernel.push_back(glm::normalize(s) * random() * (0.1f + 0.9f * t * t));
		}

		glGenFramebuffers(1, &depthFBO);
		glGenTextures(1, &depthTexture);
		glGenFramebuffers(2, fbo);
		glGenTextures(2, texture);
		return true;
	}

	static void allocate(GLuint tex, GLint internalFormat, GLenum format, int w, int h) {
		glBindTexture(GL_TEXTURE_2D, tex);
		glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, w, h, 0, format, GL_FLOAT, nullptr);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	}

	void resize(int w, int h) {
		if (w == width && h == height) return;
		width = w;
		height = h;

		allocate(depthTexture, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, w, h);
		glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTexture, 0);
		glDrawBuffer(GL_NONE);
		glReadBuffer(GL_NONE);

		for (int i = 0; i < 2; ++i) {
			allocate(texture[i], GL_R8, GL_RED, w, h);
			glBindFramebuffer(GL_FRAMEBUFFER, fbo[i]);
			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture[i], 0);
		}
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
	}

	// Call this, then draw the occluders from the camera
	void beginDepthPass() {
		glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
		glViewport(0, 0, width, height);
		glClear(GL_DEPTH_BUFFER_BIT);
	}

	// Leaves the blurred AO bound on texture unit 5
	void compute(const glm::mat4 &projection, GLuint quadVAO) {
		glDisable(GL_DEPTH_TEST);
		glDisable(GL_CULL_FACE);
		glBindVertexArray(quadVAO);
		glActiveTexture(GL_TEXTURE0);

		glm::mat4 inverseProjection = glm::inverse(projection);
		glBindFramebuffer(GL_FRAMEBUFFER, fbo[0]);
		glUseProgram(aoProgram);
		glBindTexture(GL_TEXTURE_2D, depthTexture);
		glUniform1i(glGetUniformLocation(aoProgram, "depthTexture"), 0);
		glUniformMatrix4fv(glGetUniformLocation(aoProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
		glUniformMatrix4fv(glGetUniformLocation(aoProgram, "inverseProjection"), 1, GL_FALSE, glm::value_ptr(inverseProjection));
		glUniform3fv(glGetUniformLocation(aoProgram, "samples"), (GLsizei)kernel.size(), glm::value_ptr(kernel[0]));
		glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

		glBindFramebuffer(GL_FRAMEBUFFER, fbo[1]);
		glUseProgram(blurProgram);
		glBindTexture(GL_TEXTURE_2D, texture[0]);
		glUniform1i(glGetUniformLocation(blurProgram, "aoInput"), 0);
		glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

		glActiveTexture(GL_TEXTURE5);
		glBindTexture(GL_TEXTURE_2D, texture[1]);
		glActiveTexture(GL_TEXTURE0);
		glBindVertexArray(0);
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_CULL_FACE);
	}

	// Copy the AO image to the screen (shows in shades of red)
	void showDebug() const {
		glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo[1]);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
		glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
	}

	void cleanup() {
		glDeleteProgram(aoProgram);
		glDeleteProgram(blurProgram);
		glDeleteFramebuffers(1, &depthFBO);
		glDeleteTextures(1, &depthTexture);
		glDeleteFramebuffers(2, fbo);
		glDeleteTextures(2, texture);
	}
};
