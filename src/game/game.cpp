#include "game.h"
#include "framework/utils.h"
#include "graphics/mesh.h"
#include "graphics/texture.h"
#include "graphics/fbo.h"
#include "graphics/shader.h"
#include "framework/input.h"
#include "framework/entities/world.h"
#include "framework/entities/hackeableobject.h"
#include "framework/entities/content.h"
#include "framework/entities/functions.h"
#include "framework/entities/entitymesh.h"
#include "framework/scene_parser.h"

#include "framework/extra/json.h"
using json = nlohmann::json;
#include <fstream>
#include <iostream>

#include <cmath>

//some globals
Mesh* mesh = NULL;
Texture* icon = NULL;
//Shader* shader = NULL;
float angle_h = 0;
float angle_v = 0;
float mouse_speed = 100.0f;

Game* Game::instance = NULL;

json* loadHOJson(const std::string& filepath) {
	std::ifstream file(filepath);
	if (!file.is_open()) {
		return nullptr;
	}

	json root_json;
	try {
		file >> root_json;
	}
	catch (const json::parse_error& e) {
		return nullptr;
	}
	std::cout << "Json file loaded successfully: " << filepath << std::endl;
	return new json(root_json);
}
void constructCameraFromJson(const json& camera_json) {
	for (const auto& c : camera_json) {
		Camera* new_camera = new Camera();

		Vector3 eye(
			c["eye"][0].get<float>(),
			c["eye"][1].get<float>(),
			c["eye"][2].get<float>()
		);

		Vector3 center(
			c["center"][0].get<float>(),
			c["center"][1].get<float>(),
			c["center"][2].get<float>()
		);

		Vector3 up(
			c["up"][0].get<float>(),
			c["up"][1].get<float>(),
			c["up"][2].get<float>()
		);
		float fov = c.value("fov", 70.0f);
		float near_plane = c.value("near", 0.1f);
		float far_plane = c.value("far", 10000.0f);
		float aspect = (float)Game::instance->window_width / (float)Game::instance->window_height;
		new_camera->lookAt(eye, center, up);
		new_camera->setPerspective(fov, aspect, near_plane, far_plane);
		if (c.value("name", "") == "Sec_Camera") {
			Game::instance->sec_camera = new_camera;
		}
		else if(c.value("name", "") == "Robot_Camera") {
			Game::instance->rob_camera = new_camera;
		}
		else 
			delete new_camera; 
	}
	return;
}

HackeableObject* constructHackeableObjects(const json& jsonfile) {
	HackeableObject* current = new HackeableObject();
	current->name = jsonfile.value("name", "");
	std::cout << "Creating: " << current->name << std::endl;
	std::string open = jsonfile.value("open", "true");
	if (open == "true") {
		current->open = true;
	}
	else {
		current->open = false;
		current->password = jsonfile.value("password", "");
	}
	if (jsonfile.contains("functions") && jsonfile["functions"].is_array()) {
		for (const auto& f : jsonfile["functions"]) {
			if (f == "accessCamera") {
				AccessCamera* cameraFunction = new AccessCamera();
				cameraFunction->name = f;
				current->functions.push_back(cameraFunction);
			}
			else if (f == "toggleFan") {
				ToggleFan* fanFunction = new ToggleFan();
				fanFunction->name = f;
				current->functions.push_back(fanFunction);
			}
			else if (f == "controlRobot") {
				ControlRobot* robotFunction = new ControlRobot();
				robotFunction->name = f;
				current->functions.push_back(robotFunction);
			}
		}
	}
	if (jsonfile.contains("files") && jsonfile["files"].is_array()) {
		for (const auto& f : jsonfile["files"]) {
			std::string type = f.value("type", "");
			if (type == "textfile") {
				TextContent* textfile = new TextContent();
				textfile->text = f.value("text", "");
				textfile->name = f.value("name", "");
				textfile->type = type;
				current->files.push_back(textfile);
			}
			else if (type == "configfile") {
				ConfigContent* configfile = new ConfigContent();
				configfile->name = f.value("name", "");
				configfile->type = type;
				for (const auto& config : f["configurations"])
				{
					Configuration* c = new Configuration();
					c->name = config.value("name", "");
					c->currentidx = 0;
					for (const auto& option : config["options"]) {
						c->options.push_back(option.get<std::string>());
					}
					configfile->configurations.push_back(c);
				}
				current->files.push_back(configfile);
			}
		}
	}
	if (jsonfile.contains("accessibleObjects") && jsonfile["accessibleObjects"].is_array()) {
		for (const auto& ao : jsonfile["accessibleObjects"]) {
			HackeableObject* child = constructHackeableObjects(ao);
			current->accessibleObjects.push_back(child);
			child->parent = current;
		}
	}
	return current;
}

