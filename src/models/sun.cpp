#include "../utils/utils.h"
#include "../render/shader.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

#include <iostream>
#include <vector>

struct Sun {
	static constexpr unsigned int stacks = 24;
	static constexpr unsigned int sectors = 32;

	GLuint vertexArrayID = 0;
	GLuint vertexBufferID = 0;
	GLuint indexBufferID = 0;
	GLuint programID = 0;
	GLsizei indexCount = 0;
	GLint mvpMatrixID = -1;

	bool initialize() {
		programID = LoadShadersFromFile(
			"../src/render/shaders/sun.vert",
			"../src/render/shaders/sun.frag");
		if (programID == 0) {
			std::cerr << "Could not load sun shaders" << std::endl;
			return false;
		}
		mvpMatrixID = glGetUniformLocation(programID, "MVP");

		std::vector<glm::vec3> vertices;
		std::vector<GLuint> indices;
		vertices.reserve((stacks + 1) * (sectors + 1));
		indices.reserve(stacks * sectors * 6);
		const float pi = 3.14159265358979323846f;

		for (unsigned int i = 0; i <= stacks; ++i) {
			const float phi = pi * static_cast<float>(i) / stacks;
			for (unsigned int j = 0; j <= sectors; ++j) {
				const float theta = 2.0f * pi * static_cast<float>(j) / sectors;
				vertices.emplace_back(
					std::sin(phi) * std::cos(theta),
					std::cos(phi),
					std::sin(phi) * std::sin(theta));
			}
		}

		for (unsigned int i = 0; i < stacks; ++i) {
			for (unsigned int j = 0; j < sectors; ++j) {
				const GLuint first = i * (sectors + 1) + j;
				const GLuint second = first + sectors + 1;
				indices.insert(indices.end(), {
					first, first + 1, second,
					second, first + 1, second + 1
				});
			}
		}
		indexCount = static_cast<GLsizei>(indices.size());

		glGenVertexArrays(1, &vertexArrayID);
		glBindVertexArray(vertexArrayID);

		glGenBuffers(1, &vertexBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glBufferData(
			GL_ARRAY_BUFFER,
			vertices.size() * sizeof(glm::vec3),
			vertices.data(),
			GL_STATIC_DRAW);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

		glGenBuffers(1, &indexBufferID);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
		glBufferData(
			GL_ELEMENT_ARRAY_BUFFER,
			indices.size() * sizeof(GLuint),
			indices.data(),
			GL_STATIC_DRAW);

		glBindVertexArray(0);
		return true;
	}

	void render(const glm::mat4& vp, const glm::vec3& lightPosition) {
		glm::mat4 model = glm::translate(glm::mat4(1.0f), lightPosition);
		model = glm::scale(model, glm::vec3(30.0f));
		const glm::mat4 mvp = vp * model;

		glUseProgram(programID);
		glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);
		glBindVertexArray(vertexArrayID);
		glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
		glBindVertexArray(0);
	}

	void cleanup() {
		glDeleteBuffers(1, &indexBufferID);
		glDeleteBuffers(1, &vertexBufferID);
		glDeleteVertexArrays(1, &vertexArrayID);
		glDeleteProgram(programID);
		vertexArrayID = 0;
		vertexBufferID = 0;
		indexBufferID = 0;
		programID = 0;
	}
};