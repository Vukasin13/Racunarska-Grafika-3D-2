#define _CRT_SECURE_NO_WARNINGS
#include "Util.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cmath>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h" 

#define TINYOBJLOADER_IMPLEMENTATION
#include "Header/tiny_obj_loader.h" 

unsigned int LoadShaders(const char* vertex_file_path, const char* fragment_file_path) {
    std::string vertexCode;
    std::string fragmentCode;
    std::ifstream vShaderFile;
    std::ifstream fShaderFile;

    vShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    fShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);

    try {
        vShaderFile.open(vertex_file_path);
        fShaderFile.open(fragment_file_path);
        std::stringstream vShaderStream, fShaderStream;
        vShaderStream << vShaderFile.rdbuf();
        fShaderStream << fShaderFile.rdbuf();
        vShaderFile.close();
        fShaderFile.close();
        vertexCode = vShaderStream.str();
        fragmentCode = fShaderStream.str();
    }
    catch (std::ifstream::failure& e) {
        std::cout << "ERROR::SHADER::FILE_NOT_SUCCESFULLY_READ: " << e.what() << std::endl;
    }

    const char* vShaderCode = vertexCode.c_str();
    const char* fShaderCode = fragmentCode.c_str();

    unsigned int vertex, fragment;
    vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vShaderCode, NULL);
    glCompileShader(vertex);

    fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fShaderCode, NULL);
    glCompileShader(fragment);

    unsigned int ID = glCreateProgram();
    glAttachShader(ID, vertex);
    glAttachShader(ID, fragment);
    glLinkProgram(ID);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    return ID;
}

unsigned int LoadImageToTexture(const char* path) {
    int w, h, c;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path, &w, &h, &c, 4);
    if (data) {
        unsigned int tex; glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        stbi_image_free(data);
        return tex;
    }
    std::cout << "Texture failed to load: " << path << std::endl;
    return 0;
}

void SetCustomCursor(GLFWwindow* window, const char* path) {
    int w, h, c;
    stbi_set_flip_vertically_on_load(false);
    unsigned char* data = stbi_load(path, &w, &h, &c, 4);
    if (data) {
        GLFWimage img; img.width = w; img.height = h; img.pixels = data;
        GLFWcursor* cursor = glfwCreateCursor(&img, w / 2, h / 2);
        glfwSetCursor(window, cursor);
        stbi_image_free(data);
    }
    stbi_set_flip_vertically_on_load(true);
}

void CreateSphere(std::vector<float>& outVertices, float radius) {
    const int sectors = 16; const int stacks = 16; const float PI = 3.14159265359f;
    for (int i = 0; i < stacks; ++i) {
        float phi1 = PI * float(i) / float(stacks);
        float phi2 = PI * float(i + 1) / float(stacks);
        for (int j = 0; j < sectors; ++j) {
            float theta1 = 2.0f * PI * float(j) / float(sectors);
            float theta2 = 2.0f * PI * float(j + 1) / float(sectors);
            auto pushVert = [&](float theta, float phi) {
                float x = radius * sin(phi) * cos(theta);
                float y = radius * cos(phi);
                float z = radius * sin(phi) * sin(theta);
                outVertices.insert(outVertices.end(), { x, y, z, x / radius, y / radius, z / radius, theta / (2 * PI), phi / PI });
                };
            pushVert(theta1, phi1); pushVert(theta1, phi2); pushVert(theta2, phi1);
            pushVert(theta1, phi2); pushVert(theta2, phi2); pushVert(theta2, phi1);
        }
    }
}

bool LoadOBJWithMaterials(const char* path, const std::string& textureBasePath, std::vector<MaterialGroup>& outGroups) {
    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    std::string warn, err;

    if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, path)) return false;

    std::map<int, std::vector<float>> materialVertices;

    for (size_t s = 0; s < shapes.size(); s++) {
        size_t index_offset = 0;
        for (size_t f = 0; f < shapes[s].mesh.num_face_vertices.size(); f++) {
            int fv = shapes[s].mesh.num_face_vertices[f];
            int matID = shapes[s].mesh.material_ids[f];
            for (size_t v = 0; v < fv; v++) {
                tinyobj::index_t idx = shapes[s].mesh.indices[index_offset + v];
                // Pos
                if (idx.vertex_index >= 0) {
                    materialVertices[matID].push_back(attrib.vertices[3 * idx.vertex_index + 0]);
                    materialVertices[matID].push_back(attrib.vertices[3 * idx.vertex_index + 1]);
                    materialVertices[matID].push_back(attrib.vertices[3 * idx.vertex_index + 2]);
                }
                else { materialVertices[matID].insert(materialVertices[matID].end(), { 0,0,0 }); }
                // Norm
                if (idx.normal_index >= 0) {
                    materialVertices[matID].push_back(attrib.normals[3 * idx.normal_index + 0]);
                    materialVertices[matID].push_back(attrib.normals[3 * idx.normal_index + 1]);
                    materialVertices[matID].push_back(attrib.normals[3 * idx.normal_index + 2]);
                }
                else { materialVertices[matID].insert(materialVertices[matID].end(), { 0,1,0 }); }
                // Tex
                if (idx.texcoord_index >= 0) {
                    materialVertices[matID].push_back(attrib.texcoords[2 * idx.texcoord_index + 0]);
                    materialVertices[matID].push_back(attrib.texcoords[2 * idx.texcoord_index + 1]);
                }
                else { materialVertices[matID].insert(materialVertices[matID].end(), { 0,0 }); }
            }
            index_offset += fv;
        }
    }

    outGroups.clear();
    for (auto& pair : materialVertices) {
        int matID = pair.first;
        MaterialGroup group;
        group.vertices = pair.second;
        group.vertexCount = group.vertices.size() / 8;

        if (matID >= 0 && matID < materials.size()) {
            std::string texName = materials[matID].diffuse_texname;
            if (!texName.empty()) {
                std::string fullPath = textureBasePath + texName;
                group.textureID = LoadImageToTexture(fullPath.c_str());
                if (group.textureID == 0) group.textureID = LoadImageToTexture(texName.c_str());
            }
            else group.textureID = 0;
        }
        else group.textureID = 0;

        glGenVertexArrays(1, &group.VAO); glGenBuffers(1, &group.VBO);
        glBindVertexArray(group.VAO); glBindBuffer(GL_ARRAY_BUFFER, group.VBO);
        glBufferData(GL_ARRAY_BUFFER, group.vertices.size() * sizeof(float), group.vertices.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0); glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float))); glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float))); glEnableVertexAttribArray(2);
        outGroups.push_back(group);
    }
    return true;
}