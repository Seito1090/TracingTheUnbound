#pragma once

#include <render/shader.h>
#include <utils/utils.h>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <tiny_gltf.h>

#include <cmath>
#include <iostream>
#include <vector>

// Helper class to render skeleton based on given animation data
struct Skeleton {
	
	GLuint programID;
    GLuint mvpMatrixID;
	GLuint sphereVAO, sphereVBO, sphereEBO;
	int sphereIndexCount = 0;

	void initialize() {
		createSphereMesh(1.0f, 8, 8);

        programID = LoadShadersFromFile(
			"../src/render/shaders/depth.vert",
			"../src/render/shaders/skeleton.frag");
		if (programID == 0)
		{
			std::cerr << "Failed to load shaders." << std::endl;
		}

		mvpMatrixID = glGetUniformLocation(programID, "MVP");
	}

	void createSphereMesh(float radius, int sectorCount, int stackCount) {
		std::vector<GLfloat> vertices;
		std::vector<GLuint> indices;
		
		float x, y, z, xy;                            // vertex position
		float sectorStep = 2 * glm::pi<float>() / sectorCount;
		float stackStep = glm::pi<float>() / stackCount;
		float sectorAngle, stackAngle;

		for (int i = 0; i <= stackCount; ++i) {
			stackAngle = glm::pi<float>() / 2 - i * stackStep;    // from pi/2 to -pi/2
			xy = radius * cosf(stackAngle);           // r * cos(u)
			z = radius * sinf(stackAngle);            // r * sin(u)

			for (int j = 0; j <= sectorCount; ++j) {
				sectorAngle = j * sectorStep;         // from 0 to 2pi
				x = xy * cosf(sectorAngle);           // x = r * cos(u) * cos(v)
				y = xy * sinf(sectorAngle);           // y = r * cos(u) * sin(v)

				vertices.push_back(x);
				vertices.push_back(y);
				vertices.push_back(z);
			}
		}

		for (int i = 0; i < stackCount; ++i) {
			int k1 = i * (sectorCount + 1);
			int k2 = k1 + sectorCount + 1;

			for (int j = 0; j < sectorCount; ++j, ++k1, ++k2) {
				if (i != 0) {
					indices.push_back(k1);
					indices.push_back(k2);
					indices.push_back(k1 + 1);
				}

				if (i != (stackCount - 1)) {
					indices.push_back(k1 + 1);
					indices.push_back(k2);
					indices.push_back(k2 + 1);
				}
			}
		}

		sphereIndexCount = indices.size();

		glGenVertexArrays(1, &sphereVAO);
		glGenBuffers(1, &sphereVBO);
		glGenBuffers(1, &sphereEBO);

		glBindVertexArray(sphereVAO);

		glBindBuffer(GL_ARRAY_BUFFER, sphereVBO);
		glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(GLfloat), vertices.data(), GL_STATIC_DRAW);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sphereEBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);

		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), (GLvoid*)0);
		glEnableVertexAttribArray(0);

		glBindVertexArray(0);
	}

	void renderSphere(const glm::vec3& position, float radius, const glm::mat4& viewProjMatrix) {
		glm::mat4 modelMatrix = glm::mat4(1.0f); 
        modelMatrix = glm::translate(modelMatrix, position);
        modelMatrix = glm::scale(modelMatrix, glm::vec3(radius));

        glm::mat4 mvp = viewProjMatrix * modelMatrix;

		glUseProgram(programID);
		glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);

		glBindVertexArray(sphereVAO);
		glDrawElements(GL_TRIANGLES, sphereIndexCount, GL_UNSIGNED_INT, 0);
		glBindVertexArray(0);
	}

	void renderLine(const glm::vec3& start, const glm::vec3& end, const glm::mat4& viewProjMatrix) {
		glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &viewProjMatrix[0][0]);

		GLfloat vertices[] = { start.x, start.y, start.z, end.x, end.y, end.z };
		GLuint VBO, VAO;
		glGenVertexArrays(1, &VAO);
		glGenBuffers(1, &VBO);

		glBindVertexArray(VAO);
		glBindBuffer(GL_ARRAY_BUFFER, VBO);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), (GLvoid*)0);
		glEnableVertexAttribArray(0);

		glUseProgram(programID);
		glBindVertexArray(VAO);
		glDrawArrays(GL_LINES, 0, 2);

		glBindVertexArray(0);
		glDeleteBuffers(1, &VBO);
		glDeleteVertexArrays(1, &VAO);
	}

	void renderSkeleton(const tinygltf::Model& model, 
        const tinygltf::Skin &skin, 
        const std::vector<glm::mat4> &globalTransforms,
        const glm::mat4& viewProjMatrix) 
    {
        if (skin.joints.size() <= 0) return;

		for (size_t j = 0; j < skin.joints.size(); ++j) {
            int nodeIndex = skin.joints[j];
            const tinygltf::Node &node = model.nodes[nodeIndex];
			if (node.translation.size() >= 0) {
                glm::vec3 jointPosition = 
                    glm::vec3(globalTransforms[nodeIndex][3]);
				renderSphere(jointPosition, 2.0f, viewProjMatrix);

				for (const int childIndex : node.children) {
					const auto& childNode = model.nodes[childIndex];
					glm::vec3 childPosition = 
                        glm::vec3(globalTransforms[childIndex][3]);
					renderLine(jointPosition, childPosition, viewProjMatrix);
				}
			}
		}
	}

	void cleanup() {
		glDeleteVertexArrays(1, &sphereVAO);
		glDeleteBuffers(1, &sphereVBO);
		glDeleteBuffers(1, &sphereEBO);
		glDeleteProgram(programID);
	}
};


