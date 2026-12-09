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

#include "framework/audio.h" // adjust path if inside framework/


using json = nlohmann::json;
#include <fstream>
#include <iostream>
#include <cmath>
#include <algorithm>

//some globals
Mesh* mesh = NULL;
Texture* icon = NULL;
float angle_h = 0;
float angle_v = 0;
float mouse_speed = 100.0f;

Game* Game::instance = NULL;

static char randomMatrixChar() {
	static const char charset[] =
		"0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ@#$%&*+-=<>";
	return charset[rand() % (sizeof(charset) - 1)];
}

json* loadHOJson(const std::string& filepath) {
	std::ifstream file(filepath);
	if (!file.is_open()) {
		return nullptr;
	}

	json root_json;
	try {
		file >> root_json;
	}
	catch (const json::parse_error&) {
		return nullptr;
	}
	std::cout << "Json file loaded successfully: " << filepath << std::endl;
	return new json(root_json);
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

	Audio::Init();
	BASS_SetConfig(BASS_CONFIG_GVOL_SAMPLE, 0);

	// OpenGL flags
	glEnable(GL_CULL_FACE); //render both sides of every triangle
	glEnable(GL_DEPTH_TEST); //check the occlusions using the Z buffer

	// Default Camera (Only for testing)
	camera = nullptr;

	// Security Camera and Robot Camera
	json* cam_json = loadHOJson("data/cameras.json");

	//shader = Shader::Get("data/shaders/basic.vs", "data/shaders/phong_full.fs");
	shader = Shader::Get("data/shaders/basic.vs", "data/shaders/cel_shading.fs");

	ui_shader = Shader::Get("data/shaders/ui.vs", "data/shaders/ui.fs");
	quad_mesh = Mesh::Get("data/meshes/quad.obj");
	ui_background = Texture::Get("data/textures/ui_bg.png");
	ui_background_darker = Texture::Get("data/textures/ui_bg_darker.png");
	icon = Texture::Get("data/textures/light.png");

	dog = Texture::Get("data/textures/dog.png");
	cat = Texture::Get("data/textures/cat.png");
	vcr_def = Texture::Get("data/textures/vcr.png");

	SceneParser* parser = new SceneParser();
	parser->parse("data/myscene.scene", World::instance->root);

	// Hackable Objects
	json* ho_json = loadHOJson("data/hackeableObjects/ho.json");

	menu = new UI("data/UI/main_menu.json");
	options = new UI("data/UI/options_menu.json");

	Level* main_menu = new Menu_Level(0, menu);
	main_menu->name = "main_menu";

	Level* options_menu = new Menu_Level(1, options);
	options_menu->name = "options_menu";

	Level* intro_menu = new Intro_Level(2, loadHOJson("data/intro/intro.json"));
	intro_menu->name = "intro";

	Level* game_menu = new Game_Level(3, ho_json, cam_json);
	game_menu->name = "game";

	Level* tutorial_menu = new Tutorial_Level(4);
	tutorial_menu->name = "tutorial";

	Intro_Level* outro_menu = new Intro_Level(5, loadHOJson("data/intro/outro.json"));
	outro_menu->name = "outro";

	outro_menu->game_level_id = 0;
	outro_menu->skip_button_label = "Skip";
	outro_menu->go_button_label = "Back to Menu";
	
	levels.push_back(outro_menu);
	levels.push_back(main_menu);
	levels.push_back(options_menu);
	levels.push_back(intro_menu);
	levels.push_back(game_menu);
	levels.push_back(tutorial_menu);

	current_level = main_menu;

	if (theme_channel == 0) {
		HSTREAM stream = BASS_StreamCreateFile(FALSE, "data/sounds/theme1.wav", 0, 0, BASS_SAMPLE_LOOP);
		if (stream != 0) {
			BASS_ChannelSetAttribute(stream, BASS_ATTRIB_VOL, 0.02f);
			BASS_ChannelPlay(stream, FALSE);
			theme_channel = stream;
		}
	}

	initMatrixEffect(window_width, window_height);

	// Hide the cursor
	SDL_ShowCursor(!mouse_locked); //hide or show the mouse
}

void Game::initMatrixEffect(int w, int h)
{
	matrix_columns.clear();
	matrix_last_w = (float)w;
	matrix_last_h = (float)h;

	float col_spacing = 24.0f;
	int num_cols = std::max(1, (int)(w / col_spacing));

	for (int i = 0; i < num_cols; ++i) {
		MatrixColumn col;
		col.x = i * col_spacing + 4.0f;
		col.y = -((float)(rand() % std::max(1, h)));
		col.speed = 90.0f + (float)(rand() % 180);
		col.length = 8 + (rand() % 10);
		col.char_timer = 0.0f;
		col.glyphs.resize(col.length);
		for (int g = 0; g < col.length; ++g) {
			col.glyphs[g] = randomMatrixChar();
		}
		matrix_columns.push_back(col);
	}
}

