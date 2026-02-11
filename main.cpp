#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Util.h"

// SISTEM I RENDERING
const double TARGET_FPS = 75.0;
const double TARGET_FRAME_TIME = 1.0 / TARGET_FPS;
const std::string RES_FOLDER = "res/";
const std::string TEXTURES_FOLDER = "res/";

// OKRUZENJE I SVETLO
const float C_UNIT_SCALE = 5.0f;
const int   MAX_POINT_LIGHTS = 32;
const float C_MAP_SIZE = 20.0f;
const float C_MAP_Y = 0.0f;

// POZICIJA I BOJA SUNCA
glm::vec3 sunPos(0.0f, 1.5f, -10.0f);
glm::vec3 sunColor(1.0f, 0.95f, 0.8f);

// TREVOR
float C_PLAYER_SCALE = 0.24f;
float C_PLAYER_Y_OFFSET = 0.5f;
float C_PLAYER_FIXED_ROT = 0.0f;
const float C_PLAYER_SPEED = 3.0f;

// KAMERA
const float C_CAM_DIST_WALK = 2.5f;
const float C_CAM_HEIGHT_WALK = 1.5f;
const float C_MEASURE_HEIGHT = 10.0f;
const float C_MEASURE_Z_OFFSET = 10.0f;

// KORISNICKI INTERFEJS
const float C_SIG_WIDTH = 250.0f;
const float C_SIG_HEIGHT = 100.0f;
const float C_SIG_MARGIN = 20.0f;

const float C_BTN_SIZE = 80.0f;
const float C_BTN_MARGIN = 20.0f;

const float C_PLATE_WIDTH = 200.0f;
const float C_PLATE_HEIGHT = 60.0f;
const float C_NUM_SIZE = 35.0f;

// PROZOR
GLFWwindow* window;
unsigned int windowWidth, windowHeight;

// LOGICKA STANJA 
bool isMeasuringMode = false;
bool enableDepthTest = true;
bool enableCullFace = true;

// VEKTORI KRETANJA
glm::vec3 cameraPos;
glm::vec3 cameraFront;
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

glm::vec3 walkerPos = glm::vec3(0.0f, 0.0f, 0.0f);
glm::vec3 lastWalkerPos = glm::vec3(0.0f, 0.0f, 0.0f);
float walkerRotation = 0.0f;

// LOGIKA MERENJA
std::vector<glm::vec3> measurePoints;
float measuredDistance = 0.0f;
float walkedDistance = 0.0f;

// TAJMING
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// RESURSI 
std::vector<MaterialGroup> trevorMaterialGroups;
unsigned int numVBO; // Buffer za dinamičke brojeve

void recalculateMeasuredDistance() {
    measuredDistance = 0.0f;
    if (measurePoints.size() < 2) return;
    for (size_t i = 0; i < measurePoints.size() - 1; i++) {
        float rawDist = glm::distance(measurePoints[i], measurePoints[i + 1]);
        measuredDistance += rawDist * C_UNIT_SCALE;
    }
}

glm::vec3 getRayIntersection(const glm::mat4& view, const glm::mat4& proj) {
    double x, y; glfwGetCursorPos(window, &x, &y);
    float ndcX = (2.0f * x) / windowWidth - 1.0f;
    float ndcY = 1.0f - (2.0f * y) / windowHeight;
    glm::vec4 eye = glm::inverse(proj) * glm::vec4(ndcX, ndcY, -1, 1);
    eye = glm::vec4(eye.x, eye.y, -1, 0);
    glm::vec3 world = glm::normalize(glm::vec3(glm::inverse(view) * eye));
    if (world.y >= 0) return glm::vec3(0);
    float t = -(cameraPos.y - C_MAP_Y) / world.y;
    if (t >= 0) return cameraPos + world * t;
    return glm::vec3(0);
}

