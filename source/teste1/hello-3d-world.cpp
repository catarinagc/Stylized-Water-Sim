////////////////////////////////////////////////////////////////////////////////
//
// A "Hello 3D World" of Modern OpenGL.
//
// Copyright (c) 2013-24 by Carlos Martinho
//
// INTRODUCES:
// VIEW PIPELINE, UNIFORM BUFFER OBJECTS, mglCamera.hpp
//
////////////////////////////////////////////////////////////////////////////////

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/transform.hpp>
#include <memory>
#include <iostream>
#include "../mgl/mgl.hpp"
#include <sstream>

////////////////////////////////////////////////////////////////////////// MYAPP

class MyApp : public mgl::App {
public:
    void initCallback(GLFWwindow* win) override;
    void displayCallback(GLFWwindow* win, double elapsed) override;
    void windowCloseCallback(GLFWwindow* win) override;
    void windowSizeCallback(GLFWwindow* win, int width, int height) override;
    void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);
    void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    void cursorCallback(GLFWwindow* window, double xpos, double ypos);

private:
    const GLuint POSITION = 0, COLOR = 1, UBO_BP = 0;
    const glm::mat4 I = glm::mat4(1.0f); //Identity 4x4 matrix
    glm::vec3 projectionToSphere(float xpos, float ypos, int width, int height);
    void createMeshes();
    void createShaderProgram();
    void createSkyboxShaderProgram();
    void createWaterShaderProgram();
    void drawScene();
    void drawNode(mgl::SceneNode* node);
    void updateProjections();
    void drawSkybox();
    void drawWater();
    void drawIslandORCube(bool drawIsland);
    mgl::Mesh* createMesh(const std::string& mesh_dir, const std::string& mesh_file);
    bool isMouseClicked = false;
    bool justClicked = false;
    bool moveRight = false;
    bool moveLeft = false;
    bool isNormalMapActive = true;
    bool isIslandActive = true;
    bool isMKeyPressed = false;
    GLuint VaoId;
    GLint ModelMatrixId;
    GLint ColorVecId;
    GLint TimeId;
    GLint ActiveNormalMap;
    GLint IslandActive;
    glm::vec3 root5Position = glm::vec3(2.0f, 0.0f, 0.0f);
    glm::vec3 lastMousePos;
    glm::vec3 lookAtTarget = glm::vec3(0.0f, 0.0f, 0.0f);
    glm::vec3 upVector = glm::vec3(0.0f, 1.0f, 0.0f);
    glm::vec3 CameraEye1 = glm::vec3(5.0f, 5.0f, 5.0f);
    glm::vec3 CameraEye2 = glm::vec3(5.0f, 0.0f, 0.0f);
    glm::vec3 curCameEye = CameraEye1;
    std::unique_ptr<mgl::ShaderProgram> Shaders = nullptr;
    mgl::ShaderProgram* ShadersWater;
    std::unique_ptr<mgl::Camera> Camera = nullptr;
    mgl::Mesh* CubeMesh = nullptr;
    mgl::Mesh* SkyMesh = nullptr;
    mgl::Mesh* IslandMesh = nullptr;
    mgl::Mesh* WaterMesh = nullptr;
    mgl::Mesh* HouseMesh = nullptr;
    float ratio;
    mgl::SceneNode* root2;
    mgl::SceneNode* root3;
    mgl::SceneNode* root4;
    mgl::SceneNode* root5;
    mgl::TextureCubeMap cubemap;
    mgl::TextureNormalMap normalMap;
    mgl::DynamicTextureCubeMap currentSceneCubeMap;
    float startTime;
    float currentTime;
    float angleAroundWater = 0.0f;
    float rotationSpeed = 0.05f;
    float orbitRadius = 2.0f;
    int width, height;
};

mgl::Mesh* MyApp::createMesh(const std::string& mesh_dir, const std::string& mesh_file) {
    auto* mesh = new mgl::Mesh();
    mesh->joinIdenticalVertices();
    if (mesh_file == "water.obj") {
        mesh->calculateTangentSpace();
    }
    mesh->create(mesh_dir + mesh_file);
    return mesh;
}

