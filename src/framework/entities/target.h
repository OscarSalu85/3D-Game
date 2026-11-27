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

	std::map<std::string, std::vector<Vector3>> state_paths;
	std::map<std::string, float> state_speeds;

	//movement
	Vector3 current_pos = Vector3(-12.0f, -3.6f, 0.0f);
	float current_yaw = 180.0f * DEG2RAD;
	size_t current_waypoint = 0;

	bool loadFromFile(const std::string& state_machine);
	bool sendSignal(const std::string& signal);

	void update(float delta_time);
	void render(Camera* camera);

};