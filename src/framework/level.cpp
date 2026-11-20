#include "framework/level.h"
#include "framework/utils.h"
#include "framework/input.h"
#include "game/game.h"
#include "framework/entities/world.h"


Level::Level(int id_new, json* ho_json, json* cam_json) {
	id = id_new;

	rootHO = HackeableObject::constructHackeableObjects(*ho_json);
	currentHO = rootHO;

	HackeableObject::linkHackableObjectsToMeshes(rootHO, World::instance->root);
	HackeableObject::linkCamerasToHackableObjects(rootHO, *cam_json);

}

void Level::render(Vector2 window_size) {
	// Render UI
	float width = (float)window_size.x; 
	float height = (float)window_size.y / 3.0f;

	currentHO->render(width, height, 0, 0, true);
}

void Level::update(double seconds_elapsed, Vector2 window_size) {
	//run update starting from rootHO
	HackeableObject::updateHackableObjectFunctions(rootHO, (float)seconds_elapsed);


	float width = (float)window_size.x;
	float height = (float)window_size.y / 3.0f;
	currentHO->update(width, height, 0, 0, true);
}