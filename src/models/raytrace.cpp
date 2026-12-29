#pragma once

#include <utils/utils.h>
#include <array>
#include <algorithm>
#include <cstdint>
#include <map>
#include <set>
#include <vector>

// The meshes seen by the rays, simplified so that testing every triangle is affordable.
// capture() records a mesh by intercepting its draw calls: nothing is drawn.
struct TriangleScene {
	struct Triangle { glm::vec3 a, e1, e2, color; };
	// A mesh: its triangles and a sphere around them
	struct Object { size_t first, count; glm::vec3 center; float radius; };

	std::vector<Triangle> triangles, raw;  // simplified, and as captured
	std::vector<Object> objects;
	std::map<GLuint, std::vector<uint8_t>> buffers;  // read once per frame
	glm::vec3 color = glm::vec3(1.0f);
	const std::vector<glm::mat4> *joints = nullptr;  // for skinned meshes

	static TriangleScene *&current() { static TriangleScene *s = nullptr; return s; }

	void begin() { triangles.clear(); objects.clear(); buffers.clear(); }
	void build() {}  // nothing to prepare

	// draw must call renderDepth with an identity view-projection matrix
	template <class Draw>
	void capture(const glm::vec3 &meshColor, Draw draw,
	             const std::vector<glm::mat4> *jointMatrices = nullptr) {
		color = meshColor;
		joints = jointMatrices;
		current() = this;
		auto elements = glad_glDrawElements;
		auto arrays = glad_glDrawArrays;
		glad_glDrawElements = hookElements;
		glad_glDrawArrays = hookArrays;
		raw.clear();
		draw();
		glad_glDrawElements = elements;
		glad_glDrawArrays = arrays;
		simplify();
	}

