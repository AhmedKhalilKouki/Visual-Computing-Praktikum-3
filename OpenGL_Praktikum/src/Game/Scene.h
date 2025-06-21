#pragma once

#include "OpenGLWindow.h"
#include <ShaderProgram.h>
#include <memory>
#include <AssetManager.h>
#include "Transform.h"

class Scene
{
public:
	Scene(OpenGLWindow* window);
	~Scene();

	bool init();
	void shutdown();
	void render(float dt);
	void update(float dt);
	OpenGLWindow* getWindow();

	void onKey(Key key, Action action, Modifier modifier);
	void onMouseMove(MousePosition mouseposition);
	void onMouseButton(MouseButton button, Action action, Modifier modifier);
	void onMouseScroll(double xscroll, double yscroll);
	void onFrameBufferResize(int width, int height);

	// Helper-Function to Draw Cubes
	void drawCube(const glm::mat4& model);
private:
	OpenGLWindow* m_window;
	AssetManager m_assets;
	ShaderProgram* m_shader;
	GLuint vaoID, vboID, iboID;

	Transform* cubeTrans = new Transform();

	// Roboter Transformationen
	Transform robotRoot;
	Transform body;
	Transform head;
	Transform leftUpperArm;
	Transform leftLowerArm;
	Transform rightUpperArm;
	Transform rightLowerArm;
	Transform leftLeg;
	Transform rightLeg;

	Transform lightSourceTransform;
	glm::vec3 lightColor;
};

