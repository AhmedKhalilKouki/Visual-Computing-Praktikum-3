#include "Scene.h"
#include <AssetManager.h>
#include "Transform.h"
#include "CubeWithNormals.h" // Use the new cube model with normals

// Static variables to hold window dimensions
static int s_windowWidth = 800;
static int s_windowHeight = 800;

Scene::Scene(OpenGLWindow * window) :
    m_window(window)
{
    assert(window != nullptr);
}

Scene::~Scene()
{}

bool Scene::init()
{
    try
    {
       //Load shader
       m_assets.addShaderProgram("shader", AssetManager::createShaderProgram("assets/shaders/vertex.glsl", "assets/shaders/fragment.glsl"));
       m_shader = m_assets.getShaderProgram("shader");
        m_shader->use();

       // Correctly configure the standard depth test
       glEnable(GL_DEPTH_TEST);
       glDepthFunc(GL_LESS);
       glClearDepth(1.0);

       //Generate and activate VBO and upload Data
       glGenBuffers(1, &vboID);
       glBindBuffer(GL_ARRAY_BUFFER, vboID);
       // Use the new cube data that includes normals
       glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertWithNormals), cubeVertWithNormals, GL_STATIC_DRAW);

       //Generate and activate VAO
       glGenVertexArrays(1,&vaoID);
       glBindVertexArray(vaoID);

       // Configure vertex attributes for the new layout (Position, Normal, Color)
       const GLsizei stride = 9 * sizeof(float);
       // Attribute 0: Vertex Position
       glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
       glEnableVertexAttribArray(0);
       // Attribute 1: Vertex Color
       glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
       glEnableVertexAttribArray(1);
       // Attribute 2: Vertex Normal
       glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
       glEnableVertexAttribArray(2);

       // Note: The Index Buffer Object (IBO) is no longer used and has been removed.

       // Initialize robot part transformations
       body.setScale(glm::vec3(0.5f, 0.8f, 0.3f));
       body.setPosition(glm::vec3(0.0f, 0.0f, 0.0f));
       head.setScale(glm::vec3(0.3f));
       head.setPosition(glm::vec3(0.0f, 0.7f, 0.0f));
       leftUpperArm.setScale(glm::vec3(0.15f, 0.4f, 0.15f));
       leftUpperArm.setPosition(glm::vec3(-0.63f, 0.3f, 0.0f));
       leftLowerArm.setScale(glm::vec3(1.0f, 0.7f, 0.5f));
       leftLowerArm.setPosition(glm::vec3(0.0f, -0.9f, 0.0f));
       rightUpperArm.setScale(glm::vec3(0.15f, 0.4f, 0.15f));
       rightUpperArm.setPosition(glm::vec3(0.63f, 0.3f, 0.0f));
       rightLowerArm.setScale(glm::vec3(1.0f, 0.7f, 0.5f));
       rightLowerArm.setPosition(glm::vec3(0.0f, -0.9f, 0.0f));
       leftLeg.setScale(glm::vec3(0.2f, 0.5f, 0.2f));
       leftLeg.setPosition(glm::vec3(-0.3f, -0.78f, 0.0f));
       rightLeg.setScale(glm::vec3(0.2f, 0.5f, 0.2f));
       rightLeg.setPosition(glm::vec3(0.3f, -0.78f, 0.0f));

       // Initialize the light source's properties
       lightSourceTransform.setScale(glm::vec3(0.2f));
       lightColor = glm::vec3(1.0f, 1.0f, 1.0f);

       std::cout << "Scene initialization done\n";
       return true;
    }
    catch (std::exception& ex)
    {
        throw std::logic_error("Scene initialization failed:\n" + std::string(ex.what()) + "\n");
    }
}