void MyApp::createMeshes() {
    std::string mesh_dir = "../mesh_dir/";

    CubeMesh = createMesh(mesh_dir, "cube.obj");
    SkyMesh = createMesh(mesh_dir, "cube-vt.obj");
    IslandMesh = createMesh(mesh_dir, "island.obj");
    WaterMesh = createMesh(mesh_dir, "water.obj");
    
    root2 = new mgl::SceneNode(IslandMesh, glm::vec4(1.0f, 0.6f, 0.3f, 1.0f));
    root2->SetTransform(glm::translate(glm::vec3(0.0f, -0.05f, 0.0f)));
    root2->SetModelScale(glm::vec3(1.0f));

    root3 = new mgl::SceneNode(WaterMesh, glm::vec4(0.0f, 1.0f, 1.0f, 1.0f));
    root3->SetTransform(glm::translate(glm::vec3(0.0f, 0.0f, 0.0f)));
    root3->SetModelScale(glm::vec3(1.0f, 1.0f, 1.0f));

    root4 = new mgl::SceneNode(SkyMesh, glm::vec4(1.0f, 0.7f, 0.0f, 1.0f));
    root4->SetTransform(glm::translate(glm::vec3(0.0f, 0.0f, 0.0f)));
    root4->SetModelScale(glm::vec3(1.0f));

    root5 = new mgl::SceneNode(SkyMesh, glm::vec4(1.0f, 0.0f, 0.0f, 1.0f));
    root5->SetTransform(glm::translate(root5Position));
    root5->SetModelScale(glm::vec3(0.2f));
}

///////////////////////////////////////////////////////////////////////// SHADER

void MyApp::createShaderProgram() {
    Shaders = std::make_unique<mgl::ShaderProgram>();
    Shaders->addShader(GL_VERTEX_SHADER, "color-vs.glsl");
    Shaders->addShader(GL_FRAGMENT_SHADER, "color-fs.glsl");

    Shaders->addAttribute(mgl::POSITION_ATTRIBUTE, mgl::Mesh::POSITION);
    if (CubeMesh->hasNormals()) {
        Shaders->addAttribute(mgl::NORMAL_ATTRIBUTE, mgl::Mesh::NORMAL);
    }
    Shaders->addUniform(mgl::MODEL_MATRIX);
    Shaders->addUniformBlock(mgl::CAMERA_BLOCK, UBO_BP);
    Shaders->addUniform("ColorVecId");

    Shaders->create();

    ModelMatrixId = Shaders->Uniforms[mgl::MODEL_MATRIX].index;
    ColorVecId = Shaders->Uniforms["ColorVecId"].index;
    
}

void MyApp::createSkyboxShaderProgram() {
    Shaders = std::make_unique<mgl::ShaderProgram>();
    Shaders->addShader(GL_VERTEX_SHADER, "skybox-vs.glsl");
    Shaders->addShader(GL_FRAGMENT_SHADER, "skybox-fs.glsl");

    Shaders->addAttribute(mgl::POSITION_ATTRIBUTE, mgl::Mesh::POSITION);
    Shaders->addUniform(mgl::MODEL_MATRIX);
    Shaders->addUniformBlock(mgl::CAMERA_BLOCK, UBO_BP);

    Shaders->create();

    ModelMatrixId = Shaders->Uniforms[mgl::MODEL_MATRIX].index;
}

void MyApp::createWaterShaderProgram() {
    ShadersWater = new mgl::ShaderProgram();
    ShadersWater->addShader(GL_VERTEX_SHADER, "water-vs.glsl");
    ShadersWater->addShader(GL_FRAGMENT_SHADER, "water-fs.glsl");

    ShadersWater->addAttribute(mgl::POSITION_ATTRIBUTE, mgl::Mesh::POSITION);
    if (WaterMesh->hasNormals()) {
        ShadersWater->addAttribute(mgl::NORMAL_ATTRIBUTE, mgl::Mesh::NORMAL);
    }
    if (WaterMesh->hasTexcoords()) {
        ShadersWater->addAttribute(mgl::TEXCOORD_ATTRIBUTE, mgl::Mesh::TEXCOORD);
    }
    if (WaterMesh->hasTangentsAndBitangents()) {
        ShadersWater->addAttribute(mgl::TANGENT_ATTRIBUTE, mgl::Mesh::TANGENT);
    }

    ShadersWater->addUniform(mgl::MODEL_MATRIX);
    ShadersWater->addUniformBlock(mgl::CAMERA_BLOCK, UBO_BP);
    ShadersWater->addUniform("ColorVecId");
    ShadersWater->addUniform("time");
    ShadersWater->addUniform("activeNormalMap");
    ShadersWater->addUniform("isIslandActive");
    ShadersWater->addUniform("normalMap");
    ShadersWater->addUniform("currentSceneNormalMap");


    ShadersWater->create();

    mgl::TextureInfo normalMapInfo(GL_TEXTURE0, 0, "normalMap", &normalMap, nullptr);
        
    mgl::TextureInfo cubeMapInfo = isIslandActive ?
        mgl::TextureInfo(GL_TEXTURE1, 1, "currentSceneNormalMap", &cubemap, nullptr):
        mgl::TextureInfo(GL_TEXTURE1, 1, "currentSceneNormalMap", &currentSceneCubeMap, nullptr);


    ModelMatrixId = ShadersWater->Uniforms[mgl::MODEL_MATRIX].index;
    ColorVecId = ShadersWater->Uniforms["ColorVecId"].index;
    TimeId = ShadersWater->Uniforms["time"].index;
    ActiveNormalMap = ShadersWater->Uniforms["activeNormalMap"].index;
    IslandActive = ShadersWater->Uniforms["isIslandActive"].index;

    ShadersWater->bind();

    cubeMapInfo.updateShader(ShadersWater);
    normalMapInfo.updateShader(ShadersWater);
}

