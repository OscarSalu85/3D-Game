#pragma once
#include <string>
#include <map>
#include <vector>
#include "framework/extra/json.h"
#include "framework/animation.h"
#include "framework/entities/entitymesh.h"
#include "graphics/shader.h"
#include "graphics/texture.h"
#include "framework/camera.h"
#include "framework/audio.h"

using json = nlohmann::json;

class Target {
public:
	EntityMesh* target_obj = nullptr;
	EntityMesh* vcr_obj = nullptr;
	float vcr_floor_y = -3.6f;
	Vector3 vcr_scale = Vector3(1.0f, 1.0f, 1.0f);

	// Smooth pickup / lowering state
	float vcr_carry_blend = 0.0f;      // 0.0 = on floor, 1.0 = held up
	float vcr_lift_speed = 4.0f;       // Fallback speed of lift/lower transition
	float vcr_carry_height = 2.2f;     // Height above vcr_floor_y while carrying
	float vcr_forward_dist = 2.2f;     // Distance in front of target while carrying
	Vector3 vcr_anchor_pos = Vector3(0.0f, 0.0f, 0.0f);
	float vcr_start_yaw = 0.0f;

	Animator animator;

	std::string walk_animation = "data/Testing Animations/target_walking.skanim";
	std::map<std::string, Vector3> state_start_positions;
	bool moving_to_start = false;

	std::map<std::string, std::string> state_animations;
	std::map<std::string, std::map<std::string, std::string>> transitions;
	std::map<std::string, std::vector<Vector3>> state_paths;
	std::map<std::string, float> state_speeds;
	std::map<std::string, float> state_durations;
	std::map<std::string, float> state_yaws;

	std::string current_state;
	float state_timer = 0.0f;

	//Animations
	std::string walk_sound = "data/sounds/walking.wav";
	std::map<std::string, std::string> state_sounds;
	std::map<std::string, bool> state_sound_loops;
	std::map<std::string, float> state_sound_volumes;

	HCHANNEL active_state_channel = 0;
	HCHANNEL walk_channel = 0;

	// Movement & Smooth Rotation
	Vector3 current_pos = Vector3(-18.0f, -2.0f, 8.0f);
	float current_yaw = 90.0f * DEG2RAD;
	float target_yaw = 90.0f * DEG2RAD;
	float turn_speed = 8.0f;
	size_t current_waypoint = 0;

	bool is_dead = false;

	bool loadFromFile(const std::string& state_machine);
	bool sendSignal(const std::string& signal);
	void onEnterState(const std::string& new_state);

	void update(float delta_time);
	void render(Camera* camera);
};