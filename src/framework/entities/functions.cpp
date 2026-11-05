#include "framework/entities/functions.h"
#include "game/game.h"

void AccessCamera::execute(HackeableObject* owner) {
	Game::instance->current_camera = "sec_cam";
	Game::instance->camera = Game::instance->sec_camera;
};

void ToggleFan::execute(HackeableObject* owner) {

};

void ControlRobot::execute(HackeableObject* owner) {
	Game::instance->current_camera = "rob_cam";
	Game::instance->camera = Game::instance->rob_camera;
};