void renderDigit(int digit, float x, float y, float w, float h, unsigned int uM) {
    float u0 = digit / 10.0f; float u1 = (digit + 1) / 10.0f;
    float v[] = { 0.0f, 1.0f, 0.0f, 0,0,1, u0, 1.0f, 0.0f, 0.0f, 0.0f, 0,0,1, u0, 0.0f, 1.0f, 1.0f, 0.0f, 0,0,1, u1, 1.0f, 1.0f, 0.0f, 0.0f, 0,0,1, u1, 0.0f };
    glBindBuffer(GL_ARRAY_BUFFER, numVBO); glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(v), v);
    glm::mat4 M = glm::mat4(1.0f); M = glm::translate(M, glm::vec3(x, y, 0.0f)); M = glm::scale(M, glm::vec3(w, h, 1.0f));
    glUniformMatrix4fv(uM, 1, GL_FALSE, glm::value_ptr(M)); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void renderNumber(int number, float x, float y, unsigned int uM) {
    std::string s = std::to_string(number);
    float currentX = x; float width = C_NUM_SIZE * 0.7f;
    for (char c : s) { int d = c - '0'; renderDigit(d, currentX, y, width, C_NUM_SIZE, uM); currentX += width * 0.8f; }
}

void toggleMode() {
    isMeasuringMode = !isMeasuringMode;
    if (isMeasuringMode) {
        cameraPos = glm::vec3(0.0f, C_MEASURE_HEIGHT, C_MEASURE_Z_OFFSET);
        glm::vec3 target = glm::vec3(0.0f, 0.0f, 0.0f);
        cameraFront = glm::normalize(target - cameraPos);
        cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);
    }
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
}

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS || action == GLFW_REPEAT) {
        if (key == GLFW_KEY_U) C_PLAYER_SCALE += 0.001f;
        if (key == GLFW_KEY_I) C_PLAYER_SCALE -= 0.001f;
        if (key == GLFW_KEY_O) C_PLAYER_Y_OFFSET += 0.1f;
        if (key == GLFW_KEY_P) C_PLAYER_Y_OFFSET -= 0.1f;
        if (key == GLFW_KEY_N) C_PLAYER_FIXED_ROT += 5.0f;
        if (key == GLFW_KEY_M) C_PLAYER_FIXED_ROT -= 5.0f;
    }
    if (key == GLFW_KEY_R && action == GLFW_PRESS) toggleMode();
    if (key == GLFW_KEY_1 && action == GLFW_PRESS) { enableDepthTest = !enableDepthTest; std::cout << "Depth: " << enableDepthTest << std::endl; }
    if (key == GLFW_KEY_2 && action == GLFW_PRESS) { enableCullFace = !enableCullFace; std::cout << "Cull: " << enableCullFace << std::endl; }
    if (key == GLFW_KEY_C && action == GLFW_PRESS) { measurePoints.clear(); recalculateMeasuredDistance(); }
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) glfwSetWindowShouldClose(window, true);
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        double mx, my; glfwGetCursorPos(window, &mx, &my); float uiY = windowHeight - my;
        float btnX = C_BTN_MARGIN; float btnY = C_BTN_MARGIN;
        if (mx >= btnX && mx <= btnX + C_BTN_SIZE && uiY >= btnY && uiY <= btnY + C_BTN_SIZE) { toggleMode(); return; }
        if (isMeasuringMode) {
            glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
            glm::mat4 proj = glm::perspective(glm::radians(45.0f), (float)windowWidth / windowHeight, 0.1f, 100.0f);
            glm::vec3 p = getRayIntersection(view, proj);
            if (p != glm::vec3(0)) {
                int indexToDelete = -1; float deleteThreshold = 1.0f;
                for (int i = 0; i < measurePoints.size(); ++i) { if (glm::distance(glm::vec2(p.x, p.z), glm::vec2(measurePoints[i].x, measurePoints[i].z)) < deleteThreshold) { indexToDelete = i; break; } }
                if (indexToDelete != -1) { measurePoints.erase(measurePoints.begin() + indexToDelete); recalculateMeasuredDistance(); }
                else { float limit = C_MAP_SIZE / 2.0f; if (p.x >= -limit && p.x <= limit && p.z >= -limit && p.z <= limit) { measurePoints.push_back(p); recalculateMeasuredDistance(); } }
            }
        }
    }
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) { glViewport(0, 0, width, height); windowWidth = width; windowHeight = height; }

