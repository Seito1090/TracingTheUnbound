#include "../render/shader.h"
#include "../utils/utils.h"
#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>

#include <iostream>

struct Sky {
	glm::vec3 position;		// Position of the box 
	glm::vec3 scale;		// Size of the box in each axis
	
	GLfloat vertex_buffer_data[72] = {	// Vertex definition for a canonical box
		// Front face
		-1.0f, -1.0f, 1.0f, 
		1.0f, -1.0f, 1.0f, 
		1.0f, 1.0f, 1.0f, 
		-1.0f, 1.0f, 1.0f, 
		
		// Back face 
		1.0f, -1.0f, -1.0f, 
		-1.0f, -1.0f, -1.0f, 
		-1.0f, 1.0f, -1.0f, 
		1.0f, 1.0f, -1.0f,
		
		// Left face
		-1.0f, -1.0f, -1.0f, 
		-1.0f, -1.0f, 1.0f, 
		-1.0f, 1.0f, 1.0f, 
		-1.0f, 1.0f, -1.0f, 

		// Right face 
		1.0f, -1.0f, 1.0f, 
		1.0f, -1.0f, -1.0f, 
		1.0f, 1.0f, -1.0f, 
		1.0f, 1.0f, 1.0f,

		// Top face
		-1.0f, 1.0f, 1.0f, 
		1.0f, 1.0f, 1.0f, 
		1.0f, 1.0f, -1.0f, 
		-1.0f, 1.0f, -1.0f, 

		// Bottom face
		-1.0f, -1.0f, -1.0f, 
		1.0f, -1.0f, -1.0f, 
		1.0f, -1.0f, 1.0f, 
		-1.0f, -1.0f, 1.0f, 
	};

	GLfloat color_buffer_data[72] = {
		// Front, red
		1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,

		// Back, yellow
		1.0f, 1.0f, 0.0f,
		1.0f, 1.0f, 0.0f,
		1.0f, 1.0f, 0.0f,
		1.0f, 1.0f, 0.0f,

		// Left, green
		0.0f, 1.0f, 0.0f, 
		0.0f, 1.0f, 0.0f,
		0.0f, 1.0f, 0.0f,
		0.0f, 1.0f, 0.0f,

		// Right, cyan
		0.0f, 1.0f, 1.0f, 
		0.0f, 1.0f, 1.0f, 
		0.0f, 1.0f, 1.0f, 
		0.0f, 1.0f, 1.0f, 

		// Top, blue
		0.0f, 0.0f, 1.0f, 
		0.0f, 0.0f, 1.0f,
		0.0f, 0.0f, 1.0f,
		0.0f, 0.0f, 1.0f,

		// Bottom, magenta
		1.0f, 0.0f, 1.0f,
		1.0f, 0.0f, 1.0f, 
		1.0f, 0.0f, 1.0f, 
		1.0f, 0.0f, 1.0f,  
	};

	GLuint index_buffer_data[36] = {		// 12 triangle faces of a box
		0, 1, 2, 	
		0, 2, 3, 
		
		4, 5, 6, 
		4, 6, 7, 

		8, 9, 10, 
		8, 10, 11, 

		12, 13, 14, 
		12, 14, 15, 

		16, 17, 18, 
		16, 18, 19, 

		20, 21, 22, 
		20, 22, 23, 
	};

	GLfloat uv_buffer_data[48] = {
		// Front 
        0.334f, 0.999f, // right bottom
        0.666f, 0.999f, // left bottom
        0.666f, 0.501f, // left top
        0.334f, 0.501f, // right top 
		
		// Back 
        0.001f, 1.000f,  // 0 1
        0.332f, 1.000f,  // 1 1
        0.332f, 0.501f,  // 1 0
        0.001f, 0.501f,  // 0 0

		// Right	 
		0.669f, 0.499f, 
        1.000f, 0.499f, 
        1.000f, 0.000f,  
        0.669f, 0.000f,

		// Left
        0.334f, 0.500f, 
        0.666f, 0.500f, 
        0.666f, 0.001f,  
        0.334f, 0.001f,

		// Top  
        0.668f, 0.999f, 
        0.998f, 0.999f, 
        0.998f, 0.501f,  
        0.668f, 0.501f,
		
        // Bot
        0.001f, 0.499f, 
        0.333f, 0.499f, 
        0.333f, 0.001f,
        0.001f, 0.001f,  
	};
    
	// OpenGL buffers
	GLuint vertexArrayID; 
	GLuint vertexBufferID; 
	GLuint indexBufferID; 
	GLuint colorBufferID;
	GLuint uvBufferID;
	GLuint textureID;

	// Shader variable IDs
	GLuint mvpMatrixID;
	GLuint textureSamplerID;
	GLuint programID;

    void initialize(glm::vec3 position, glm::vec3 scale, bool debug, char* vertexShader, char* fragmentShader){
		// Define scale of the building geometry
		this->position = position;
		this->scale = scale;

		// Create a vertex array object
		glGenVertexArrays(1, &vertexArrayID);
		glBindVertexArray(vertexArrayID);

		// Create a vertex buffer object to store the vertex data		
		glGenBuffers(1, &vertexBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertex_buffer_data), vertex_buffer_data, GL_STATIC_DRAW);

		// Create a vertex buffer object to store the color data
		glGenBuffers(1, &colorBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, colorBufferID);
		glBufferData(GL_ARRAY_BUFFER, sizeof(color_buffer_data), color_buffer_data, GL_STATIC_DRAW);

