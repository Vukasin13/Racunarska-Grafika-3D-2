#pragma once

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <string>
#include <glm/glm.hpp>

struct MaterialGroup {
    std::vector<float> vertices;
    int vertexCount;
    unsigned int VAO, VBO;
    unsigned int textureID;
};

unsigned int LoadShaders(const char* vertex_file_path, const char* fragment_file_path);
unsigned int LoadImageToTexture(const char* path);
bool LoadOBJWithMaterials(const char* path, const std::string& textureBasePath, std::vector<MaterialGroup>& outGroups);
void CreateSphere(std::vector<float>& outVertices, float radius);
void SetCustomCursor(GLFWwindow* window, const char* path);