int main(void)
{
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWmonitor* primaryMonitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(primaryMonitor);
    windowWidth = mode->width; windowHeight = mode->height;
    window = glfwCreateWindow(windowWidth, windowHeight, "3D Mapa - Fullscreen", primaryMonitor, NULL);
    if (!window) { glfwTerminate(); return 2; }

    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    SetCustomCursor(window, (RES_FOLDER + "compass.png").c_str());

    if (glewInit() != GLEW_OK) return 3;

    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    unsigned int shaderProgram = LoadShaders("basic.vert", "basic.frag");

    unsigned int mapTex = LoadImageToTexture((RES_FOLDER + "GTA.png").c_str());
    unsigned int sigTex = LoadImageToTexture((RES_FOLDER + "potpis2.png").c_str());
    unsigned int walkIconTex = LoadImageToTexture((RES_FOLDER + "walk.png").c_str());
    unsigned int rulerIconTex = LoadImageToTexture((RES_FOLDER + "ruler.png").c_str());
    unsigned int numbersTex = LoadImageToTexture((RES_FOLDER + "numbers.png").c_str());
    unsigned int plateTex = LoadImageToTexture((RES_FOLDER + "plate2.png").c_str());
    bool trevorLoaded = LoadOBJWithMaterials("trevor_gta_5.obj", TEXTURES_FOLDER, trevorMaterialGroups);

    float cubeV[] = {
        -0.5f,-0.5f,-0.5f,  0,0,-1,  0,0,   0.5f,-0.5f,-0.5f,  0,0,-1,  1,0,   0.5f, 0.5f,-0.5f,  0,0,-1,  1,1,   0.5f, 0.5f,-0.5f,  0,0,-1,  1,1,  -0.5f, 0.5f,-0.5f,  0,0,-1,  0,1,  -0.5f,-0.5f,-0.5f,  0,0,-1,  0,0,
        -0.5f,-0.5f, 0.5f,  0,0,1,   0,0,   0.5f,-0.5f, 0.5f,  0,0,1,   1,0,   0.5f, 0.5f, 0.5f,  0,0,1,   1,1,   0.5f, 0.5f, 0.5f,  0,0,1,   1,1,  -0.5f, 0.5f, 0.5f,  0,0,1,   0,1,  -0.5f,-0.5f, 0.5f,  0,0,1,   0,0,
        -0.5f, 0.5f, 0.5f, -1,0,0,   1,0,  -0.5f, 0.5f,-0.5f, -1,0,0,   1,1,  -0.5f,-0.5f,-0.5f, -1,0,0,   0,1,  -0.5f,-0.5f,-0.5f, -1,0,0,   0,1,  -0.5f,-0.5f, 0.5f, -1,0,0,   0,0,  -0.5f, 0.5f, 0.5f, -1,0,0,   1,0,
         0.5f, 0.5f, 0.5f,  1,0,0,   1,0,   0.5f, 0.5f,-0.5f,  1,0,0,   1,1,   0.5f,-0.5f,-0.5f,  1,0,0,   0,1,   0.5f,-0.5f,-0.5f,  1,0,0,   0,1,   0.5f,-0.5f, 0.5f,  1,0,0,   0,0,   0.5f, 0.5f, 0.5f,  1,0,0,   1,0,
        -0.5f,-0.5f,-0.5f,  0,-1,0,  0,1,   0.5f,-0.5f,-0.5f,  0,-1,0,  1,1,   0.5f,-0.5f, 0.5f,  0,-1,0,  1,0,   0.5f,-0.5f, 0.5f,  0,-1,0,  1,0,  -0.5f,-0.5f, 0.5f,  0,-1,0,  0,0,  -0.5f,-0.5f,-0.5f,  0,-1,0,  0,1,
        -0.5f, 0.5f,-0.5f,  0,1,0,   0,1,   0.5f, 0.5f,-0.5f,  0,1,0,   1,1,   0.5f, 0.5f, 0.5f,  0,1,0,   1,0,   0.5f, 0.5f, 0.5f,  0,1,0,   1,0,  -0.5f, 0.5f, 0.5f,  0,1,0,   0,0,  -0.5f, 0.5f,-0.5f,  0,1,0,   0,1
    };
    unsigned int cVAO, cVBO; glGenVertexArrays(1, &cVAO); glGenBuffers(1, &cVBO);
    glBindVertexArray(cVAO); glBindBuffer(GL_ARRAY_BUFFER, cVBO); glBufferData(GL_ARRAY_BUFFER, sizeof(cubeV), cubeV, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * 4, 0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * 4, (void*)(3 * 4)); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * 4, (void*)(6 * 4)); glEnableVertexAttribArray(2);

    float mapV[] = { C_MAP_SIZE / 2,0,C_MAP_SIZE / 2, 0,1,0, 1,1, C_MAP_SIZE / 2,0,-C_MAP_SIZE / 2, 0,1,0, 1,0, -C_MAP_SIZE / 2,0,-C_MAP_SIZE / 2, 0,1,0, 0,0, -C_MAP_SIZE / 2,0,C_MAP_SIZE / 2, 0,1,0, 0,1 };
    unsigned int mapInd[] = { 0,1,3, 1,2,3 }, mVAO, mVBO, mEBO;
    glGenVertexArrays(1, &mVAO); glGenBuffers(1, &mVBO); glGenBuffers(1, &mEBO);
    glBindVertexArray(mVAO); glBindBuffer(GL_ARRAY_BUFFER, mVBO); glBufferData(GL_ARRAY_BUFFER, sizeof(mapV), mapV, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mEBO); glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(mapInd), mapInd, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * 4, 0); glEnableVertexAttribArray(0); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * 4, (void*)(3 * 4)); glEnableVertexAttribArray(1); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * 4, (void*)(6 * 4)); glEnableVertexAttribArray(2);

    unsigned int lVAO, lVBO; glGenVertexArrays(1, &lVAO); glGenBuffers(1, &lVBO);
    glBindVertexArray(lVAO); glBindBuffer(GL_ARRAY_BUFFER, lVBO); glBufferData(GL_ARRAY_BUFFER, 2000 * 8 * 4, 0, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * 4, 0); glEnableVertexAttribArray(0);

    std::vector<float> sphereV; CreateSphere(sphereV, 1.0f);
    unsigned int sVAO, sVBO; glGenVertexArrays(1, &sVAO); glGenBuffers(1, &sVBO);
    glBindVertexArray(sVAO); glBindBuffer(GL_ARRAY_BUFFER, sVBO); glBufferData(GL_ARRAY_BUFFER, sphereV.size() * sizeof(float), sphereV.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * 4, 0); glEnableVertexAttribArray(0); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * 4, (void*)(3 * 4)); glEnableVertexAttribArray(1); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * 4, (void*)(6 * 4)); glEnableVertexAttribArray(2);

    float uiV[] = { 0,1,0, 0,0,1, 0,1,  0,0,0, 0,0,1, 0,0,  1,1,0, 0,0,1, 1,1,  1,0,0, 0,0,1, 1,0 };
    unsigned int uiVAO, uiVBO; glGenVertexArrays(1, &uiVAO); glGenBuffers(1, &uiVBO);
    glBindVertexArray(uiVAO); glBindBuffer(GL_ARRAY_BUFFER, uiVBO); glBufferData(GL_ARRAY_BUFFER, sizeof(uiV), uiV, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * 4, 0); glEnableVertexAttribArray(0); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * 4, (void*)(3 * 4)); glEnableVertexAttribArray(1); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * 4, (void*)(6 * 4)); glEnableVertexAttribArray(2);

    unsigned int nVAO; glGenVertexArrays(1, &nVAO); glGenBuffers(1, &numVBO);
    glBindVertexArray(nVAO); glBindBuffer(GL_ARRAY_BUFFER, numVBO); glBufferData(GL_ARRAY_BUFFER, 20 * 8 * 4, NULL, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * 4, 0); glEnableVertexAttribArray(0); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * 4, (void*)(3 * 4)); glEnableVertexAttribArray(1); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * 4, (void*)(6 * 4)); glEnableVertexAttribArray(2);

    unsigned int uM = glGetUniformLocation(shaderProgram, "uM");
    unsigned int uV = glGetUniformLocation(shaderProgram, "uV");
    unsigned int uP = glGetUniformLocation(shaderProgram, "uP");
    unsigned int uCol = glGetUniformLocation(shaderProgram, "uColor");
    unsigned int uTex = glGetUniformLocation(shaderProgram, "useTex");
    unsigned int uUseLighting = glGetUniformLocation(shaderProgram, "uUseLighting");
    unsigned int uSunPos = glGetUniformLocation(shaderProgram, "uSunPos");
    unsigned int uSunColor = glGetUniformLocation(shaderProgram, "uSunColor");
    unsigned int uViewPos = glGetUniformLocation(shaderProgram, "uViewPos");
    unsigned int uNumPointLights = glGetUniformLocation(shaderProgram, "numPointLights");

    while (!glfwWindowShouldClose(window))
    {
        double frameStartTime = glfwGetTime();
        float curr = (float)frameStartTime; deltaTime = curr - lastFrame; lastFrame = curr;

        if (enableDepthTest) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
        if (enableCullFace) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);

        float limit = C_MAP_SIZE / 2.0f;

        if (isMeasuringMode) {
            float s = 10.0f * deltaTime;
            if (glfwGetKey(window, GLFW_KEY_UP))    cameraPos.z -= s;
            if (glfwGetKey(window, GLFW_KEY_DOWN))  cameraPos.z += s;
            if (glfwGetKey(window, GLFW_KEY_LEFT))  cameraPos.x -= s;
            if (glfwGetKey(window, GLFW_KEY_RIGHT)) cameraPos.x += s;
            cameraPos.x = glm::clamp(cameraPos.x, -limit, limit);
            cameraPos.z = glm::clamp(cameraPos.z, -limit + C_MEASURE_Z_OFFSET, limit + C_MEASURE_Z_OFFSET);
        }
        else {
            float s = C_PLAYER_SPEED * deltaTime;
            if (glfwGetKey(window, GLFW_KEY_W)) { walkerPos.z -= s; walkerRotation = 180.0f; }
            if (glfwGetKey(window, GLFW_KEY_S)) { walkerPos.z += s; walkerRotation = 0.0f; }
            if (glfwGetKey(window, GLFW_KEY_A)) { walkerPos.x -= s; walkerRotation = -90.0f; }
            if (glfwGetKey(window, GLFW_KEY_D)) { walkerPos.x += s; walkerRotation = 90.0f; }
            if (glfwGetKey(window, GLFW_KEY_W) && glfwGetKey(window, GLFW_KEY_A)) walkerRotation = -135;
            if (glfwGetKey(window, GLFW_KEY_W) && glfwGetKey(window, GLFW_KEY_D)) walkerRotation = 135;
            if (glfwGetKey(window, GLFW_KEY_S) && glfwGetKey(window, GLFW_KEY_A)) walkerRotation = -45;
            if (glfwGetKey(window, GLFW_KEY_S) && glfwGetKey(window, GLFW_KEY_D)) walkerRotation = 45;

            float dist = glm::distance(walkerPos, lastWalkerPos);
            if (dist > 0.0f && dist < 5.0f) { walkedDistance += dist * C_UNIT_SCALE; lastWalkerPos = walkerPos; }
            walkerPos.x = glm::clamp(walkerPos.x, -limit + 0.5f, limit - 0.5f);
            walkerPos.z = glm::clamp(walkerPos.z, -limit + 0.5f, limit - 0.5f);
            cameraPos = walkerPos + glm::vec3(0, C_CAM_HEIGHT_WALK, C_CAM_DIST_WALK);
            cameraFront = glm::normalize(walkerPos - cameraPos);
            cameraUp = glm::vec3(0, 1, 0);
        }

        glClearColor(0.078f, 0.239f, 0.419f, 1.0f); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(shaderProgram);
        glUniform3fv(uSunPos, 1, glm::value_ptr(sunPos));
        glUniform3fv(uSunColor, 1, glm::value_ptr(sunColor));
        glUniform3fv(uViewPos, 1, glm::value_ptr(cameraPos));
        glUniform1i(uUseLighting, 1);

        int activeLights = 0;
        if (isMeasuringMode) { activeLights = std::min((int)measurePoints.size(), MAX_POINT_LIGHTS); }
        glUniform1i(uNumPointLights, activeLights);
        for (int i = 0; i < activeLights; i++) {
            std::string base = "pointLights[" + std::to_string(i) + "]";
            glm::vec3 pos = measurePoints[i] + glm::vec3(0.0f, 0.5f, 0.0f);
            glUniform3f(glGetUniformLocation(shaderProgram, (base + ".position").c_str()), pos.x, pos.y, pos.z);
            glUniform3f(glGetUniformLocation(shaderProgram, (base + ".color").c_str()), 1.0f, 0.0f, 0.0f);
            glUniform1f(glGetUniformLocation(shaderProgram, (base + ".constant").c_str()), 1.0f);
            glUniform1f(glGetUniformLocation(shaderProgram, (base + ".linear").c_str()), 0.35f);
            glUniform1f(glGetUniformLocation(shaderProgram, (base + ".quadratic").c_str()), 0.44f);
        }

        glm::mat4 V = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
        glm::mat4 P = glm::perspective(glm::radians(45.0f), (float)windowWidth / windowHeight, 0.1f, 100.0f);
        glUniformMatrix4fv(uV, 1, GL_FALSE, glm::value_ptr(V)); glUniformMatrix4fv(uP, 1, GL_FALSE, glm::value_ptr(P));

        glm::mat4 M = glm::mat4(1.0f); M = glm::translate(M, sunPos); M = glm::scale(M, glm::vec3(0.5f));
        glUniformMatrix4fv(uM, 1, GL_FALSE, glm::value_ptr(M));
        glUniform1i(uUseLighting, 0); glUniform1i(uTex, 0); glUniform4f(uCol, sunColor.r, sunColor.g, sunColor.b, 1.0f);
        glBindVertexArray(cVAO); glDrawArrays(GL_TRIANGLES, 0, 36);
        glUniform1i(uUseLighting, 1);

        M = glm::mat4(1.0f); glUniformMatrix4fv(uM, 1, GL_FALSE, glm::value_ptr(M));
        glUniform1i(uTex, 1); glBindTexture(GL_TEXTURE_2D, mapTex); glBindVertexArray(mVAO); glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        if (!isMeasuringMode) {
            M = glm::mat4(1.0f); M = glm::translate(M, walkerPos + glm::vec3(0, C_PLAYER_Y_OFFSET, 0));
            M = glm::rotate(M, glm::radians(walkerRotation + C_PLAYER_FIXED_ROT), glm::vec3(0, 1, 0));
            M = glm::scale(M, glm::vec3(C_PLAYER_SCALE));
            glUniformMatrix4fv(uM, 1, GL_FALSE, glm::value_ptr(M));
            if (trevorLoaded && !trevorMaterialGroups.empty()) {
                for (auto& group : trevorMaterialGroups) {
                    if (group.textureID > 0) { glUniform1i(uTex, 1); glBindTexture(GL_TEXTURE_2D, group.textureID); }
                    else { glUniform1i(uTex, 0); glUniform4f(uCol, 0.7f, 0.7f, 0.7f, 1); }
                    glBindVertexArray(group.VAO); glDrawArrays(GL_TRIANGLES, 0, group.vertexCount);
                }
            }
            else { glUniform1i(uTex, 0); glUniform4f(uCol, 1, 0, 0, 1); glBindVertexArray(cVAO); glDrawArrays(GL_TRIANGLES, 0, 36); }
        }

        if (isMeasuringMode) {
            glUniform1i(uTex, 0); glUniform1i(uUseLighting, 0);
            if (measurePoints.size() > 1) {
                std::vector<float> ld; for (auto& p : measurePoints) { ld.insert(ld.end(), { p.x, p.y + 0.1f, p.z, 0,1,0, 0,0 }); }
                glBindVertexArray(lVAO); glBindBuffer(GL_ARRAY_BUFFER, lVBO); glBufferSubData(GL_ARRAY_BUFFER, 0, ld.size() * sizeof(float), ld.data());
                M = glm::mat4(1.0f); glUniformMatrix4fv(uM, 1, GL_FALSE, glm::value_ptr(M)); glUniform4f(uCol, 1, 1, 0, 1); glDrawArrays(GL_LINE_STRIP, 0, measurePoints.size());
            }
            glUniform1i(uUseLighting, 1);
            for (auto& p : measurePoints) {
                M = glm::mat4(1.0f); M = glm::translate(M, p + glm::vec3(0, 0.25, 0)); M = glm::scale(M, glm::vec3(0.05, 0.5, 0.05));
                glUniformMatrix4fv(uM, 1, GL_FALSE, glm::value_ptr(M)); glUniform1i(uTex, 0); glUniform4f(uCol, 0.7f, 0.7f, 0.7f, 1); glBindVertexArray(cVAO); glDrawArrays(GL_TRIANGLES, 0, 36);
                M = glm::mat4(1.0f); M = glm::translate(M, p + glm::vec3(0, 0.5, 0)); M = glm::scale(M, glm::vec3(0.15));
                glUniformMatrix4fv(uM, 1, GL_FALSE, glm::value_ptr(M));
                glUniform1i(uUseLighting, 0); glUniform4f(uCol, 1, 0, 0, 1);
                glBindVertexArray(sVAO); glDrawArrays(GL_TRIANGLES, 0, sphereV.size() / 8);
                glUniform1i(uUseLighting, 1);
            }
        }

        glDisable(GL_DEPTH_TEST); glUniform1i(uUseLighting, 0);
        glm::mat4 ortho = glm::ortho(0.0f, (float)windowWidth, 0.0f, (float)windowHeight);
        glUniformMatrix4fv(uP, 1, GL_FALSE, glm::value_ptr(ortho)); glUniformMatrix4fv(uV, 1, GL_FALSE, glm::value_ptr(glm::mat4(1.0f)));

        M = glm::mat4(1.0f); M = glm::translate(M, glm::vec3(windowWidth - C_SIG_WIDTH - C_SIG_MARGIN, C_SIG_MARGIN, 0)); M = glm::scale(M, glm::vec3(C_SIG_WIDTH, C_SIG_HEIGHT, 1));
        glUniformMatrix4fv(uM, 1, GL_FALSE, glm::value_ptr(M)); glUniform1i(uTex, 1); glBindTexture(GL_TEXTURE_2D, sigTex); glBindVertexArray(uiVAO); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

        float btnX = C_BTN_MARGIN; float btnY = C_BTN_MARGIN;
        M = glm::mat4(1.0f); M = glm::translate(M, glm::vec3(btnX, btnY, 0)); M = glm::scale(M, glm::vec3(C_BTN_SIZE));
        glUniformMatrix4fv(uM, 1, GL_FALSE, glm::value_ptr(M)); glBindTexture(GL_TEXTURE_2D, isMeasuringMode ? rulerIconTex : walkIconTex); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

        float plateX = btnX + C_BTN_SIZE + 10.0f; float plateY = btnY + (C_BTN_SIZE - C_PLATE_HEIGHT) / 2.0f;
        M = glm::mat4(1.0f); M = glm::translate(M, glm::vec3(plateX, plateY, 0)); M = glm::scale(M, glm::vec3(C_PLATE_WIDTH, C_PLATE_HEIGHT, 1));
        glUniformMatrix4fv(uM, 1, GL_FALSE, glm::value_ptr(M)); glBindTexture(GL_TEXTURE_2D, plateTex); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

        glBindVertexArray(nVAO); glBindTexture(GL_TEXTURE_2D, numbersTex);
        int val = (int)(isMeasuringMode ? measuredDistance : walkedDistance);
        renderNumber(val, plateX + 20.0f, plateY + (C_PLATE_HEIGHT - C_NUM_SIZE) / 2 + 5, uM);

        glfwSwapBuffers(window); glfwPollEvents();
        while (glfwGetTime() < frameStartTime + TARGET_FRAME_TIME) {}
    }
    glDeleteVertexArrays(1, &cVAO); glDeleteVertexArrays(1, &mVAO); glDeleteVertexArrays(1, &lVAO);
    glDeleteVertexArrays(1, &uiVAO); glDeleteVertexArrays(1, &nVAO); glDeleteVertexArrays(1, &sVAO);
    for (auto& group : trevorMaterialGroups) { glDeleteVertexArrays(1, &group.VAO); glDeleteBuffers(1, &group.VBO); }
    glDeleteProgram(shaderProgram);
    glfwTerminate();
    return 0;
}