void linkHackableObjectsToMeshes(HackeableObject* horoot, Entity* eroot) {
	if (!horoot || !eroot) return; 
	

	//iterate through all entities
	for (Entity* child : eroot->children) {
		EntityMesh* mesh_child = dynamic_cast<EntityMesh*>(child);
		std::string entity_name = "scene/" + horoot->name + "/" + horoot->name + ".obj";
		if (mesh_child && mesh_child->name == entity_name) {
			horoot->object = mesh_child;
			std::cout << "Linked " << horoot->name << " to mesh " << mesh_child->name << std::endl;
			break; 
		}
	}

	//Iteate through all hackable object childrensrecursively
	for (HackeableObject* child_ho : horoot->accessibleObjects) {
		linkHackableObjectsToMeshes(child_ho, eroot);
	}
}

Game::Game(int window_width, int window_height, SDL_Window* window)
{
	this->window_width = window_width;
	this->window_height = window_height;
	this->window = window;
	instance = this;
	must_exit = false;

	fps = 0;
	frame = 0;
	time = 0.0f;
	elapsed_time = 0.0f;
	mouse_locked = false;

	light = new Light();
	light->color = Vector3(1, 1, 1);
	light->intensity = 1.0f;
	light->position = Vector3(0, 10, 0);
	light->radius = 50.0f;

	// OpenGL flags
	glEnable( GL_CULL_FACE ); //render both sides of every triangle
	glEnable( GL_DEPTH_TEST ); //check the occlusions using the Z buffer

	// Default Camera (Only for testing)
	camera = nullptr;

	// Security Camera and Robot Camera
	json* cam_json = loadHOJson("data/cameras.json");
	constructCameraFromJson(*cam_json);

	
	//shader = Shader::Get("data/shaders/basic.vs", "data/shaders/cel shading.fs");
	shader = Shader::Get("data/shaders/basic.vs", "data/shaders/phong_full.fs");
	//shader = Shader::Get("data/shaders/basic.vs", "data/shaders/phong.fs");

	ui_shader = Shader::Get("data/shaders/ui.vs", "data/shaders/ui.fs");
	quad_mesh = Mesh::Get("data/meshes/quad.obj");
	ui_background = Texture::Get("data/textures/ui_bg.png");
	ui_background_darker = Texture::Get("data/textures/ui_bg_darker.png");
	//ui_button = Texture::Get("data/textures/button.png");
	icon = Texture::Get("data/textures/light.png");
	SceneParser* parser = new SceneParser();
	parser->parse("data/myscene.scene", World::instance->root);

	//Hackable Objects
	json *ho_json = loadHOJson("data/hackeableObjects/ho.json");
	rootHO = constructHackeableObjects(*ho_json);
	currentHO = rootHO;

	linkHackableObjectsToMeshes(rootHO, World::instance->root);
	
	// Hide the cursor
	SDL_ShowCursor(!mouse_locked); //hide or show the mouse
}

