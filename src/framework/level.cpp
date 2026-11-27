#include "framework/level.h"
#include "framework/utils.h"
#include "framework/input.h"
#include "game/game.h"
#include "framework/entities/world.h"

Game_Level::Game_Level(int id_new, json* ho_json, json* cam_json) : Level(id_new) {
	if (!ho_json || !cam_json) return;

	rootHO = HackeableObject::constructHackeableObjects(*ho_json);
	currentHO = rootHO;

	HackeableObject::linkHackableObjectsToMeshes(rootHO, World::instance->root);
	HackeableObject::linkCamerasToHackableObjects(rootHO, *cam_json);

	target = new Target();
	target->loadFromFile("data/automata1.json");
}

void Game_Level::render(Vector2 window_size) {
	if (!currentHO) return;

	float width = (float)window_size.x;
	float height = (float)window_size.y / 3.0f;
	float pos_x = 0.0f;
	float pos_y = (float)window_size.y - height;

	if (target && Game::instance->activeCameraHO && Game::instance->activeCameraHO->camera) {
		target->render(Game::instance->activeCameraHO->camera);
	}

	Game* g = Game::instance;
	g->drawUIQuad(g->ui_background, g->ui_shader, g->quad_mesh, width, height, pos_x, pos_y, false);
	if (!currentHO->enteringpassword) {
		g->drawUIQuad(g->ui_background_darker, g->ui_shader, g->quad_mesh, width, 40.0f, pos_x, pos_y, false);
	}

	currentHO->render(width, height, 0, 0, true);


	

}

void Game_Level::update(double seconds_elapsed, Vector2 window_size) {
	if (!rootHO || !currentHO) return;

	HackeableObject::updateHackableObjectFunctions(rootHO, (float)seconds_elapsed);

	float width = (float)window_size.x;
	float height = (float)window_size.y / 3.0f;
	currentHO->update(width, height, 0, 0, true);
}

void Menu_Level::render(Vector2 window_size) {
	if (menu) menu->render();
}

void Menu_Level::update(double seconds_elapsed, Vector2 window_size) {
	if (menu) menu->update();
}