void Scene::drawCube(const glm::mat4& model)
{
    m_shader->setUniform("model", model, false);
    // Use glDrawArrays as the new cube model does not use indices
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

void Scene::render(float dt)
{
    // 1. Clear the color and depth buffers
    glClearColor(0.0f, 0.0f, 0.0f, 0.1f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // 2. Use the shader program and bind the Vertex Array Object
    m_shader->use();
    glBindVertexArray(vaoID);

    // 3. Set up camera (view) and projection matrices
    glm::vec3 cameraPos   = glm::vec3(0.0f, 1.0f, 5.0f);
    glm::vec3 cameraTarget = glm::vec3(0.0f, 0.0f, 0.0f);
    glm::vec3 upVector    = glm::vec3(0.0f, 1.0f, 0.0f);
    glm::mat4 view = glm::lookAt(cameraPos, cameraTarget, upVector);
    m_shader->setUniform("view", view, false);

    if (s_windowHeight == 0) s_windowHeight = 1;
    float aspectRatio = static_cast<float>(s_windowWidth) / static_cast<float>(s_windowHeight);
    glm::mat4 projection = glm::perspective(glm::radians(45.0f), aspectRatio, 0.1f, 100.0f);
    m_shader->setUniform("projection", projection, false);

    // 4. Animate the light source and pass all lighting uniforms to the shader
    float lightX = sin(glfwGetTime() * 0.5f) * 1.5f;
    float lightZ = cos(glfwGetTime() * 0.5f) * 1.5f;
    lightSourceTransform.setPosition(glm::vec3(lightX, 1.5f, lightZ));

    m_shader->setUniform("lightPos", lightSourceTransform.getPosition());
    m_shader->setUniform("lightColor", lightColor);
    // The viewPos uniform is no longer needed by the new shaders
    // m_shader->setUniform("viewPos", cameraPos);
    m_shader->setUniform("matSpecular", glm::vec3(0.8f, 0.8f, 0.8f));
    m_shader->setUniform("matShininess", 64.0f);

    // --- 5. Animate and Draw Robot ---
    glm::mat4 rootMat = robotRoot.getMatrix();
    float time = static_cast<float>(glfwGetTime());
    float swingSpeed = 2.0f;
    float maxSwingAngle = glm::radians(30.0f);
    float swing = sin(time * swingSpeed) * maxSwingAngle;
    float torsoTwistAngle = sin(time * 0.5f) * glm::radians(50.0f);
    float headTwistAngle = -torsoTwistAngle * 1.2f;

    // Body
    glm::mat4 bodyRotation = glm::rotate(glm::mat4(1.0f), torsoTwistAngle, glm::vec3(0, 1, 0));
    glm::mat4 bodyMat = rootMat * bodyRotation * body.getMatrix();
    drawCube(bodyMat);

    // Head
    glm::mat4 headRot = glm::rotate(glm::mat4(1.0f), headTwistAngle, glm::vec3(0, 1, 0));
    drawCube(bodyMat * headRot * head.getMatrix());

    // Left Arm
    glm::vec3 lShoulderPivot = glm::vec3(0.0f, 0.2f, 0.0f);
    glm::mat4 Tl = glm::translate(glm::mat4(1.0f), lShoulderPivot);
    glm::mat4 Rl = glm::rotate(glm::mat4(1.0f), -swing * 0.5f, glm::vec3(1, 0, 0));
    glm::mat4 Tlinv = glm::translate(glm::mat4(1.0f), -lShoulderPivot);
    glm::mat4 lUpperMat = bodyMat * Tl * Rl * Tlinv * leftUpperArm.getMatrix();
    drawCube(lUpperMat);

    float elbowAngle = static_cast<float>(sin(time * 2.3f) * glm::radians(20.0f));
    glm::mat4 lElbowRot = glm::rotate(glm::mat4(1.0f), elbowAngle, glm::vec3(1, 0, 0));
    drawCube(lUpperMat * lElbowRot * leftLowerArm.getMatrix());

    // Right Arm
    glm::vec3 rShoulderPivot = glm::vec3(0.0f, 0.2f, 0.0f);
    glm::mat4 Tr = glm::translate(glm::mat4(1.0f), rShoulderPivot);
    glm::mat4 Rr = glm::rotate(glm::mat4(1.0f), swing * 0.5f, glm::vec3(1, 0, 0));
    glm::mat4 Trinv = glm::translate(glm::mat4(1.0f), -rShoulderPivot);
    glm::mat4 rUpperMat = bodyMat * Tr * Rr * Trinv * rightUpperArm.getMatrix();
    drawCube(rUpperMat);

    glm::mat4 rElbowRot = glm::rotate(glm::mat4(1.0f), elbowAngle, glm::vec3(1, 0, 0));
    drawCube(rUpperMat * rElbowRot * rightLowerArm.getMatrix());

    // Left Leg
    glm::vec3 lHipPivot = glm::vec3(0.0f, 0.25f, 0.0f);
    glm::mat4 Tlh = glm::translate(glm::mat4(1.0f), lHipPivot);
    glm::mat4 Rlh = glm::rotate(glm::mat4(1.0f), swing, glm::vec3(1, 0, 0));
    glm::mat4 Tlhinv = glm::translate(glm::mat4(1.0f), -lHipPivot);
    glm::mat4 lLegMat = bodyMat * Tlh * Rlh * Tlhinv * leftLeg.getMatrix();
    drawCube(lLegMat);

    // Right Leg
    glm::vec3 rHipPivot = glm::vec3(0.0f, 0.25f, 0.0f);
    glm::mat4 Trh = glm::translate(glm::mat4(1.0f), rHipPivot);
    glm::mat4 Rrh = glm::rotate(glm::mat4(1.0f), -swing, glm::vec3(1, 0, 0));
    glm::mat4 Trhinv = glm::translate(glm::mat4(1.0f), -rHipPivot);
    glm::mat4 rLegMat = bodyMat * Trh * Rrh * Trhinv * rightLeg.getMatrix();
    drawCube(rLegMat);

    // 6. Draw the cube that represents the light source
    drawCube(lightSourceTransform.getMatrix());

    // 7. Unbind the VAO
    glBindVertexArray(0);
}

void Scene::update(float dt) {

}

OpenGLWindow * Scene::getWindow()
{
    return m_window;
}

void Scene::onKey(Key key, Action action, Modifier modifier)
{

}

void Scene::onMouseMove(MousePosition mouseposition)
{

}

void Scene::onMouseButton(MouseButton button, Action action, Modifier modifier)
{

}

void Scene::onMouseScroll(double xscroll, double yscroll)
{

}

void Scene::onFrameBufferResize(int width, int height)
{
    s_windowWidth = width;
    s_windowHeight = height;
    glViewport(0, 0, width, height);
}

void Scene::shutdown()
{

}