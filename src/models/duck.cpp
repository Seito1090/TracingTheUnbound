#include "../utils/utils.h"

struct DuckModel {
	// Values from the gltf file
	static constexpr std::size_t vertexCount = 2489;
	static constexpr std::size_t indexCount = 12864;
	static constexpr std::size_t normalsOffset = 29868;
	static constexpr std::size_t texcoordsOffset = 59736;
	static constexpr std::size_t indicesOffset = 79648;

	std::vector<glm::vec3> vertices;
	std::vector<glm::vec3> normals;
	std::vector<glm::vec2> texcoords;
	std::vector<GLuint> indices;
	GLuint vertexArrayID;
	GLuint vertexBufferID;
	GLuint normalBufferID;
	GLuint texcoordBufferID;
	GLuint indexBufferID;
	GLuint textureID;
	GLuint programID;
	GLuint detpthProgramID;

	bool loadGeometry(const char *filename) {
		std::ifstream file(filename, std::ios::binary);
		if (!file.is_open()) {
			std::cerr << "Duck is not ducking" << std::endl;
			return false;
		}
		file.seekg(0, std::ios::end);
		std::vector<unsigned char> data(static_cast<std::size_t>(file.tellg()));
		file.seekg(0);
		file.read(reinterpret_cast<char *>(data.data()), data.size());

		vertices.resize(vertexCount);
		normals.resize(vertexCount);
		texcoords.resize(vertexCount);
		indices.resize(indexCount);
		std::memcpy(vertices.data(), data.data(), vertexCount * sizeof(glm::vec3));
		std::memcpy(normals.data(), data.data() + normalsOffset,
			vertexCount * sizeof(glm::vec3));
		std::memcpy(texcoords.data(), data.data() + texcoordsOffset,
			vertexCount * sizeof(glm::vec2));
		for (std::size_t i = 0; i < indexCount; ++i) {
			std::uint16_t index = 0;
			std::memcpy(&index, data.data() + indicesOffset + i * sizeof(index),
				sizeof(index));
			indices[i] = index;
		}
		return true;
	}

	bool initialize(const char *texturePath, GLuint programID, GLuint depthProgramID) {
		// Assign everything 
		this->programID = programID;
		//this->detpthProgramID = depthProgramID;

		// Create a vertex array object.
		glGenVertexArrays(1, &vertexArrayID);
		glBindVertexArray(vertexArrayID);

		// Create a vertex buffer object for positions.
		glGenBuffers(1, &vertexBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec3), vertices.data(), GL_STATIC_DRAW);

		// Create a vertex buffer object for normals.
		glGenBuffers(1, &normalBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
		glBufferData(GL_ARRAY_BUFFER, normals.size() * sizeof(glm::vec3), normals.data(), GL_STATIC_DRAW);

		// Create a vertex buffer object for texture coordinates.
		glGenBuffers(1, &texcoordBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, texcoordBufferID);
		glBufferData(GL_ARRAY_BUFFER, texcoords.size() * sizeof(glm::vec2), texcoords.data(), GL_STATIC_DRAW);

		// Create an index buffer object for triangle faces.
		glGenBuffers(1, &indexBufferID);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);

		// Load the diffuse texture.
		int width = 0;
		int height = 0;
		int channels = 0;
		unsigned char *pixels = stbi_load(
			texturePath,
			&width, &height, &channels, 4
		);
		if (!pixels) {
			std::cerr << "Could not load duck texture" << std::endl;
			return false;
		}
		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
		glGenerateMipmap(GL_TEXTURE_2D);

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

		stbi_image_free(pixels);
		glBindVertexArray(0);

		return true;
	}

	void renderDepth(glm::mat4 matrix, GLuint matrixID) {
		// Render positions for the shadow-map pass.
		glUseProgram(detpthProgramID);
		glBindVertexArray(vertexArrayID);

		glEnableVertexAttribArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
		
		glUniformMatrix4fv(matrixID, 1, GL_FALSE, &matrix[0][0]);
		glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, nullptr);

		glDisableVertexAttribArray(0);
		glBindVertexArray(0);
	}

	void render(glm::mat4 matrix, glm::mat4 lightMatrix,
		GLuint matrixID, GLuint lightMatrixID, GLuint lightPositionID,
		GLuint lightIntensityID, GLuint shadowUniformID, GLuint shadowTextureID,
		GLuint diffuseTextureID, GLuint useTextureID) {
		glUseProgram(programID);
		glBindVertexArray(vertexArrayID);

		glEnableVertexAttribArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
		glVertexAttrib3f(1, 1.0f, 1.0f, 1.0f);

		glEnableVertexAttribArray(2);
		glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 0, 0);
		
		glEnableVertexAttribArray(3);
		glBindBuffer(GL_ARRAY_BUFFER, texcoordBufferID);
		glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, 0, 0);
		
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

		// Set model-view-projection matrices.
		glUniformMatrix4fv(matrixID, 1, GL_FALSE, &matrix[0][0]);
		glUniformMatrix4fv(lightMatrixID, 1, GL_FALSE, &lightMatrix[0][0]);

		// Set light data and textures.
		glUniform3fv(lightPositionID, 1, &lightPosition[0]);
		glUniform3fv(lightIntensityID, 1, &lightIntensity[0]);
		glUniform1i(useTextureID, 1);
		
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, shadowTextureID);
		glUniform1i(shadowUniformID, 0);
		
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, textureID);
		glUniform1i(diffuseTextureID, 1);

		// Draw the duck.
		glDrawElements(
			GL_TRIANGLES,
			static_cast<GLsizei>(indices.size()),
			GL_UNSIGNED_INT,
			nullptr
		);

		glDisableVertexAttribArray(0);
		glDisableVertexAttribArray(2);
		glDisableVertexAttribArray(3);
		glBindVertexArray(0);
	}

	void cleanup() {
		// Release OpenGL resources.
		glDeleteVertexArrays(1, &vertexArrayID);
		glDeleteBuffers(1, &vertexBufferID);
		glDeleteBuffers(1, &normalBufferID);
		glDeleteBuffers(1, &texcoordBufferID);
		glDeleteBuffers(1, &indexBufferID);
		glDeleteTextures(1, &textureID);
	}
};