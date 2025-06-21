#include "Scene.h"
#include <AssetManager.h>
#include "Cube.h"
#include "Transform.h"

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

		glEnable(GL_DEPTH_TEST);           // Aktiviere den Tiefentest
		glDepthFunc(GL_GREATER);          // Tiefentest-Funktion: größere z-Werte sind "näher"
		glClearDepth(0.0);                // Wert, auf den der Tiefenpuffer gelöscht wird


		//Generate and activate VBO and upload Data
		glGenBuffers(1, &vboID);
		glBindBuffer(GL_ARRAY_BUFFER, vboID);
		glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVert), cubeVert, GL_STATIC_DRAW);

		//Generate and activate VAO
		glGenVertexArrays(1,&vaoID);
		glBindVertexArray(vaoID);

		//describe VBO in the VAO
		glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)0);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)(3 * sizeof(float)));
		glEnableVertexAttribArray(1);

		glGenBuffers(1,&iboID);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, iboID);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(cubeInd), cubeInd, GL_STATIC_DRAW);


		glm::mat4 model = glm::mat4(1.0f);
		m_shader->setUniform("model", model, false);

		// Roboter-Transformationen

		//Body
		body.setScale(glm::vec3(0.5f, 0.8f, 0.3f));
		body.setPosition(glm::vec3(0.0f, 0.0f, 0.0f));

		//Head
		head.setScale(glm::vec3(0.3f));
		head.setPosition(glm::vec3(0.0f, 0.7f, 0.0f));

		// Oberarme und Unterarme
		leftUpperArm.setScale(glm::vec3(0.15f, 0.4f, 0.15f));
		leftUpperArm.setPosition(glm::vec3(-0.63f, 0.3f, 0.0f));

		leftLowerArm.setScale(glm::vec3(1.0f, 0.7f, 0.5f));
		leftLowerArm.setPosition(glm::vec3(0.0f, -0.9f, 0.0f));

		rightUpperArm.setScale(glm::vec3(0.15f, 0.4f, 0.15f));
		rightUpperArm.setPosition(glm::vec3(0.63f, 0.3f, 0.0f));

		rightLowerArm.setScale(glm::vec3(1.0f, 0.7f, 0.5f));
		rightLowerArm.setPosition(glm::vec3(0.0f, -0.9f, 0.0f));

		//Beine
		leftLeg.setScale(glm::vec3(0.2f, 0.5f, 0.2f));
		leftLeg.setPosition(glm::vec3(-0.3f, -0.78f, 0.0f));

		rightLeg.setScale(glm::vec3(0.2f, 0.5f, 0.2f));
		rightLeg.setPosition(glm::vec3(0.3f, -0.78f, 0.0f));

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
	glDrawElements(GL_TRIANGLES, sizeof(cubeInd) / sizeof(int), GL_UNSIGNED_INT, 0);
}

void Scene::render(float dt)
{
	glClearColor(0.0f, 0.0f, 0.0f, 0.1f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_shader->use();
    glBindVertexArray(vaoID);

    glm::mat4 rootMat = robotRoot.getMatrix();

    // Zeitbasierte Winkel
    float time = static_cast<float>(glfwGetTime());
    float swingSpeed = 2.0f;
    float maxSwingAngle = glm::radians(30.0f);
    float swing = sin(time * swingSpeed) * maxSwingAngle;

    float torsoTwistAngle = sin(time * 0.5f) * glm::radians(50.0f);
    float headTwistAngle = -torsoTwistAngle * 1.2f;

    // === Körperrotation ===
    glm::mat4 bodyRotation = glm::rotate(glm::mat4(1.0f), torsoTwistAngle, glm::vec3(0, 1, 0));
    glm::mat4 bodyMat = rootMat * bodyRotation * body.getMatrix();
    drawCube(bodyMat);

    // === Kopfrotation ===
    glm::mat4 headRot = glm::rotate(glm::mat4(1.0f), headTwistAngle, glm::vec3(0, 1, 0));
    drawCube(bodyMat * headRot * head.getMatrix());

    // === Linker Oberarm ===
    glm::vec3 lShoulderPivot = glm::vec3(0.0f, 0.2f, 0.0f);
    glm::mat4 Tl = glm::translate(glm::mat4(1.0f), lShoulderPivot);
    glm::mat4 Rl = glm::rotate(glm::mat4(1.0f), -swing * 0.5f, glm::vec3(1, 0, 0));
    glm::mat4 Tlinv = glm::translate(glm::mat4(1.0f), -lShoulderPivot);
    glm::mat4 lUpperMat = bodyMat * Tl * Rl * Tlinv * leftUpperArm.getMatrix();
    drawCube(lUpperMat);

    // Synchronisierte Unterarmrotation (gleicher Winkel für links und rechts)
    float elbowAngle = static_cast<float>(sin(time * 2.3f) * glm::radians(20.0f));
    glm::mat4 lElbowRot = glm::rotate(glm::mat4(1.0f), elbowAngle, glm::vec3(1, 0, 0));
    drawCube(lUpperMat * lElbowRot * leftLowerArm.getMatrix());

    // === Rechter Oberarm ===
    glm::vec3 rShoulderPivot = glm::vec3(0.0f, 0.2f, 0.0f);
    glm::mat4 Tr = glm::translate(glm::mat4(1.0f), rShoulderPivot);
    glm::mat4 Rr = glm::rotate(glm::mat4(1.0f), swing * 0.5f, glm::vec3(1, 0, 0));
    glm::mat4 Trinv = glm::translate(glm::mat4(1.0f), -rShoulderPivot);
    glm::mat4 rUpperMat = bodyMat * Tr * Rr * Trinv * rightUpperArm.getMatrix();
    drawCube(rUpperMat);

    glm::mat4 rElbowRot = glm::rotate(glm::mat4(1.0f), elbowAngle, glm::vec3(1, 0, 0));
    drawCube(rUpperMat * rElbowRot * rightLowerArm.getMatrix());

    // === Linkes Bein ===
    glm::vec3 lHipPivot = glm::vec3(0.0f, 0.25f, 0.0f);
    glm::mat4 Tlh = glm::translate(glm::mat4(1.0f), lHipPivot);
    glm::mat4 Rlh = glm::rotate(glm::mat4(1.0f), swing, glm::vec3(1, 0, 0));
    glm::mat4 Tlhinv = glm::translate(glm::mat4(1.0f), -lHipPivot);
    glm::mat4 lLegMat = bodyMat * Tlh * Rlh * Tlhinv * leftLeg.getMatrix();
    drawCube(lLegMat);

    // === Rechtes Bein ===
    glm::vec3 rHipPivot = glm::vec3(0.0f, 0.25f, 0.0f);
    glm::mat4 Trh = glm::translate(glm::mat4(1.0f), rHipPivot);
    glm::mat4 Rrh = glm::rotate(glm::mat4(1.0f), -swing, glm::vec3(1, 0, 0));
    glm::mat4 Trhinv = glm::translate(glm::mat4(1.0f), -rHipPivot);
    glm::mat4 rLegMat = bodyMat * Trh * Rrh * Trhinv * rightLeg.getMatrix();
    drawCube(rLegMat);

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

}
void Scene::shutdown()
{

}