//what to do when the image has to be draw
void Game::render(void)
{
	// Set the clear color (the background color)
	glClearColor(0.0, 0.0, 0.0, 1.0);

	// Clear the window and the depth buffer
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	int ui_height = window_height / 3;
	int scene_height = window_height - ui_height;
	glViewport(0, ui_height, window_width, scene_height);
	//camera = nullptr;
	if (camera) {
		camera->aspect = (float)window_width / (float)scene_height;
		camera->updateProjectionMatrix();
		camera->enable();
		if (World::instance && World::instance->root) {
			World::instance->root->render(camera);
		}

		renderLightIcon(icon, ui_shader, quad_mesh);

		// Draw the floor grid
		//drawGrid();
	}
	glViewport(0, 0, window_width, window_height);
	// Render the FPS, Draw Calls, etc
	drawText(2, 2, getGPUStats(), Vector3(1, 1, 1), 2);
	//std::string angle = "angle" + std::to_string(angle_h) + "," + std::to_string(angle_v);
	//drawText(2, 30, angle, Vector3(1, 1, 1), 2);

	// Render UI
	float width = (float)window_width;
	float height = (float)window_height / 3.0f;
	float pos_x = 0.0f;
	float pos_y = (float)window_height - height;
	drawUIQuad(ui_background,ui_shader,quad_mesh,width,height,pos_x,pos_y, false);
	if(!currentHO->enteringpassword)
		drawUIQuad(ui_background_darker, ui_shader, quad_mesh, width, 40.0f, pos_x, pos_y, false);
	//drawUIQuad(ui_button, ui_shader, quad_mesh, width/4, height/2, pos_x+20, pos_y+20, true);

	currentHO->render(width,height,0,0,true);

	// Swap between front buffer and back buffer
	SDL_GL_SwapWindow(this->window);
}