////////////////////////////////////////////////////////////////////////// SCENE

glm::mat4 ModelMatrix = glm::scale(glm::vec3(1.0f));

// Eye(5,5,5) Center(0,0,0) Up(0,1,0)
glm::mat4 ViewMatrix1 =
glm::lookAt(glm::vec3(5.0f, 5.0f, 5.0f), glm::vec3(0.0f, 0.0f, 0.0f),
    glm::vec3(0.0f, 1.0f, 0.0f));

// Eye(5,0,0) Center(0,0,0) Up(0,1,0)
glm::mat4 ViewMatrix2 =
glm::lookAt(glm::vec3(5.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 0.0f),
    glm::vec3(0.0f, 1.0f, 0.0f));

float zoom = 1.0f;

// Orthographic
glm::mat4 ProjectionMatrix1;

//Perspective
glm::mat4 ProjectionMatrix2;

void MyApp::drawScene() {
    ActiveNormalMap = true;
    currentTime = glfwGetTime() - startTime;

    if (!isIslandActive) {
        glm::mat4 curViewMat = Camera->getViewMatrix();
        glm::mat4 curProjMat = Camera->getProjectionMatrix();

        currentSceneCubeMap.renderDynamicCubemap(curCameEye, ratio, 1024, [this](const glm::mat4& projection, const glm::mat4& view) {
            glViewport(0, 0, 1024, 1024);

            Camera->setProjectionMatrix(projection);
            Camera->setViewMatrix(view);

            Camera->getViewMatrix();
            Camera->getProjectionMatrix();

            drawSkybox();

            drawIslandORCube(isIslandActive);

            Shaders->unbind();
        });

        glViewport(0, 0, width , height);

        Camera->setProjectionMatrix(curProjMat);
        Camera->setViewMatrix(curViewMat);
    }

    drawSkybox();

    drawIslandORCube(isIslandActive);

    //if(!isIslandActive)
    //    currentSceneCubeMap.bind();

    drawWater();

    if (!isIslandActive)
        currentSceneCubeMap.unbind();

    Shaders->unbind();
    cubemap.unbind();
    normalMap.unbind();
}

bool isSky = false;

void MyApp::drawSkybox() {
    isSky = true;
    createSkyboxShaderProgram();
    Shaders->bind();

    cubemap.bind();
    glDepthFunc(GL_LEQUAL);
    glCullFace(GL_FRONT);
    root4->Update();
    drawNode(root4);
    glDepthFunc(GL_LESS);
    glCullFace(GL_BACK);
    isSky = false;
}

void MyApp::drawWater() {
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.0f, 1.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    createWaterShaderProgram();

    glUniform1f(TimeId, currentTime);
    glUniform1f(ActiveNormalMap, isNormalMapActive);
    glUniform1f(IslandActive, isIslandActive);

    root3->Update();
    drawNode(root3);
    glDisable(GL_POLYGON_OFFSET_FILL);
    ShadersWater->unbind();
}

void MyApp::drawIslandORCube(bool drawIsland) {
    createShaderProgram();
    Shaders->bind();
    if (drawIsland) {
        root2->Update();
        drawNode(root2);
    }
    else {
        root5->Update();
        drawNode(root5);
    }
}

