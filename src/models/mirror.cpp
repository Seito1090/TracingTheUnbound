#pragma once

#include <render/shader.h>
#include <utils/utils.h>
#include <models/raytrace.cpp>
#include <thread>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

// A flat mirror that reflects the scenery in front of it
struct Mirror {
	static const int W = 240, H = 120, SHADOW_SAMPLES = 2;
	const float SUN_RADIUS = 10.0f;  // bigger = softer shadows
	TriangleScene scene;  // meshes seen by the rays

	const glm::vec3 center = glm::vec3(0.0f, -0.2f, -9.0f);
	const glm::vec3 right = glm::vec3(2.0f, 0.0f, 0.0f);  // half width
	const glm::vec3 up = glm::vec3(0.0f, 1.5f, 0.0f);     // half height
	const glm::vec3 normal = glm::vec3(0.0f, 0.0f, 1.0f);

	GLuint vao = 0, vbo = 0, texture = 0, program = 0;
	std::vector<uint8_t> pixels = std::vector<uint8_t>(W * H * 3);

	bool initialize() {
		program = LoadShadersFromFile(
			"../src/render/shaders/mirror.vert",
			"../src/render/shaders/mirror.frag");
		if (program == 0) return false;

		const glm::vec3 p[4] = { center - right - up, center + right - up,
		                         center - right + up, center + right + up };
		const float data[] = {
			p[0].x, p[0].y, p[0].z, 0, 0,   p[1].x, p[1].y, p[1].z, 1, 0,
			p[2].x, p[2].y, p[2].z, 0, 1,   p[3].x, p[3].y, p[3].z, 1, 1 };
		glGenVertexArrays(1, &vao);
		glBindVertexArray(vao);
		glGenBuffers(1, &vbo);
		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		glBufferData(GL_ARRAY_BUFFER, sizeof(data), data, GL_STATIC_DRAW);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), nullptr);
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float),
			reinterpret_cast<void *>(3 * sizeof(float)));
		glBindVertexArray(0);

		glGenTextures(1, &texture);
		glBindTexture(GL_TEXTURE_2D, texture);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, W, H, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		return true;
	}

	struct Hit {
		float t = 1e30f;
		glm::vec3 point, normal, color;
	};

	// Small random generator, one state per pixel so threads don't share it
	static float random(uint32_t &state) {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return (state >> 8) / 16777216.0f;
	}

	// One color per planet type: change to match your texture order
	static glm::vec3 albedo(int type) {
		const glm::vec3 colors[6] = {
			{0.75f, 0.63f, 0.50f}, {0.72f, 0.32f, 0.18f}, {0.55f, 0.55f, 0.55f},
			{0.22f, 0.36f, 0.75f}, {0.60f, 0.80f, 0.84f}, {0.80f, 0.50f, 0.15f} };
		return type < 0 ? glm::vec3(0.9f, 0.92f, 0.95f) : colors[type % 6];
	}

	// Ray-sphere: solve t^2 + Bt + C = 0 (the direction has length 1)
	static bool sphereRoots(const glm::vec3 &o, const glm::vec3 &d,
	                        const glm::vec3 &center, float radius,
	                        float &nearRoot, float &farRoot) {
		glm::vec3 m = o - center;
		float B = 2.0f * glm::dot(d, m);
		float C = glm::dot(m, m) - radius * radius;
		float discriminant = B * B - 4.0f * C;
		if (discriminant < 0.0f) return false;  // the ray misses
		float root = std::sqrt(discriminant);
		nearRoot = (-B - root) / 2.0f;
		farRoot = (-B + root) / 2.0f;
		return true;
	}

	// Ray-triangle: hit the plane, then check the barycentric coordinates
	static bool hitTriangle(const glm::vec3 &o, const glm::vec3 &d,
	                        const TriangleScene::Triangle &tri, float &t) {
		glm::vec3 n = glm::cross(tri.e1, tri.e2);
		float facing = glm::dot(n, d);
		if (std::abs(facing) < 1e-10f) return false;  // parallel to the plane
		t = (glm::dot(n, tri.a) - glm::dot(n, o)) / facing;
		if (t < 0.001f) return false;                 // behind the ray

		glm::vec3 p = o + t * d - tri.a;
		float b = glm::dot(glm::cross(p, tri.e2), n) / glm::dot(n, n);
		float c = glm::dot(glm::cross(tri.e1, p), n) / glm::dot(n, n);
		return b >= 0.0f && c >= 0.0f && b + c <= 1.0f;
	}

	// Closest intersection along the ray. With anyHit, stop at the first one.
	bool intersect(const glm::vec3 &o, const glm::vec3 &d, Hit &hit, bool anyHit) const {
		bool found = false;
		float nearRoot, farRoot;

		for (const Planet &p : planets) {
			if (!sphereRoots(o, d, p.center, p.radius, nearRoot, farRoot)) continue;
			if (nearRoot < 0.001f || nearRoot > hit.t) continue;
			hit.t = nearRoot;
			hit.point = o + d * nearRoot;
			hit.normal = glm::normalize(hit.point - p.center);
			hit.color = albedo(p.type);
			found = true;
			if (anyHit) return true;
		}

		for (const TriangleScene::Object &object : scene.objects) {
			// Skip the whole mesh if the ray misses the sphere around it
			if (!sphereRoots(o, d, object.center, object.radius, nearRoot, farRoot)
				|| farRoot < 0.0f || nearRoot > hit.t) continue;
			for (size_t i = object.first; i < object.first + object.count; ++i) {
				const TriangleScene::Triangle &tri = scene.triangles[i];
				float t;
				if (!hitTriangle(o, d, tri, t) || t > hit.t) continue;
				hit.t = t;
				hit.point = o + d * t;
				hit.normal = glm::normalize(glm::cross(tri.e1, tri.e2));
				if (glm::dot(hit.normal, d) > 0.0f) hit.normal = -hit.normal;
				hit.color = tri.color;
				found = true;
				if (anyHit) return true;
			}
		}
		return found;
	}

	// Phong shading, with shadow rays toward a spherical light
	glm::vec3 shade(const glm::vec3 &direction, const Hit &hit,
	                const glm::vec3 &light, uint32_t &seed) const {
		glm::vec3 origin = hit.point + hit.normal * 0.005f;  // avoid self shadowing
		int visible = 0;
		for (int i = 0; i < SHADOW_SAMPLES; ++i) {
			// A random point inside the sun
			glm::vec3 offset;
			do {
				offset = glm::vec3(random(seed), random(seed), random(seed)) * 2.0f - 1.0f;
			} while (glm::dot(offset, offset) > 1.0f);
			glm::vec3 target = light + offset * SUN_RADIUS;
			Hit blocker;
			if (!intersect(origin, glm::normalize(target - origin), blocker, true)) ++visible;
		}
		float visibility = visible / (float)SHADOW_SAMPLES;

		glm::vec3 L = glm::normalize(light - hit.point);
		float diffuse = std::max(glm::dot(hit.normal, L), 0.0f);
		float specular = std::pow(std::max(glm::dot(glm::reflect(-L, hit.normal), -direction), 0.0f), 32.0f);
		return hit.color * (0.2f + 0.8f * diffuse * visibility) + glm::vec3(0.15f * specular * visibility);
	}

	glm::vec3 trace(const glm::vec3 &o, const glm::vec3 &d,
	                const glm::vec3 &light, uint32_t &seed) const {
		Hit hit;
		if (!intersect(o, d, hit, false)) return glm::vec3(0.02f, 0.02f, 0.06f);  // space
		return shade(d, hit, light, seed);
	}

	void renderRows(int first, int step, const glm::vec3 &eye, const glm::vec3 &light) {
		for (int y = first; y < H; y += step) {
			for (int x = 0; x < W; ++x) {
				glm::vec3 point = center + right * (2.0f * (x + 0.5f) / W - 1.0f)
				                         + up * (2.0f * (y + 0.5f) / H - 1.0f);
				glm::vec3 incoming = glm::normalize(point - eye);
				uint32_t seed = (y * W + x) * 2654435761u | 1u;
				glm::vec3 color = trace(point, incoming - 2.0f * glm::dot(incoming, normal) * normal, light, seed);
				color = glm::clamp(color * 0.95f, 0.0f, 1.0f);
				for (int c = 0; c < 3; ++c)
					pixels[(y * W + x) * 3 + c] = (uint8_t)(color[c] * 255.0f);
			}
		}
	}

	// Ray trace a new image and upload it
	void update(const glm::vec3 &eye, const glm::vec3 &light) {
		if (glm::dot(eye - center, normal) <= 0.0f) return;  // behind the mirror
		int count = std::max(1u, std::thread::hardware_concurrency());
		std::vector<std::thread> threads;
		for (int i = 0; i < count; ++i)
			threads.emplace_back(&Mirror::renderRows, this, i, count, eye, light);
		for (std::thread &t : threads) t.join();

		glBindTexture(GL_TEXTURE_2D, texture);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, W, H, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	}

	void renderDepth(const glm::mat4 &vp, GLuint depthProgram, GLuint depthMVPID) {
		glUseProgram(depthProgram);
		glUniformMatrix4fv(depthMVPID, 1, GL_FALSE, &vp[0][0]);
		glBindVertexArray(vao);
		glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
		glBindVertexArray(0);
	}

	void render(const glm::mat4 &vp) {
		glUseProgram(program);
		glUniformMatrix4fv(glGetUniformLocation(program, "VP"), 1, GL_FALSE, &vp[0][0]);
		glUniform1i(glGetUniformLocation(program, "image"), 0);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, texture);
		glBindVertexArray(vao);
		glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
		glBindVertexArray(0);
	}

	void cleanup() {
		glDeleteBuffers(1, &vbo);
		glDeleteVertexArrays(1, &vao);
		glDeleteTextures(1, &texture);
		glDeleteProgram(program);
	}
};
