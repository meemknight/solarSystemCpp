#define GLM_ENABLE_EXPERIMENTAL
#include "gameLayer.h"
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>
#include "platformInput.h"
#include "imgui.h"
#include <iostream>
#include <sstream>
#include "imfilebrowser.h"
#include <gl2d/gl2d.h>
#include <platformTools.h>
#include <IconsForkAwesome.h>
#include <imguiTools.h>
#include <gl3d.h>

#include <Windows.h>

gl2d::Renderer2D renderer;
gl3d::Renderer3D renderer3D;


#pragma region gpu
extern "C"
{
	__declspec(dllexport) unsigned long NvOptimusEnablement = 1;
	__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#pragma endregion


struct Planet
{
	gl3d::Entity entity;

	glm::vec3 position = {};
	glm::vec3 velocity = {};
	glm::vec3 acceleration = {};

};

std::vector<Planet> planets;


gl3d::Material earthMaterial;
gl3d::Model earthModel;

void addPlanet(glm::vec3 position, glm::vec3 velocity, glm::vec3 color, float size = 1, bool isEarth = 0)
{

	gl3d::Transform t;
	t.position = position;
	t.scale = glm::vec3(size);

	auto e = renderer3D.createEntity(earthModel, t, false);

	if (isEarth)
	{
		renderer3D.setEntityMeshMaterial(e, 0, earthMaterial);
	}
	else
	{
		auto m = renderer3D.createMaterial(0, {color, 1});
		renderer3D.setEntityMeshMaterial(e, 0, m);
	}

	planets.push_back({e, position, velocity});

}


bool initGame()
{
#pragma region init stuff
	//initializing stuff for the renderer
	gl2d::init();
	renderer.create();

	platform::showMouse(false);

	renderer3D.init(1, 1, RESOURCES_PATH "BRDFintegrationMap.png");

	renderer3D.skyBox =
		renderer3D.loadSkyBox(RESOURCES_PATH "space.png");

	renderer3D.skyBox.color = glm::vec4{0.8,0.8, 0.8,1};

	earthModel = renderer3D.loadModel(RESOURCES_PATH "earth2/earth.glb", gl3d::maxQuality, 0.004);
	earthMaterial = renderer3D.loadMaterial(RESOURCES_PATH "earth2/material.mtl", gl3d::maxQuality)[0];

	auto grid = platform::createGridModel(
		renderer3D,
		200.f,
		41,
		{0.35f, 0.35f, 0.38f, 1.f},
		0.f,
		-3.f,
		"worldGrid");
	renderer3D.createEntity(grid.model, {}, true, true, false);

	renderer3D.createDirectionalLight({0,-1,0.1}, glm::vec3(0.9, 0.9, 0.9), 1, false);
	renderer3D.createDirectionalLight({0.1,1,0.0}, glm::vec3(0.2, 0.2, 0.2), 1, false);
#pragma endregion


	addPlanet({}, {}, {}, 1, true);

	addPlanet({10, 0, 0}, {}, {}, 1, true);

	return true;
}


void fpsInput(::gl3d::Renderer3D &renderer, float speed, float deltaTime, 
	glm::vec2 &lastMousePos,
	 glm::ivec2 windowSize)
{
	glm::vec3 dir = {};
	if (platform::isButtonHeld(platform::Button::W))
	{
		dir.z -= speed * deltaTime;
	}
	if (platform::isButtonHeld(platform::Button::S))
	{
		dir.z += speed * deltaTime;
	}

	if (platform::isButtonHeld(platform::Button::A))
	{
		dir.x -= speed * deltaTime;
	}
	if (platform::isButtonHeld(platform::Button::D))
	{
		dir.x += speed * deltaTime;
	}

	if (platform::isButtonHeld(platform::Button::Q))
	{
		dir.y -= speed * deltaTime;
	}
	if (platform::isButtonHeld(platform::Button::E))
	{
		dir.y += speed * deltaTime;
	}

	renderer.camera.moveFPS(dir);

	{
		if (platform::hasFocused())
		{
			platform::showMouse(false);

			glm::vec2 currentMousePos = platform::getRelMousePosition();

			float speed = 0.2f * (1.f / 60.f);

			glm::vec2 delta = lastMousePos - currentMousePos;
			delta *= speed; //* input.deltaTime;

			renderer.camera.rotateCamera(delta);
			lastMousePos = currentMousePos;
		}
		else
		{
			platform::showMouse(true);
			lastMousePos = platform::getRelMousePosition();
		}

	}

	if (platform::isButtonPressed(platform::Button::Escape))
	{
		platform::showMouse(true);
		platform::loseFocus();
	}
}

bool gameLogic(float deltaTime, platform::Input &input)
{
#pragma region init stuff
	int w = 0; int h = 0;
	w = platform::getFrameBufferSizeX(); //window w
	h = platform::getFrameBufferSizeY(); //window h
	
	glViewport(0, 0, w, h);
	glDisable(GL_DITHER);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	renderer.updateWindowMetrics(w, h);
#pragma endregion

	//renderer.renderRectangle({100,100, 100, 100}, Colors_Blue);


	renderer3D.updateWindowMetrics(w, h);

	static glm::vec2 lastMousePosition = {};
	fpsInput(renderer3D, 20, deltaTime, lastMousePosition, {w, h});




	for (auto p : planets)
	{

		p.velocity += p.acceleration * deltaTime;
		p.position += p.velocity * deltaTime;
		p.acceleration = {};

		renderer3D.setEntityTransform(p.entity, {p.position});
	}



	renderer3D.render(deltaTime);


	renderer.flush();



	//ImGui::ShowDemoWindow();
	//ImGui::PushMakeWindowNotTransparent();
	//ImGui::Begin("Degug");
	//
	//ImGui::PopMakeWindowNotTransparent();
	//ImGui::End();

	return true;
#pragma endregion

}

//This function might not be be called if the program is forced closed
void closeGame()
{

}