void MyApp::drawNode(mgl::SceneNode* node) {
    if (node->GetMesh() != NULL) {
        ModelMatrix = node->GetWorldTransform() * glm::scale(node->GetModelScale());
        glUniformMatrix4fv(ModelMatrixId, 1,GL_FALSE, glm::value_ptr(ModelMatrix));
        if(!isSky)
            glUniform4fv(ColorVecId, 1, glm::value_ptr(node->GetColour()));
        node->Draw();
    }
    for (std::vector<mgl::SceneNode*>::const_iterator i = node->GetChildIteratorStart(); i != node->GetChildIteratorEnd(); ++i) {
        drawNode(*i);
    }
}

////////////////////////////////////////////////////////////////////// CALLBACKS

void MyApp::initCallback(GLFWwindow* win) {
    glfwGetWindowSize(win, &width, &height);
    ratio = ((float)width) / height;
    updateProjections();
    createMeshes();
    Camera = std::make_unique<mgl::Camera>(UBO_BP);
    Camera->setProjectionMatrix(ProjectionMatrix2);
    Camera->setViewMatrix(ViewMatrix1);
    startTime = glfwGetTime();

    normalMap.loadNormalMap("normalMap");

    cubemap.loadCubeMap("skybox/", ".jpg");

    currentSceneCubeMap.initializeDynamicCubemap(1024);
}

void MyApp::scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    float zoomSpeed = 0.5f; // Adjust this value for faster/slower zoom
    float minZoom = 2.0f; // Minimum zoom distance
    float maxZoom = 13.0f; // Maximum zoom distance

    if (Camera->getViewMatrix() == ViewMatrix1) {
        glm::vec3 viewDirection = glm::normalize(lookAtTarget - CameraEye1);
        float newDistance = glm::length(CameraEye1 - lookAtTarget) - yoffset * zoomSpeed;
        newDistance = glm::clamp(newDistance, minZoom, maxZoom);
        CameraEye1 = lookAtTarget - viewDirection * newDistance;
        ViewMatrix1 = glm::lookAt(CameraEye1, lookAtTarget, upVector);
        Camera->setViewMatrix(ViewMatrix1);
        curCameEye = CameraEye1;
    }
    else {
        glm::vec3 viewDirection = glm::normalize(lookAtTarget - CameraEye2);
        float newDistance = glm::length(CameraEye2 - lookAtTarget) - yoffset * zoomSpeed;
        newDistance = glm::clamp(newDistance, minZoom, maxZoom);
        CameraEye2 = lookAtTarget - viewDirection * newDistance;
        ViewMatrix2 = glm::lookAt(CameraEye2, lookAtTarget, upVector);
        Camera->setViewMatrix(ViewMatrix2);
        curCameEye = CameraEye2;
    }
}

void MyApp::keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_P && action == GLFW_PRESS) {
        if (Camera->getProjectionMatrix() == ProjectionMatrix1)
            Camera->setProjectionMatrix(ProjectionMatrix2);
        else
            Camera->setProjectionMatrix(ProjectionMatrix1);
    }
    if (key == GLFW_KEY_C && action == GLFW_PRESS) {
        if (Camera->getViewMatrix() == ViewMatrix1)
            Camera->setViewMatrix(ViewMatrix2);
        else
            Camera->setViewMatrix(ViewMatrix1);
    }
    if (key == GLFW_KEY_N && action == GLFW_PRESS) {
        isNormalMapActive = !isNormalMapActive;
    }
    if (key == GLFW_KEY_B && action == GLFW_PRESS) {
        isIslandActive = !isIslandActive;
    }
    if (key == GLFW_KEY_M && action == GLFW_PRESS) {
        isMKeyPressed = !isMKeyPressed;
    }
}

void MyApp::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        isMouseClicked = true;
        justClicked = true;
    }
    else if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE) {
        isMouseClicked = false;
    }
}

// Arcball rotation
glm::quat computeArcballRotation(glm::vec3 start, glm::vec3 end) {
    if (glm::length(start) < 1e-6f || glm::length(end) < 1e-6f) {
        return glm::quat(1.0f, 0.0f, 0.0f, 0.0f); // No rotation
    }

    glm::vec3 startNormalized = glm::normalize(start);
    glm::vec3 endNormalized = glm::normalize(end);

    glm::vec3 rotationAxis = glm::cross(startNormalized, endNormalized);
    float dotProduct = glm::dot(startNormalized, endNormalized);

    return glm::angleAxis(glm::acos(glm::clamp(dotProduct, -1.0f, 1.0f)), glm::normalize(rotationAxis));
}