		// Create a vertex buffer object to store the UV data
		glGenBuffers(1, &uvBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
		glBufferData(GL_ARRAY_BUFFER, sizeof(uv_buffer_data), uv_buffer_data, GL_STATIC_DRAW);

		// Create an index buffer object to store the index data that defines triangle faces
		glGenBuffers(1, &indexBufferID);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index_buffer_data), index_buffer_data, GL_STATIC_DRAW);

		// Create and compile our GLSL program from the shaders
		programID = LoadShadersFromFile(vertexShader, fragmentShader);
		if (programID == 0)
		{
			std::cerr << "Failed to load shaders." << std::endl;
		}

		// Get a handle for our "MVP" uniform
		mvpMatrixID = glGetUniformLocation(programID, "MVP");;

        // Load the texture 
		const char* skybox_file =  debug ? "../assets/space_cubemap_debug.png" : "../assets/space_cubemap.png";
		textureID = LoadTextureTileBox(skybox_file);

        // Get a handle to texture sampler
        textureSamplerID = glGetUniformLocation(programID, "textureSampler");
	}

	void render(const glm::mat4 &cameraMatrix) {
		const GLboolean cullingEnabled = glIsEnabled(GL_CULL_FACE);
		GLboolean depthWriteEnabled = GL_TRUE;
		glGetBooleanv(GL_DEPTH_WRITEMASK, &depthWriteEnabled);
		glDisable(GL_CULL_FACE);
		glDepthMask(GL_FALSE);

		glUseProgram(programID);
        glBindVertexArray(vertexArrayID);

		glEnableVertexAttribArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);

		glEnableVertexAttribArray(1);
		glBindBuffer(GL_ARRAY_BUFFER, colorBufferID);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, 0);

		glEnableVertexAttribArray(2); 
        glBindBuffer(GL_ARRAY_BUFFER, uvBufferID); 
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, 0);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

		// Model transform 
		glm::mat4 modelMatrix(1.0f);
		modelMatrix = glm::translate(modelMatrix, position);
        modelMatrix = glm::scale(modelMatrix, scale);

		// Set model-view-projection matrix
		glm::mat4 mvp = cameraMatrix * modelMatrix;
		glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);

		// Enable UV buffer and texture sampler
		glActiveTexture(GL_TEXTURE0); 
        glBindTexture(GL_TEXTURE_2D, textureID);
		glUniform1i(textureSamplerID, 0); 

		// Draw the box
		glDrawElements(
			GL_TRIANGLES,      // mode
			36,    			   // number of indices
			GL_UNSIGNED_INT,   // type
			(void*)0           // element array buffer offset
		);

		glDisableVertexAttribArray(0);
		glDisableVertexAttribArray(1);
        glDisableVertexAttribArray(2);
		glBindVertexArray(0);

		glDepthMask(depthWriteEnabled);
		if (cullingEnabled) {
			glEnable(GL_CULL_FACE);
		}
	}

	void update_centerpoint(const glm::vec3 &cameraPosition) {
		position = cameraPosition;
	}

	void cleanup() {
		glDeleteBuffers(1, &vertexBufferID);
		glDeleteBuffers(1, &colorBufferID);
		glDeleteBuffers(1, &indexBufferID);
		glDeleteVertexArrays(1, &vertexArrayID);
		glDeleteBuffers(1, &uvBufferID);
		glDeleteTextures(1, &textureID);
		glDeleteProgram(programID);
	}
}; 

static void uploadUV(Sky &b)
{
    glBindBuffer(GL_ARRAY_BUFFER, b.uvBufferID);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(b.uv_buffer_data), b.uv_buffer_data);
}

void showSkyTextureMenu(Sky &b)
{
    ImGui::SetNextWindowPos(ImVec2(380.0f, 60.0f), ImGuiCond_FirstUseEver);
    ImGui::Begin("Sky texture offsets");

    // ---- Texture atlas offsets ----
    static const char *faceNames[6] = { "front", "back", "right", "left", "top", "bot" };
    static float rect[6][4];   // current: uLeft, uRight, vBottom, vTop
    static float orig[6][4];   // starting values, used for slider ranges
    static bool uvInit = false;

    if (!uvInit)
    {
        for (int f = 0; f < 6; f++)
        {
            int base = f * 8;
            rect[f][0] = b.uv_buffer_data[base + 0];
            rect[f][1] = b.uv_buffer_data[base + 2];
            rect[f][2] = b.uv_buffer_data[base + 1];
            rect[f][3] = b.uv_buffer_data[base + 5];
            for (int i = 0; i < 4; i++) orig[f][i] = rect[f][i];
        }
        uvInit = true;
    }

    if (ImGui::CollapsingHeader("Texture offsets"))
    {
        const float range = 0.15f;
        for (int f = 0; f < 6; f++)
        {
            if (!ImGui::TreeNode(faceNames[f])) continue;
            ImGui::PushID(f);

            bool changed = false;
            changed |= ImGui::SliderFloat("right",   &rect[f][0], orig[f][0] - range, orig[f][0] + range);
            changed |= ImGui::SliderFloat("left",  &rect[f][1], orig[f][1] - range, orig[f][1] + range);
            changed |= ImGui::SliderFloat("bottom", &rect[f][2], orig[f][2] - range, orig[f][2] + range);
            changed |= ImGui::SliderFloat("top",    &rect[f][3], orig[f][3] - range, orig[f][3] + range);

            if (changed)
            {
                int base = f * 8;
                b.uv_buffer_data[base + 0] = b.uv_buffer_data[base + 6] = rect[f][0];
                b.uv_buffer_data[base + 2] = b.uv_buffer_data[base + 4] = rect[f][1];
                b.uv_buffer_data[base + 1] = b.uv_buffer_data[base + 3] = rect[f][2];
                b.uv_buffer_data[base + 5] = b.uv_buffer_data[base + 7] = rect[f][3];
                uploadUV(b);
            }

            ImGui::PopID();
            ImGui::TreePop();
        }
    }
    
    ImGui::End();
}