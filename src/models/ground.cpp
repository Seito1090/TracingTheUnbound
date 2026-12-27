#include "../utils/utils.h"
#include "../render/shader.h"
 
struct Floor {
	GLuint vao = 0;
	GLuint vbo = 0;
	GLuint texture = 0;
	GLuint program = 0;
	GLint vpID = -1;
	GLint centerID = -1;
	GLint textureID = -1;
	GLint lightPositionID = -1;
	GLint lightMVPMatrixID = -1;
	GLint shadowMapID = -1;
	GLuint depthProgram = 0;
	GLint depthVPID = -1;
	GLint depthCenterID = -1;
	GLint aoMapID = -1;

	bool initialize(const char *imagePath) {
		program = LoadShadersFromFile(
			"../src/render/shaders/floor.vert",
			"../src/render/shaders/floor.frag");
		if (program == 0) {
			std::cerr << "Could not load snow ground shaders" << std::endl;
			return false;
		}
		vpID = glGetUniformLocation(program, "VP");
		centerID = glGetUniformLocation(program, "center");
		textureID = glGetUniformLocation(program, "floorTexture");
		lightPositionID = glGetUniformLocation(program, "lightPosition");
		lightMVPMatrixID = glGetUniformLocation(program, "LightMVP");
		shadowMapID = glGetUniformLocation(program, "shadowMap");
		aoMapID = glGetUniformLocation(program, "aoTexture");

		depthProgram = LoadShadersFromFile(
			"../src/render/shaders/floor.vert",
			"../src/render/shaders/depth.frag");
		if (depthProgram == 0) return false;
		depthVPID = glGetUniformLocation(depthProgram, "VP");
		depthCenterID = glGetUniformLocation(depthProgram, "center");

		const GLfloat corners[] = { -1, -1, -1, 1, 1, -1, 1, 1 };
		glGenVertexArrays(1, &vao);
		glBindVertexArray(vao);
		glGenBuffers(1, &vbo);
		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		glBufferData(GL_ARRAY_BUFFER, sizeof(corners), corners, GL_STATIC_DRAW);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
		glBindVertexArray(0);

		int width = 0;
		int height = 0;
		int channels = 0;
		unsigned char *pixels = stbi_load(imagePath, &width, &height, &channels, 3);
		if (!pixels) {
			std::cerr << "Could not load snow texture: " << imagePath << std::endl;
			return false;
		}

		glGenTextures(1, &texture);
		glBindTexture(GL_TEXTURE_2D, texture);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		GLint previousUnpackAlignment = 0;
		glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousUnpackAlignment);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0,
			GL_RGB, GL_UNSIGNED_BYTE, pixels);
		glPixelStorei(GL_UNPACK_ALIGNMENT, previousUnpackAlignment);
		glGenerateMipmap(GL_TEXTURE_2D);
		stbi_image_free(pixels);
		return true;
	}

	void render(
		const glm::mat4& vp,
		const glm::vec3& cameraPos,
		const glm::vec3& lightPosition,
		const glm::mat4& lightMVP,
		GLuint shadowTextureID) {
		glUseProgram(program);
		// in render(), anywhere after glUseProgram(program)
		glUniform1i(aoMapID, 5);
		glUniformMatrix4fv(vpID, 1, GL_FALSE, &vp[0][0]);
		glUniform2f(centerID, cameraPos.x, cameraPos.z);
		glUniform3fv(lightPositionID, 1, &lightPosition[0]);
		glUniformMatrix4fv(lightMVPMatrixID, 1, GL_FALSE, &lightMVP[0][0]);

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, texture);
		glUniform1i(textureID, 0);
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, shadowTextureID);
		glUniform1i(shadowMapID, 1);

		glBindVertexArray(vao);
		glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
		glBindVertexArray(0);
	}

	void renderDepth(const glm::mat4& vp, const glm::vec3& cameraPos) {
		glUseProgram(depthProgram);
		glUniformMatrix4fv(depthVPID, 1, GL_FALSE, &vp[0][0]);
		glUniform2f(depthCenterID, cameraPos.x, cameraPos.z);
		glBindVertexArray(vao);
		glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
		glBindVertexArray(0);
	}

	void cleanup() {
		glDeleteBuffers(1, &vbo);
		glDeleteVertexArrays(1, &vao);
		glDeleteTextures(1, &texture);
		glDeleteProgram(program);
		glDeleteProgram(depthProgram);
	}
};