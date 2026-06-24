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
#include <imgui_internal.h>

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

	double mass = 0;

	glm::dvec3 position = {};
	glm::dvec3 velocity = {};
	glm::dvec3 acceleration = {};
	float size = 1;

};

std::vector<Planet> planets;

#define UNIT 10'000'000.0
#define G (6.67430e-11)

#define SunKg 1.989e30
#define MoonKg 7.342e22
#define MercuryKg 3.301e23
#define VenusKg   4.867e24
#define EarthKg   5.972e24
#define MarsKg    6.417e23
#define JupiterKg 1.898e27
#define SaturnKg  5.683e26
#define UranusKg  8.681e25
#define NeptuneKg 1.024e26


#define EarthMoonDistance   (38.44 * UNIT)

#define SunMercuryDistance  (5790.0  * UNIT)
#define SunVenusDistance    (10820.0 * UNIT)
#define SunEarthDistance    (14960.0 * UNIT)
#define SunMarsDistance     (22790.0 * UNIT)
#define SunJupiterDistance  (77850.0 * UNIT)
#define SunSaturnDistance   (143400.0 * UNIT)
#define SunUranusDistance   (287100.0 * UNIT)
#define SunNeptuneDistance  (449500.0 * UNIT)



#define MercuryVelocity 47'360.0
#define VenusVelocity   35'020.0
#define EarthVelocity   29'780.0
#define MarsVelocity    24'070.0
#define JupiterVelocity 13'070.0
#define SaturnVelocity   9'690.0
#define UranusVelocity   6'810.0
#define NeptuneVelocity  5'430.0
#define MoonVelocity     1'022.0



gl3d::Material earthMaterial;
gl3d::Model earthModel;

void addPlanet(glm::dvec3 position, glm::dvec3 velocity, glm::vec3 color, 
	double massKG,
	float size = 1, bool isEarth = 0)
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

	planets.push_back({e, massKG, position, velocity, {}, size});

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

	earthModel = renderer3D.loadModel(RESOURCES_PATH "earth2/earth.glb", gl3d::maxQuality, 0.006);
	earthMaterial = renderer3D.loadMaterial(RESOURCES_PATH "earth2/material.mtl", gl3d::maxQuality)[0];

	auto grid = platform::createGridModel(
		renderer3D,
		200.f,
		41,
		{0.35f, 0.35f, 0.38f, 1.f},
		0.f,
		-4.f,
		"worldGrid");
	renderer3D.createEntity(grid.model, {}, true, true, false);

	renderer3D.createDirectionalLight({0,-1,0.1}, glm::vec3(1, 1, 1), 1, false);
	renderer3D.createDirectionalLight({0.1,1,0.0}, glm::vec3(0.2, 0.2, 0.2), 1, false);
#pragma endregion


	addPlanet({}, {0, 0, 0}, {}, EarthKg, 1, true);

	addPlanet({EarthMoonDistance, 0, 0}, {0, 0, MoonVelocity}, {0.4,0.4,0.4}, MoonKg, 0.4, false);

	return true;
}


float timeScale = 1;
float unitScale = 1;
float planetSize = 1;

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



	for (auto &p : planets)
	{

		//gravity
		for (auto &p2 : planets)
		{
			if (p.entity.id_ == p2.entity.id_) { continue; }

			glm::dvec3 delta = p2.position - p.position;
			double dist = glm::length(delta);
			
			if (dist != 0)
			{
				glm::dvec3 dir = delta / dist;

				// a = G * M / r^2
				p.acceleration += dir * (G * p2.mass / (dist*dist));
			}


		}


		p.velocity += p.acceleration * (double)deltaTime * (double)timeScale;
		p.position += p.velocity * (double)deltaTime * (double)timeScale;
		p.acceleration = {};

		renderer3D.setEntityTransform(p.entity, {p.position / (UNIT * unitScale), {}, glm::vec3{p.size* planetSize}});
	}



	renderer3D.render(deltaTime);


	renderer.flush();


	{

		ImGuiViewport *mainVp = ImGui::GetMainViewport();

		ImGuiWindowClass windowClass;
		windowClass.DockingAllowUnclassed = false;
		windowClass.DockNodeFlagsOverrideSet = ImGuiDockNodeFlags_NoDocking;
		windowClass.ViewportFlagsOverrideSet = ImGuiViewportFlags_NoAutoMerge;

		ImGui::SetNextWindowClass(&windowClass);

		// place it to the right of the main window
		ImGui::SetNextWindowPos(
			ImVec2(mainVp->Pos.x + mainVp->Size.x + 20, mainVp->Pos.y + 50),
			ImGuiCond_FirstUseEver
		);


		ImGui::PushMakeWindowNotTransparent();
		ImGui::Begin("Tweaks");

		ImGui::DragFloat("TimeScale", &timeScale, 100, 1, 4000);
		ImGui::DragFloat("UnitScale", &unitScale, 1, 1, 100);
		ImGui::SliderFloat("PlanetSizeScale", &planetSize, 0.2, 4.0);

		ImGui::PopMakeWindowNotTransparent();
		ImGui::End();
	}
	return true;
#pragma endregion

}

//This function might not be be called if the program is forced closed
void closeGame()
{

}