void Game::update(double seconds_elapsed)
{
	float speed = seconds_elapsed * mouse_speed; //the speed is defined by the seconds_elapsed so it goes constant

	// Mouse input to rotate the cam
	if (Input::isMousePressed(SDL_BUTTON_LEFT) || mouse_locked) //is left button pressed?
	{
		if (current_camera == "test_cam" && camera) {
			camera->rotate(Input::mouse_delta.x * 0.005f, Vector3(0.0f, -1.0f, 0.0f));
			camera->rotate(Input::mouse_delta.y * 0.005f, camera->getLocalVector(Vector3(-1.0f, 0.0f, 0.0f)));
		}
	}
	if (!currentHO->enteringpassword) {
		// Async input to move the camera around
		if (current_camera == "test_cam" && camera) {
			if (Input::isKeyPressed(SDL_SCANCODE_LSHIFT)) speed *= 10; //move faster with left shift
			if (Input::isKeyPressed(SDL_SCANCODE_W) || Input::isKeyPressed(SDL_SCANCODE_UP)) camera->move(Vector3(0.0f, 0.0f, 1.0f) * speed);
			if (Input::isKeyPressed(SDL_SCANCODE_S) || Input::isKeyPressed(SDL_SCANCODE_DOWN)) camera->move(Vector3(0.0f, 0.0f, -1.0f) * speed);
			if (Input::isKeyPressed(SDL_SCANCODE_A) || Input::isKeyPressed(SDL_SCANCODE_LEFT)) camera->move(Vector3(1.0f, 0.0f, 0.0f) * speed);
			if (Input::isKeyPressed(SDL_SCANCODE_D) || Input::isKeyPressed(SDL_SCANCODE_RIGHT)) camera->move(Vector3(-1.0f, 0.0f, 0.0f) * speed);
		}

		//Movement for the security camera
		else if (current_camera == "sec_cam") {
			float turn_speed = 1.0f * seconds_elapsed * camera->fov / 60;
			float zoom_speed = 30.0f * seconds_elapsed;
			float max_angle = 45.0f * DEG2RAD;
			static float yaw = 0.0f;
			static float pitch = 0.0f;
			yaw = std::clamp(yaw, -max_angle, max_angle);
			pitch = std::clamp(pitch, -max_angle/3, max_angle);
			Matrix44 mYaw;
			mYaw.setRotation(yaw, Vector3(0, 1, 0));
			Matrix44 mPitch;
			mPitch.setRotation(pitch, Vector3(-1, 0, 0));

			Matrix44 mRotation = mPitch * mYaw;
			Vector3 front = mRotation.frontVector().normalize();
			camera->lookAt(camera->eye, camera->eye + front, mRotation.topVector());

			if (Input::isKeyPressed(SDL_SCANCODE_Q)) {
				if (camera->fov < 60)camera->fov += zoom_speed;
			}

			if (Input::isKeyPressed(SDL_SCANCODE_E)) {
				if (camera->fov > 2)camera->fov -= zoom_speed;
			}
			if (Input::isKeyPressed(SDL_SCANCODE_A) || Input::isKeyPressed(SDL_SCANCODE_LEFT)) {
				yaw -= turn_speed;
			}
			if (Input::isKeyPressed(SDL_SCANCODE_D) || Input::isKeyPressed(SDL_SCANCODE_RIGHT)) {
				yaw += turn_speed;
			}
			if (Input::isKeyPressed(SDL_SCANCODE_W) || Input::isKeyPressed(SDL_SCANCODE_UP)) {
				pitch -= turn_speed;
			}
			if (Input::isKeyPressed(SDL_SCANCODE_S) || Input::isKeyPressed(SDL_SCANCODE_DOWN)) {
				pitch += turn_speed;
			}
		}
		
		//Movement for the robot camera
		else if (current_camera == "rob_cam") {
			if (currentHO->object) {
				EntityMesh* robot_mesh = currentHO->object;

				float move_speed = 10.0f * seconds_elapsed;
				float turn_speed = 2.0f * seconds_elapsed;

				Vector3 robot_pos = robot_mesh->model.getTranslation();
				Vector3 robot_front = robot_mesh->model.rotateVector(Vector3(-1.0f, 0.0f, 0.0f));

				if (Input::isKeyPressed(SDL_SCANCODE_A) || Input::isKeyPressed(SDL_SCANCODE_LEFT)) robot_mesh->model.rotate(-turn_speed, Vector3(0.0f, 1.0f, 0.0f));
				if (Input::isKeyPressed(SDL_SCANCODE_D) || Input::isKeyPressed(SDL_SCANCODE_RIGHT)) robot_mesh->model.rotate(turn_speed, Vector3(0.0f, 1.0f, 0.0f));

				float move_dir = 0.0f;
				if (Input::isKeyPressed(SDL_SCANCODE_W) || Input::isKeyPressed(SDL_SCANCODE_UP))   move_dir -= 1.0f;
				if (Input::isKeyPressed(SDL_SCANCODE_S) || Input::isKeyPressed(SDL_SCANCODE_DOWN)) move_dir += 1.0f;

				if (move_dir != 0.0f) {
					bool isBlocked = false;

					Vector3 move_vec = robot_mesh->model.rotateVector(Vector3(move_dir, 0.0f, 0.0f));
					Vector3 target_pos = robot_pos + (move_vec.normalize() * move_speed);

					Vector3 col_point, col_normal;
					Vector3 sphere_center = target_pos + Vector3(0.0f, 0.2f, 0.0f);
					float roomba_radius = 1.f; // Reduced from 1.0f to fit robot size

					for (Entity* entity : World::instance->getAllEntities()) {
						EntityMesh* mesh_entity = dynamic_cast<EntityMesh*>(entity);

						// Ignore invalid meshes, self, and floor/ground plane
						if (!mesh_entity || mesh_entity == robot_mesh || !mesh_entity->mesh)
							continue;

						// Ignore floor or root container objects to prevent constant grounding collision
						if (mesh_entity->name.find("floor") != std::string::npos)
							continue;

						if (mesh_entity->mesh->testSphereCollision(mesh_entity->model, sphere_center, roomba_radius, col_point, col_normal)) {
							std::cout << "Collision detected with: " << mesh_entity->name << std::endl;
							isBlocked = true;
							break;
						}
					}

					if (!isBlocked) {
						robot_mesh->model.translate(move_dir * move_speed, 0.0f, 0.0f);
					}
				}

				robot_pos = robot_mesh->model.getTranslation();
				robot_front = robot_mesh->model.rotateVector(Vector3(-1.0f, 0.0f, 0.0f));
				Vector3 robot_up = robot_mesh->model.topVector();

				Vector3 camera_eye = robot_pos + Vector3(0.0f, 0.6f, 0.0f);
				Vector3 camera_center = camera_eye + robot_front;
				rob_camera->lookAt(camera_eye, camera_center, robot_up);

			}
		}

		if (Input::isKeyPressed(SDL_SCANCODE_Y)) light->position.y += 0.1f * speed;
		if (Input::isKeyPressed(SDL_SCANCODE_I)) light->position.y -= 0.1f * speed;
		if (Input::isKeyPressed(SDL_SCANCODE_K)) light->position.x -= 0.1f * speed;
		if (Input::isKeyPressed(SDL_SCANCODE_H)) light->position.x += 0.1f * speed;
		if (Input::isKeyPressed(SDL_SCANCODE_U)) light->position.z += 0.1f * speed;
		if (Input::isKeyPressed(SDL_SCANCODE_J)) light->position.z -= 0.1f * speed;

	}

	float width = (float)window_width;
	float height = (float)window_height / 3.0f;
	currentHO->update(width,height,0,0,true);
}	