void Game::updateMatrixEffect(double seconds_elapsed, int w, int h)
{
	if (!matrix_enabled) return;

	if (matrix_columns.empty() || matrix_last_w != (float)w || matrix_last_h != (float)h) {
		initMatrixEffect(w, h);
	}

	float dt = (float)seconds_elapsed;
	float row_h = 18.0f;

	for (auto& col : matrix_columns) {
		col.y += col.speed * dt;
		col.char_timer += dt;

		if (col.char_timer >= 0.08f) {
			col.char_timer = 0.0f;
			int mutate_idx = rand() % std::max(1, (int)col.glyphs.size());
			col.glyphs[mutate_idx] = randomMatrixChar();
		}

		if (col.y - col.length * row_h > (float)h) {
			col.y = -row_h * (float)(2 + rand() % 10);
			col.speed = 90.0f + (float)(rand() % 180);
		}
	}
}

void Game::renderMatrixEffect()
{
	if (!matrix_enabled || matrix_columns.empty()) return;

	float scale = 1.2f;
	float row_h = 18.0f;

	for (const auto& col : matrix_columns) {
		for (int i = 0; i < (int)col.glyphs.size(); ++i) {
			float glyph_y = col.y - i * row_h;
			if (glyph_y < -row_h || glyph_y > (float)window_height) continue;

			std::string s(1, col.glyphs[i]);
			Vector3 color;
			if (i == 0) {
				color = Vector3(0.75f, 1.0f, 0.8f);
			}
			else {
				float fade = std::max(0.15f, 1.0f - (float)i / (float)col.glyphs.size());
				color = Vector3(0.05f * fade, 0.65f * fade, 0.2f * fade);
			}

			drawText(col.x, glyph_y, s, color, scale);
		}
	}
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

	if (camera) {
		camera->aspect = (float)window_width / (float)scene_height;
		camera->updateProjectionMatrix();
		camera->enable();
		if (World::instance && World::instance->root) {
			World::instance->root->render(camera);
		}

		//renderLightIcon(icon, ui_shader, quad_mesh);
	}

	glViewport(0, 0, window_width, window_height);

	// Render Matrix background on menu/intro/tutorial screens
	if (current_level && dynamic_cast<Game_Level*>(current_level) == nullptr) {
		renderMatrixEffect();
	}

	// Render the FPS, Draw Calls, etc
	drawText(2, 2, getGPUStats(), Vector3(1, 1, 1), 2);

	// Render current level (Menu or Game UI)
	if (current_level) {
		current_level->render(Vector2((float)window_width, (float)window_height));
	}

	// Swap between front buffer and back buffer
	SDL_GL_SwapWindow(this->window);
}

void Game::update(double seconds_elapsed)
{
	float speed = (float)seconds_elapsed * mouse_speed;

	HackeableObject* curHO = current_level ? current_level->getCurrentHO() : nullptr;

	if (!curHO || !curHO->enteringpassword) {
		if (Input::isKeyPressed(SDL_SCANCODE_Y)) light->position.y += 0.1f * speed;
		if (Input::isKeyPressed(SDL_SCANCODE_I)) light->position.y -= 0.1f * speed;
		if (Input::isKeyPressed(SDL_SCANCODE_K)) light->position.x -= 0.1f * speed;
		if (Input::isKeyPressed(SDL_SCANCODE_H)) light->position.x += 0.1f * speed;
		if (Input::isKeyPressed(SDL_SCANCODE_U)) light->position.z += 0.1f * speed;
		if (Input::isKeyPressed(SDL_SCANCODE_J)) light->position.z -= 0.1f * speed;
	}

	if (current_level && dynamic_cast<Game_Level*>(current_level) == nullptr) {
		updateMatrixEffect(seconds_elapsed, window_width, window_height);
	}

	if (current_level) {
		current_level->update(seconds_elapsed, Vector2((float)window_width, (float)window_height));
	}
}

//Keyboard event handler (sync input)
void Game::onKeyDown(SDL_KeyboardEvent event)
{
	switch (event.keysym.sym)
	{
	case SDLK_ESCAPE: must_exit = true; break; //ESC key, kill the app
	case SDLK_F1: Shader::ReloadAll(); break;
	}

	HackeableObject* curHO = current_level ? current_level->getCurrentHO() : nullptr;
	if (curHO && curHO->enteringpassword) {
		if (event.keysym.sym == SDLK_BACKSPACE) {
			if (!curHO->writtenpassword.empty()) curHO->writtenpassword.pop_back();
		}
		else {
			if (curHO->writtenpassword.length() <= 10) {
				curHO->writtenpassword += (char)tolower(event.keysym.sym);
			}
		}
	}
}

void Game::onKeyUp(SDL_KeyboardEvent event)
{
}

void Game::onMouseButtonDown(SDL_MouseButtonEvent event)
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
	glViewport(0, 0, width, height);
	if (camera) {
		camera->aspect = width / (float)height;
	}
	window_width = width;
	window_height = height;
	initMatrixEffect(width, height);
}

void Game::setMouseLocked(bool must_lock)
{
	SDL_ShowCursor(!must_lock);
	SDL_SetRelativeMouseMode((SDL_bool)must_lock);
	mouse_locked = must_lock;
}

void Game::drawUIQuad(Texture* tex, Shader* ui_shader, Mesh* quad_mesh, float w, float h, float x, float y, bool button)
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
	if (!on_top or !button) ui_shader->setUniform("u_color", Vector4(1.f, 1.f, 1.f, 1.f));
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
