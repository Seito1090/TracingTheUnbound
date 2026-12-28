#include "../utils/utils.h"
#include "../render/shader.h"

// The ground, as a planet whose north pole is at y = -1
struct Floor {
    const float radius = 50.0f;
    const glm::vec3 planetCenter = glm::vec3(0.0f, -1.0f - 50.0f, 0.0f);

    GLuint vao = 0, vbo = 0, ebo = 0;
    GLsizei indexCount = 0;
    GLuint texture = 0;
    GLuint program = 0, depthProgram = 0;
    GLint vpID = -1, centerID = -1, textureID = -1;
    GLint lightPositionID = -1, lightMVPMatrixID = -1;
    GLint shadowMapID = -1, aoMapID = -1;
    GLint depthVPID = -1, depthCenterID = -1;

    bool initialize(const char *imagePath) {
        program = LoadShadersFromFile(
            "../src/render/shaders/floor.vert",
            "../src/render/shaders/floor.frag");
        depthProgram = LoadShadersFromFile(
            "../src/render/shaders/floor.vert",
            "../src/render/shaders/depth.frag");
        if (program == 0 || depthProgram == 0) {
            std::cerr << "Could not load snow ground shaders" << std::endl;
            return false;
        }
        vpID = glGetUniformLocation(program, "VP");
        centerID = glGetUniformLocation(program, "planetCenter");
        textureID = glGetUniformLocation(program, "floorTexture");
        lightPositionID = glGetUniformLocation(program, "lightPosition");
        lightMVPMatrixID = glGetUniformLocation(program, "LightMVP");
        shadowMapID = glGetUniformLocation(program, "shadowMap");
        aoMapID = glGetUniformLocation(program, "aoTexture");
        depthVPID = glGetUniformLocation(depthProgram, "VP");
        depthCenterID = glGetUniformLocation(depthProgram, "planetCenter");

        createSphere(128);

        int width = 0, height = 0, channels = 0;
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
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0,
            GL_RGB, GL_UNSIGNED_BYTE, pixels);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glGenerateMipmap(GL_TEXTURE_2D);
        stbi_image_free(pixels);
        return true;
    }

    // Cube sphere: six grids pushed out onto a unit sphere
    void createSphere(int n) {
        std::vector<glm::vec3> vertices;
        std::vector<GLuint> indices;
        const glm::vec3 faces[6] = {
            {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};

        for (const glm::vec3 &normal : faces) {
            glm::vec3 u(normal.y, normal.z, normal.x);
            glm::vec3 v = glm::cross(normal, u);
            GLuint first = (GLuint)vertices.size();
            for (int j = 0; j <= n; ++j)
                for (int i = 0; i <= n; ++i)
                    vertices.push_back(glm::normalize(normal
                        + u * (2.0f * i / n - 1.0f) + v * (2.0f * j / n - 1.0f)));
            for (int j = 0; j < n; ++j)
                for (int i = 0; i < n; ++i) {
                    GLuint a = first + j * (n + 1) + i, c = a + n + 1;
                    indices.insert(indices.end(), {a, a + 1, c + 1, a, c + 1, c});
                }
        }
        indexCount = (GLsizei)indices.size();

        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec3),
            vertices.data(), GL_STATIC_DRAW);
        glGenBuffers(1, &ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint),
            indices.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
        glBindVertexArray(0);
    }

    void draw() {
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
    }

    void render(const glm::mat4& vp, const glm::vec3& cameraPos,
                const glm::vec3& lightPosition, const glm::mat4& lightMVP,
                GLuint shadowTextureID) {
        glUseProgram(program);
        glUniformMatrix4fv(vpID, 1, GL_FALSE, &vp[0][0]);
        glUniform4f(centerID, planetCenter.x, planetCenter.y, planetCenter.z, radius);
        glUniform3fv(lightPositionID, 1, &lightPosition[0]);
        glUniformMatrix4fv(lightMVPMatrixID, 1, GL_FALSE, &lightMVP[0][0]);
        glUniform1i(aoMapID, 5);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
        glUniform1i(textureID, 0);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, shadowTextureID);
        glUniform1i(shadowMapID, 1);
        draw();
    }

    void renderDepth(const glm::mat4& vp, const glm::vec3& cameraPos) {
        glUseProgram(depthProgram);
        glUniformMatrix4fv(depthVPID, 1, GL_FALSE, &vp[0][0]);
        glUniform4f(depthCenterID, planetCenter.x, planetCenter.y, planetCenter.z, radius);
        draw();
    }

    void cleanup() {
        glDeleteBuffers(1, &vbo);
        glDeleteBuffers(1, &ebo);
        glDeleteVertexArrays(1, &vao);
        glDeleteTextures(1, &texture);
        glDeleteProgram(program);
        glDeleteProgram(depthProgram);
    }
};
