#pragma once
#include <string>
#include <map>
#include "framework/extra/json.h"
#include "framework/animation.h"
#include "framework/entities/entitymesh.h"
#include "graphics/shader.h"
#include "graphics/texture.h"
#include  "framework/camera.h"


using json = nlohmann::json;

class Target {
public:
	EntityMesh* target_obj = nullptr;
	Animator animator;
	std::map<std::string, std::string> state_animations; // state_name -> .skanim

	std::string current_state;
	//maps: state_name -> (signal_name -> next_state_name)
	std::map<std::string, std::map<std::string, std::string>> transitions;

	bool loadFromFile(const std::string& state_machine);
	bool sendSignal(const std::string& signal);

	void update(float delta_time);
	void render(Camera* camera);

};