#pragma once

#include <render/shader.h>
#include <utils/utils.h>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <tiny_gltf.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <map>
#include <string>
#include <vector>

struct Station {
	struct Vertex { glm::vec3 position, normal; glm::vec2 uv; };
	struct Part { GLuint vao, vbo, ebo, texture; GLsizei count; glm::vec4 color; };

	std::vector<Part> parts;
	std::map<int, GLuint> textures;   // one per image, -1 = plain white
	GLuint program = 0;
	glm::vec3 low = glm::vec3(1e30f), high = glm::vec3(-1e30f);
	glm::mat4 normalize = glm::mat4(1.0f); // centers it, largest side = 1
	glm::vec3 boundsHalfExtents = glm::vec3(0.5f);

	bool initialize(const char *path) {
		tinygltf::Model model;
		tinygltf::TinyGLTF loader;
		std::string error, warning;
		if (!loader.LoadBinaryFromFile(&model, &error, &warning, path)) {
			std::cerr << "Could not load " << path << ": " << error << std::endl;
			return false;
		}
		program = LoadShadersFromFile(
			"../src/render/shaders/station.vert",
			"../src/render/shaders/station.frag");
		if (program == 0 || model.scenes.empty()) return false;

		const tinygltf::Scene &scene = model.scenes[std::max(model.defaultScene, 0)];
		for (int node : scene.nodes) addNode(model, node, glm::mat4(1.0f));
		if (parts.empty()) return false;

		glm::vec3 size = high - low;
		float largest = std::max(size.x, std::max(size.y, size.z));
		boundsHalfExtents = size / (2.0f * largest);
		normalize = glm::scale(glm::mat4(1.0f), glm::vec3(1.0f / largest));
		normalize = glm::translate(normalize, -0.5f * (low + high));
		return true;
	}

	bool visibleIn(const glm::mat4 &vp, const glm::mat4 &modelMatrix) const {
		return isVisible(vp, modelMatrix * normalize, glm::vec3(0.0f), boundsHalfExtents);
	}

	// Read component c of element i, whatever the storage type is
	static float read(const tinygltf::Model &m, const tinygltf::Accessor &a, size_t i, int c) {
		const tinygltf::BufferView &view = m.bufferViews[a.bufferView];
		const unsigned char *p = m.buffers[view.buffer].data.data() + view.byteOffset
			+ a.byteOffset + i * a.ByteStride(view)
			+ c * tinygltf::GetComponentSizeInBytes(a.componentType);
		switch (a.componentType) {
			case TINYGLTF_COMPONENT_TYPE_FLOAT: { float v; std::memcpy(&v, p, 4); return v; }
			case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT: { uint32_t v; std::memcpy(&v, p, 4); return (float)v; }
			case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT: { uint16_t v; std::memcpy(&v, p, 2); return a.normalized ? v / 65535.0f : v; }
			case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE: return a.normalized ? *p / 255.0f : *p;
			default: return 0.0f;
		}
	}

	// Walk the node tree and bake each node's transform into its vertices
	void addNode(const tinygltf::Model &m, int index, const glm::mat4 &parent) {
		const tinygltf::Node &node = m.nodes[index];
		glm::mat4 local(1.0f);
		if (node.matrix.size() == 16) {
			local = glm::mat4(glm::make_mat4(node.matrix.data()));
		} else {
			if (node.translation.size() == 3)
				local = glm::translate(local, glm::vec3(glm::make_vec3(node.translation.data())));
			if (node.rotation.size() == 4)
				local *= glm::mat4_cast(glm::quat((float)node.rotation[3], (float)node.rotation[0],
					(float)node.rotation[1], (float)node.rotation[2]));
			if (node.scale.size() == 3)
				local = glm::scale(local, glm::vec3(glm::make_vec3(node.scale.data())));
		}
		glm::mat4 world = parent * local;
		if (node.mesh >= 0)
			for (const tinygltf::Primitive &primitive : m.meshes[node.mesh].primitives)
				addPrimitive(m, primitive, world);
		for (int child : node.children) addNode(m, child, world);
	}