//Keyboard event handler (sync input)
void Game::onKeyDown( SDL_KeyboardEvent event )
{
	switch(event.keysym.sym)
	{
		case SDLK_ESCAPE: must_exit = true; break; //ESC key, kill the app
		case SDLK_F1: Shader::ReloadAll(); break; 
	}

	if (currentHO->enteringpassword) {
		if (event.keysym.sym == SDLK_BACKSPACE) {
			if(!currentHO->writtenpassword.empty()) currentHO->writtenpassword.pop_back();
		}
		else {
			if(currentHO->writtenpassword.length()<= 10) currentHO->writtenpassword += tolower(event.keysym.sym);
		}
	}
}

void Game::onKeyUp(SDL_KeyboardEvent event)
{

}

void Game::onMouseButtonDown( SDL_MouseButtonEvent event )
{
	if (event.button == SDL_BUTTON_MIDDLE) //middle mouse
	{
		mouse_locked = !mouse_locked;
		SDL_ShowCursor(!mouse_locked);
		SDL_SetRelativeMouseMode((SDL_bool)(mouse_locked));
	}
}

void Game::onMouseButtonUp(SDL_MouseButtonEvent event)
{

}

void Game::onMouseWheel(SDL_MouseWheelEvent event)
{
	mouse_speed *= event.y > 0 ? 1.1f : 0.9f;
}

void Game::onGamepadButtonDown(SDL_JoyButtonEvent event)
{

}

void Game::onGamepadButtonUp(SDL_JoyButtonEvent event)
{

}

void Game::onResize(int width, int height)
{
    std::cout << "window resized: " << width << "," << height << std::endl;
	glViewport( 0,0, width, height );
	if (camera) {
		camera->aspect =  width / (float)height;
	}
	window_width = width;
	window_height = height;
}

void Game::setMouseLocked(bool must_lock)
{
	SDL_ShowCursor(!must_lock);

	SDL_SetRelativeMouseMode((SDL_bool)must_lock);

	mouse_locked = must_lock;
}

void Game::drawUIQuad(Texture* tex, Shader *ui_shader, Mesh *quad_mesh, float w, float h, float x, float y, bool button)
{
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	Matrix44 ortho_vp;
	ortho_vp.ortho(0.0f, (float)window_width, (float)window_height, 0.0f, -100.0f, 100.0f);

	if (!ui_shader || !quad_mesh) return;

	ui_shader->enable();
	ui_shader->setUniform("u_viewprojection", ortho_vp);

	Matrix44 model;
	model.setTranslation(x + w * 0.5f, y + h * 0.5f, 0.0f);
	model.scale(w, h, 1.0f);

	ui_shader->setUniform("u_model", model);
	if(!on_top or !button)ui_shader->setUniform("u_color", Vector4(1.f, 1.f, 1.f, 1.f));
	else ui_shader->setUniform("u_color", Vector4(0.3f, 0.3f, 0.3f, 1.f));

	if (tex) {
		tex->bind();
		ui_shader->setUniform("u_texture", 0);
	}

	quad_mesh->render(GL_TRIANGLES);

	ui_shader->disable();

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);
	glDisable(GL_BLEND);
}

void Game::renderLightIcon(Texture* icon_tex, Shader* ui_shader, Mesh* quad_mesh)
{
	if (!icon_tex) return;

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	ui_shader->enable();
	ui_shader->setUniform("u_viewprojection", camera->viewprojection_matrix);
	Matrix44 model;
	model.setTranslation(light->position.x, light->position.y, light->position.z);

	model.scale(3.f, 3.f, 3.f);
	ui_shader->setUniform("u_model", model);
	ui_shader->setUniform("u_color", Vector4(1.0f, 1.0f, 1.0f, 1.0f));
	icon_tex->bind();
	ui_shader->setUniform("u_texture", 0);
	quad_mesh->render(GL_TRIANGLES);
	ui_shader->disable();
}