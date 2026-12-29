#include "utils.h"

GLFWwindow *window = nullptr;
int windowWidth = 1024;
int windowHeight = 768;


float pitch = 0.0f;
float yaw = -90.0f;
float cameraSpeedMult = 2.5f;
float sensitivity = 0.5f;
float frametime = 0.0f;
float lastFrame = 0.0f;
float lastX = 512.0f;
float lastY = 384.0f;
float framerate = 0.0f;
bool firstMouse = true;
bool fastMovement = false;
glm::float32 FoV = 90.0f;
glm::float32 zNear = 0.1f;
glm::float32 zFar = 1000.0f;
bool menuOpen = false;
bool rayTracing = false;
bool showSkeleton = false;
bool playAnimation = true;
float playbackSpeed = 1.0f;


std::vector<Planet> planets;

void updatePlanets(const glm::vec3 &camera) {
    const float cellSize = 200.0f;
    const glm::ivec3 here = glm::ivec3(glm::floor(camera / cellSize + 0.5f));
    static glm::ivec3 previousCell(0);
    static bool hasPreviousCell = false;
    if (hasPreviousCell && here == previousCell) return;
    previousCell = here;
    hasPreviousCell = true;

    const auto random01 = [](const glm::ivec3 &cell, uint32_t salt) {
        uint32_t hash = static_cast<uint32_t>(cell.x) * 73856093u
            ^ static_cast<uint32_t>(cell.y) * 19349663u
            ^ static_cast<uint32_t>(cell.z) * 83492791u
            ^ salt * 2654435761u;
        hash = (hash ^ (hash >> 16)) * 0x45d9f3bu;
        hash = (hash ^ (hash >> 16)) * 0x45d9f3bu;
        return static_cast<float>((hash ^ (hash >> 16)) >> 8) / 16777216.0f;
    };

    planets.clear();
    planets.reserve(125);
    for (int x = -2; x <= 2; ++x) {
        for (int y = -2; y <= 2; ++y) {
            for (int z = -2; z <= 2; ++z) {
                const glm::ivec3 cell = here + glm::ivec3(x, y, z);
                if (cell == glm::ivec3(0)) {
                    planets.push_back({glm::vec3(0.0f, -51.0f, 0.0f), 50.0f, -1});
                    continue;
                }
                if (random01(cell, 0) > 0.3f) continue;

                const float radius = 10.0f + 30.0f * random01(cell, 1);
                const glm::vec3 offset(
                    random01(cell, 2), random01(cell, 3), random01(cell, 4));
                const glm::vec3 center = (glm::vec3(cell) - 0.5f) * cellSize
                    + glm::vec3(radius)
                    + offset * (cellSize - 2.0f * radius);
                const int type = static_cast<int>(random01(cell, 5) * 6.0f);
                planets.push_back({center, radius, type});
            }
        }
    }
    std::sort(planets.begin(), planets.end(), [&](const Planet &a, const Planet &b) {
        return glm::distance(camera, a.center) - a.radius
            < glm::distance(camera, b.center) - b.radius;
    });
}

glm::vec3 heading(0.0f, 0.0f, -1.0f);

glm::mat4 viewMatrix(1.0f);
glm::mat4 projectionMatrix = glm::perspective(glm::radians(FoV), (float)windowWidth / windowHeight, zNear, zFar);
glm::vec3 cameraPosition(0.0f, 0.0f, -4.0f);
glm::vec3 cameraUp(0.0f, 1.0f, 0.0f);
glm::vec3 cameraFront = computeLookingDirection(pitch, yaw);

// This function retrieves and stores the depth map of the default frame buffer 
// or a particular frame buffer (indicated by FBO ID) to a PNG image.
void saveDepthTexture(GLuint fbo, std::string filename) {
    int width = shadowMapWidth;
    int height = shadowMapHeight;
	if (shadowMapWidth == 0 || shadowMapHeight == 0) {
		width = windowWidth;
		height = windowHeight;
	}
    int channels = 3; 
    
    std::vector<float> depth(width * height);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glReadBuffer(GL_DEPTH_COMPONENT);
    glReadPixels(0, 0, width, height, GL_DEPTH_COMPONENT, GL_FLOAT, depth.data());
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    std::vector<unsigned char> img(width * height * 3);
    for (int i = 0; i < width * height; ++i) img[3*i] = img[3*i+1] = img[3*i+2] = depth[i] * 255;

    stbi_write_png(filename.c_str(), width, height, channels, img.data(), width * channels);
}