	void addPrimitive(const tinygltf::Model &m, const tinygltf::Primitive &p, const glm::mat4 &world) {
		auto position = p.attributes.find("POSITION");
		if (position == p.attributes.end() || (p.mode != -1 && p.mode != TINYGLTF_MODE_TRIANGLES)) return;
		const tinygltf::Accessor &positions = m.accessors[position->second];
		if (positions.bufferView < 0) return;  // e.g. Draco compressed

		auto normal = p.attributes.find("NORMAL");
		auto uv = p.attributes.find("TEXCOORD_0");
		glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(world)));

		std::vector<Vertex> vertices(positions.count);
		for (size_t i = 0; i < positions.count; ++i) {
			Vertex &v = vertices[i];
			for (int c = 0; c < 3; ++c) v.position[c] = read(m, positions, i, c);
			v.position = glm::vec3(world * glm::vec4(v.position, 1.0f));
			low = glm::min(low, v.position);
			high = glm::max(high, v.position);
			v.normal = glm::vec3(0.0f);
			if (normal != p.attributes.end()) {
				for (int c = 0; c < 3; ++c) v.normal[c] = read(m, m.accessors[normal->second], i, c);
				v.normal = normalMatrix * v.normal;
			}
			v.uv = glm::vec2(0.0f);
			if (uv != p.attributes.end())
				for (int c = 0; c < 2; ++c) v.uv[c] = read(m, m.accessors[uv->second], i, c);
		}

		std::vector<GLuint> indices;
		if (p.indices >= 0) {
			const tinygltf::Accessor &a = m.accessors[p.indices];
			for (size_t i = 0; i < a.count; ++i) indices.push_back((GLuint)read(m, a, i, 0));
		} else {
			for (size_t i = 0; i < positions.count; ++i) indices.push_back((GLuint)i);
		}

		Part part;
		part.count = (GLsizei)indices.size();
		part.color = glm::vec4(1.0f);
		int image = -1;
		if (p.material >= 0) {
			const auto &pbr = m.materials[p.material].pbrMetallicRoughness;
			part.color = glm::vec4(glm::make_vec4(pbr.baseColorFactor.data()));
			if (pbr.baseColorTexture.index >= 0)
				image = m.textures[pbr.baseColorTexture.index].source;
		}
		part.texture = getTexture(m, image);

		glGenVertexArrays(1, &part.vao);
		glBindVertexArray(part.vao);
		glGenBuffers(1, &part.vbo);
		glBindBuffer(GL_ARRAY_BUFFER, part.vbo);
		glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
		glGenBuffers(1, &part.ebo);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, part.ebo);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);
		for (int i = 0; i < 3; ++i) glEnableVertexAttribArray(i);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)offsetof(Vertex, position));
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)offsetof(Vertex, normal));
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)offsetof(Vertex, uv));
		glBindVertexArray(0);
		parts.push_back(part);
	}

	GLuint getTexture(const tinygltf::Model &m, int image) {
		if (image >= 0 && (m.images[image].image.empty() || m.images[image].bits != 8)) image = -1;
		if (textures.count(image)) return textures[image];

		const unsigned char white[4] = { 255, 255, 255, 255 };
		int w = 1, h = 1, components = 4;
		const unsigned char *pixels = white;
		if (image >= 0) {
			w = m.images[image].width;
			h = m.images[image].height;
			components = m.images[image].component;
			pixels = m.images[image].image.data();
		}
		const GLenum formats[4] = { GL_RED, GL_RG, GL_RGB, GL_RGBA };
		GLuint texture;
		glGenTextures(1, &texture);
		glBindTexture(GL_TEXTURE_2D, texture);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, formats[components - 1], GL_UNSIGNED_BYTE, pixels);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
		glGenerateMipmap(GL_TEXTURE_2D);
		return textures[image] = texture;
	}

	void draw(bool textured) {
		GLint colorID = glGetUniformLocation(program, "baseColor");
		for (const Part &part : parts) {
			if (textured) {
				glActiveTexture(GL_TEXTURE0);
				glBindTexture(GL_TEXTURE_2D, part.texture);
				glUniform4fv(colorID, 1, &part.color[0]);
			}
			glBindVertexArray(part.vao);
			glDrawElements(GL_TRIANGLES, part.count, GL_UNSIGNED_INT, nullptr);
		}
		glBindVertexArray(0);
	}

	// For both the shadow pass and the SSAO depth pass
	void renderDepth(const glm::mat4 &viewProjection, const glm::mat4 &modelMatrix,
					 GLuint depthProgram, GLuint depthMVPID) {
		glm::mat4 mvp = viewProjection * modelMatrix * normalize;
		glUseProgram(depthProgram);
		glUniformMatrix4fv(depthMVPID, 1, GL_FALSE, &mvp[0][0]);
		draw(false);
	}

	void render(const glm::mat4 &vp, const glm::mat4 &modelMatrix, const glm::vec3 &lightPosition,
				const glm::mat4 &lightMVP, GLuint shadowTexture) {
		glm::mat4 model = modelMatrix * normalize;
		glUseProgram(program);
		glUniformMatrix4fv(glGetUniformLocation(program, "VP"), 1, GL_FALSE, &vp[0][0]);
		glUniformMatrix4fv(glGetUniformLocation(program, "Model"), 1, GL_FALSE, &model[0][0]);
		glUniformMatrix4fv(glGetUniformLocation(program, "LightMVP"), 1, GL_FALSE, &lightMVP[0][0]);
		glUniform3fv(glGetUniformLocation(program, "lightPosition"), 1, &lightPosition[0]);
		glUniform1i(glGetUniformLocation(program, "colorTexture"), 0);
		glUniform1i(glGetUniformLocation(program, "shadowMap"), 1);
		glUniform1i(glGetUniformLocation(program, "aoTexture"), 5);
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, shadowTexture);
		glDisable(GL_CULL_FACE);   // solar panels are often single sided
		draw(true);
		glEnable(GL_CULL_FACE);
	}

	void cleanup() {
		for (const Part &part : parts) {
			glDeleteVertexArrays(1, &part.vao);
			glDeleteBuffers(1, &part.vbo);
			glDeleteBuffers(1, &part.ebo);
		}
		for (auto &texture : textures) glDeleteTextures(1, &texture.second);
		glDeleteProgram(program);
	}
};