	static void GLAD_API_PTR hookElements(GLenum mode, GLsizei count, GLenum type, const void *offset) {
		if (mode != GL_TRIANGLES) return;
		GLint ebo = 0;
		glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &ebo);
		const uint8_t *data = current()->buffer(ebo).data() + (size_t)offset;
		std::vector<GLuint> indices(count);
		for (GLsizei i = 0; i < count; ++i) {
			if (type == GL_UNSIGNED_INT) indices[i] = ((const uint32_t *)data)[i];
			else if (type == GL_UNSIGNED_SHORT) indices[i] = ((const uint16_t *)data)[i];
			else indices[i] = data[i];
		}
		current()->add(indices);
	}

	static void GLAD_API_PTR hookArrays(GLenum mode, GLint first, GLsizei count) {
		if (mode != GL_TRIANGLES) return;
		std::vector<GLuint> indices(count);
		for (GLsizei i = 0; i < count; ++i) indices[i] = first + i;
		current()->add(indices);
	}

	const std::vector<uint8_t> &buffer(GLuint id) {
		std::vector<uint8_t> &data = buffers[id];
		if (data.empty()) {
			GLint size = 0;
			glBindBuffer(GL_COPY_READ_BUFFER, id);
			glGetBufferParameteriv(GL_COPY_READ_BUFFER, GL_BUFFER_SIZE, &size);
			data.resize(size);
			glGetBufferSubData(GL_COPY_READ_BUFFER, 0, size, data.data());
		}
		return data;
	}

	// Read one vertex attribute of the bound VAO
	struct Attribute {
		const uint8_t *data = nullptr;
		GLint size = 0, type = 0, normalized = 0, stride = 0;

		glm::vec4 get(GLuint index) const {
			glm::vec4 v(0, 0, 0, 1);
			int bytes = type == GL_UNSIGNED_BYTE ? 1 : type == GL_UNSIGNED_SHORT ? 2 : 4;
			const uint8_t *p = data + (size_t)index * (stride ? stride : size * bytes);
			for (int c = 0; c < size; ++c) {
				if (type == GL_FLOAT) v[c] = ((const float *)p)[c];
				else if (type == GL_UNSIGNED_SHORT)
					v[c] = ((const uint16_t *)p)[c] / (normalized ? 65535.0f : 1.0f);
				else if (type == GL_UNSIGNED_BYTE) v[c] = p[c] / (normalized ? 255.0f : 1.0f);
			}
			return v;
		}
	};

	Attribute attribute(GLuint location) {
		Attribute a;
		GLint vbo = 0;
		void *offset = nullptr;
		glGetVertexAttribiv(location, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &vbo);
		glGetVertexAttribiv(location, GL_VERTEX_ATTRIB_ARRAY_SIZE, &a.size);
		glGetVertexAttribiv(location, GL_VERTEX_ATTRIB_ARRAY_TYPE, &a.type);
		glGetVertexAttribiv(location, GL_VERTEX_ATTRIB_ARRAY_NORMALIZED, &a.normalized);
		glGetVertexAttribiv(location, GL_VERTEX_ATTRIB_ARRAY_STRIDE, &a.stride);
		glGetVertexAttribPointerv(location, GL_VERTEX_ATTRIB_ARRAY_POINTER, &offset);
		if (vbo) a.data = buffer(vbo).data() + (size_t)offset;
		return a;
	}

	void add(const std::vector<GLuint> &indices) {
		GLint program = 0;
		glGetIntegerv(GL_CURRENT_PROGRAM, &program);
		glm::mat4 model(1.0f);  // MVP with identity VP is the model matrix
		glGetUniformfv(program, glGetUniformLocation(program, "MVP"), &model[0][0]);

		Attribute position = attribute(0), joint, weight;
		if (joints) { joint = attribute(3); weight = attribute(4); }
		if (!position.data) return;

		for (size_t i = 0; i + 2 < indices.size(); i += 3) {
			glm::vec3 v[3];
			for (int k = 0; k < 3; ++k) {
				GLuint index = indices[i + k];
				glm::vec4 p(glm::vec3(position.get(index)), 1.0f);
				if (joints) {  // same skinning as the vertex shader
					glm::vec4 j = joint.get(index), w = weight.get(index);
					glm::mat4 skin(0.0f);
					for (int c = 0; c < 4; ++c) skin += w[c] * (*joints)[(int)j[c]];
					p = skin * p;
				}
				v[k] = glm::vec3(model * p);
			}
			raw.push_back({v[0], v[1] - v[0], v[2] - v[0], color});
		}
	}

	// Vertex clustering: snap vertices to a grid, then drop the triangles
	// that collapsed to a line or point, and the duplicates
	void simplify() {
		if (raw.empty()) return;
		const int GRID = 40;  // more cells = more detail, but slower
		glm::vec3 low(1e30f), high(-1e30f);
		for (const Triangle &t : raw) {
			low = glm::min(low, glm::min(t.a, glm::min(t.a + t.e1, t.a + t.e2)));
			high = glm::max(high, glm::max(t.a, glm::max(t.a + t.e1, t.a + t.e2)));
		}
		glm::vec3 size = high - low;
		float cell = std::max(size.x, std::max(size.y, size.z)) / GRID;

		Object object;
		object.first = triangles.size();
		std::set<std::array<int, 3>> seen;
		for (const Triangle &t : raw) {
			const glm::vec3 corners[3] = { t.a, t.a + t.e1, t.a + t.e2 };
			glm::vec3 v[3];
			std::array<int, 3> key;
			for (int k = 0; k < 3; ++k) {
				glm::ivec3 c = glm::ivec3((corners[k] - low) / cell);
				v[k] = low + (glm::vec3(c) + 0.5f) * cell;
				key[k] = c.x + (GRID + 1) * (c.y + (GRID + 1) * c.z);
			}
			if (key[0] == key[1] || key[1] == key[2] || key[0] == key[2]) continue;
			std::sort(key.begin(), key.end());
			if (!seen.insert(key).second) continue;
			triangles.push_back({v[0], v[1] - v[0], v[2] - v[0], t.color});
		}
		object.count = triangles.size() - object.first;
		object.center = 0.5f * (low + high);
		object.radius = 0.5f * glm::length(size) + cell;
		objects.push_back(object);
	}
};
