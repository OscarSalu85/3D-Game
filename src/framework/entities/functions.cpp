#include "framework/entities/functions.h"
#include "game/game.h"
#include "framework/entities/target.h"

#include "framework/audio.h" // adjust path if inside framework/

void resetAllCameras(HackeableObject* ho) {
	if (!ho) return;
	ho->camera_active = false;
	for (size_t i = 0; i < ho->accessibleObjects.size(); ++i) {
		resetAllCameras(ho->accessibleObjects[i]);
	}
}

Target* getTarget() {
	Game_Level* level = dynamic_cast<Game_Level*>(Game::instance->current_level);
	if (level && level->target) {
		return level->target;
	}
	else {
		return nullptr;
	}
}

void AccessCamera::execute(HackeableObject* owner) {
	if (!owner || !owner->camera) return;
	Game::instance->activeCameraHO = owner;
	Game::instance->camera = owner->camera;
};

void ToggleFan::execute(HackeableObject* owner) {
	Game_Level* gameLevel = dynamic_cast<Game_Level*>(Game::instance->current_level);
	this->is_active = !this->is_active;

	Target* target = getTarget();
	if (target) {
		if (is_active && owner->getValueByName("max_speed", "0") == "10") {
			gameLevel->console->addLine("Fan opened");
			target->sendSignal("FAN_OPENED");
		}
		else if (!is_active) {
			gameLevel->console->addLine("Fan closed");
			target->sendSignal("FAN_CLOSED");
		}
		else {
			gameLevel->console->addLine("Fan opened");
		}
	}
}

void ControlRobot::execute(HackeableObject* owner) {
	if (!owner || !owner->camera) return;
	Game::instance->activeCameraHO = owner;
	Game::instance->camera = owner->camera;
};