// Yaw is already applied to heading (see input.cpp)
glm::vec3 computeLookingDirection(float pitch, float yaw){
    return glm::normalize(heading * cos(glm::radians(pitch))
                        + cameraUp * sin(glm::radians(pitch)));
}

GLuint LoadTextureTileBox(const char *texture_file_path) {
    int w, h, channels;
    uint8_t* img = stbi_load(texture_file_path, &w, &h, &channels, 3);
    GLuint texture;
    glGenTextures(1, &texture);  
    glBindTexture(GL_TEXTURE_2D, texture);  

    // To tile textures on a box, we set wrapping to repeat
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);	
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    if (img) {
        GLint previousUnpackAlignment;
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousUnpackAlignment);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, img);
        glPixelStorei(GL_UNPACK_ALIGNMENT, previousUnpackAlignment);
        glGenerateMipmap(GL_TEXTURE_2D);
    } else {
        std::cout << "Failed to load texture " << texture_file_path << std::endl;
    }
    stbi_image_free(img);

    return texture;
}

void showMenu(
    glm::vec3& lightPosition,
    float& sensitivity,
    float& cameraSpeedMult,
    float& depthNear,
    float& depthFar 
)    
{
    ImGui::Begin("Settings");
    ImGui::Checkbox("Ray traced mirror", &rayTracing);
    ImGui::SliderFloat("Mouse sensitivity", &sensitivity, 0.01f, 0.1f);
    ImGui::SliderFloat("Move speed", &cameraSpeedMult, 0.5f, 20.0f);
    if (ImGui::SliderFloat3(
        "Sun position", &lightPosition.x, -1000.0f, 1000.0f)) {
        const float lightDistance = glm::length(lightPosition);
    }
    ImGui::SliderFloat(
        "Shadow near",
        &depthNear,
        0.1f,
        std::min(2000.0f, depthFar - 0.1f),
        "%.1f");
    ImGui::SliderFloat(
        "Shadow far",
        &depthFar,
        depthNear + 0.1f,
        5000.0f,
        "%.1f");
    ImGui::End();
}

void showStats(glm::vec3& cameraPosition,
    float& FoV,
    float& pitch,
    float& yaw,
    float& framerate, 
    float& frametime) 
{
    ImGui::Begin("Information and performance");

    ImGui::Text("FPS: %.1f  Frame time: %.6f", framerate, frametime);
    ImGui::Text("FoV: %.0f", FoV);
    ImGui::Text("Position: %.2f, %.2f, %.2f",
                cameraPosition.x, cameraPosition.y, cameraPosition.z);
    ImGui::Text("Yaw: %.1f  Pitch: %.1f", yaw, pitch);
    ImGui::End();
}

 
// Returns false only if an object cannot be seen.
// vp          = projection * view
// center      = center of the object in world space
// halfExtents = half of the object size on each axis
bool isVisible(const glm::mat4& vp, const glm::vec3& center, const glm::vec3& halfExtents) {
    // Transpose to access the rows as m[i]
    const glm::mat4 m = glm::transpose(vp);
 
    // Six planes
    const glm::vec4 planes[6] = {
        m[3] + m[0], m[3] - m[0],   // left, right
        m[3] + m[1], m[3] - m[1],   // bottom, top
        m[3] + m[2], m[3] - m[2]    // near, far
    };
 
    for (const glm::vec4& plane : planes) {
        const glm::vec3 normal(plane);
        const float radius = glm::dot(glm::abs(normal), halfExtents);
 
        if (glm::dot(normal, center) + plane.w + radius < 0.0f)
            return false;   // entirely behind this plane
    }
    return true;
}