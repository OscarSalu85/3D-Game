#include "framework/entities/functions.h"
#include "game/game.h"

void resetAllCameras(HackeableObject* ho) {
	if (!ho) return;
	ho->camera_active = false;
	for (size_t i = 0; i < ho->accessibleObjects.size(); ++i) {
		resetAllCameras(ho->accessibleObjects[i]);
	}
}

void AccessCamera::execute(HackeableObject* owner) {
	if (!owner || !owner->camera) return;
	Game::instance->activeCameraHO = owner;
	Game::instance->camera = owner->camera;
};

void ToggleFan::execute(HackeableObject* owner) {
	this->is_active = !this->is_active;


};

void ControlRobot::execute(HackeableObject* owner) {
	if (!owner || !owner->camera) return;
	Game::instance->activeCameraHO = owner;
	Game::instance->camera = owner->camera;
};