void MyApp::cursorCallback(GLFWwindow* window, double xpos, double ypos) {
    if (isMouseClicked) {
        int width, height;
        glfwGetWindowSize(window, &width, &height);

        glm::vec3 currArcball = projectionToSphere(xpos, ypos, width, height);

        if (justClicked) {
            lastMousePos = currArcball;
            justClicked = false;
            return;
        }

        // Calculate rotation based on arcball movement
        glm::quat rotation = computeArcballRotation(currArcball, lastMousePos);
        glm::vec3 cameraPosition;
        glm::mat4 viewMatrix;

        if (Camera->getViewMatrix() == ViewMatrix1) {
            cameraPosition = CameraEye1;
            // Update camera position: rotate around the lookAtTarget
            glm::vec3 direction = cameraPosition - lookAtTarget;
            direction = rotation * direction;
            cameraPosition = direction;

            // Recompute up vector: make sure it aligns properly
            glm::vec3 right = glm::normalize(glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), direction));
            upVector = glm::normalize(glm::cross(direction, right));

            // Update the view matrix
            viewMatrix = glm::lookAt(cameraPosition, lookAtTarget, upVector);
            ViewMatrix1 = viewMatrix;
            CameraEye1 = cameraPosition;
            curCameEye = CameraEye1;
        }
        else {
            cameraPosition = CameraEye2;

            // Update camera position: rotate around the lookAtTarget
            glm::vec3 direction = cameraPosition - lookAtTarget;
            direction = rotation * direction;
            cameraPosition = lookAtTarget + direction;

            // Recompute up vector: make sure it aligns properly
            glm::vec3 right = glm::normalize(glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), direction));
            upVector = glm::normalize(glm::cross(direction, right));

            // Update the view matrix
            viewMatrix = glm::lookAt(cameraPosition, lookAtTarget, upVector);

            ViewMatrix2 = viewMatrix;
            CameraEye2 = cameraPosition;
            curCameEye = CameraEye2;
        }
        Camera->setViewMatrix(viewMatrix);

        lastMousePos = currArcball;
    }
}

glm::vec3 MyApp::projectionToSphere(float xpos, float ypos, int width, int height) {
    float x = (2.0f * xpos) / width - 1.0f;  // Normalize x to [-1, 1]
    float y = 1.0f - (2.0f * ypos) / height; // Normalize y to [-1, 1]
    float z = 0.0f;

    float lengthSquared = x * x + y * y;
    if (lengthSquared <= 1.0f) {
        z = sqrt(1.0f - lengthSquared);  // Point is on the sphere
    }
    else {
        float norm = sqrtf(lengthSquared);
        x /= norm;
        y /= norm;  // Project back to sphere
        z = 0.0f;
    }
    return glm::vec3(x, y, z);
}

void MyApp::windowCloseCallback(GLFWwindow* win) {}

void MyApp::windowSizeCallback(GLFWwindow* win, int winx, int winy) {
    ratio = ((float)winx) / winy;
    height = winy;
    width = winx;
    glViewport(0, 0, winx, winy);
    if (Camera->getProjectionMatrix() == ProjectionMatrix1) {
        updateProjections();
        Camera->setProjectionMatrix(ProjectionMatrix1);
    }
    else {
        updateProjections();
        Camera->setProjectionMatrix(ProjectionMatrix2);
    }
}

void MyApp::updateProjections() {
    if (ratio >= 1.0) {
        ProjectionMatrix1 = glm::ortho(-2.0f * ratio, 2.0f * ratio, -2.0f, 2.0f, 1.0f, 15.0f);
    }
    else {
        ProjectionMatrix1 = glm::ortho(-2.0f, 2.0f, -2.0f / ratio, 2.0f / ratio, 1.0f, 15.0f);
    }
    ProjectionMatrix2 = glm::perspective(glm::radians(30.0f), ratio, 1.0f, 15.0f);
}

void MyApp::displayCallback(GLFWwindow* win, double elapsed) {
    if (isMKeyPressed) {
        angleAroundWater += rotationSpeed;
        float x = orbitRadius * cos(angleAroundWater);
        float y = orbitRadius * sin(angleAroundWater);
        root5->SetTransform(glm::translate(glm::vec3(x, y, 0.0f)));
    }
    drawScene();
}

/////////////////////////////////////////////////////////////////////////// MAIN

int main(int argc, char* argv[]) {
    mgl::Engine& engine = mgl::Engine::getInstance();
    engine.setApp(new MyApp());
    engine.setOpenGL(4, 5);
    engine.setWindow(800, 600, "Hello Modern 3D World", 0, 1);
    engine.init();
    engine.run();
    exit(EXIT_SUCCESS);
}

////////////////////////////////////////////////////////////////////////////////
