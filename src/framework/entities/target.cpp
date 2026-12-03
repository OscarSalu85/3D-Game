#include "target.h"
#include <fstream>
#include <iostream>
#include <cmath>
#include <algorithm>
#include "framework/entities/world.h"
#include "framework/entities/hackeableobject.h"
#include "framework/entities/functions.h"
#include "framework/level.h"
#include "game/game.h"

static float smoothAngleTowards(float current, float target, float speed, float dt) {
	float diff = target - current;
	while (diff > PI)  diff -= 2.0f * PI;
	while (diff < -PI) diff += 2.0f * PI;

	float t = 1.0f - expf(-speed * dt);
	return current + diff * t;
}

static float smoothStep01(float x) {
	if (x <= 0.0f) return 0.0f;
	if (x >= 1.0f) return 1.0f;
	return x * x * (3.0f - 2.0f * x);
}

static float extractModelYaw(const Matrix44& m) {
	return atan2f(m.m[2], m.m[0]);
}

static HackeableObject* findHOByName(HackeableObject* current, const std::string& target_name) {
	if (!current) return nullptr;
	if (current->name == target_name) return current;
	for (HackeableObject* child : current->accessibleObjects) {
		if (HackeableObject* found = findHOByName(child, target_name)) {
			return found;
		}
	}
	return nullptr;
}

static EntityMesh* getVCRMesh() {
	Game_Level* gl = dynamic_cast<Game_Level*>(Game::instance->current_level);
	if (gl && gl->rootHO) {
		HackeableObject* vcrHO = findHOByName(gl->rootHO, "vcr");
		if (vcrHO && vcrHO->object) {
			return vcrHO->object;
		}
	}
	for (Entity* entity : World::instance->getAllEntities()) {
		EntityMesh* mesh_ent = dynamic_cast<EntityMesh*>(entity);
		if (mesh_ent && mesh_ent->name.find("vcr") != std::string::npos) {
			return mesh_ent;
		}
	}
	return nullptr;
}

static Vector3 extractModelScale(const Matrix44& m) {
	float sx = Vector3(m.m[0], m.m[1], m.m[2]).length();
	float sy = Vector3(m.m[4], m.m[5], m.m[6]).length();
	float sz = Vector3(m.m[8], m.m[9], m.m[10]).length();
	return Vector3(sx > 0.0001f ? sx : 1.0f, sy > 0.0001f ? sy : 1.0f, sz > 0.0001f ? sz : 1.0f);
}

static void turnOffFanFromTarget() {
	Game_Level* gl = dynamic_cast<Game_Level*>(Game::instance->current_level);
	if (!gl || !gl->rootHO) return;

	HackeableObject* fanHO = findHOByName(gl->rootHO, "fan");
	if (!fanHO) return;

	for (HOFunction* f : fanHO->functions) {
		if (ToggleFan* fanFunc = dynamic_cast<ToggleFan*>(f)) {
			fanFunc->is_active = false;
			std::cout << "[Target AI] Fan turned OFF by target!" << std::endl;
			break;
		}
	}
}

bool Target::loadFromFile(const std::string& state_machine) {
	std::ifstream file(state_machine);
	if (!file.is_open()) return false;

	json data;
	file >> data;

	current_state = data.value("initial_state", "");
	vcr_carry_height = data.value("vcr_carry_height", vcr_carry_height);
	vcr_forward_dist = data.value("vcr_forward_dist", vcr_forward_dist);
	walk_animation = data.value("walk_animation", walk_animation);

	state_start_positions.clear();
	transitions.clear();
	state_animations.clear();
	state_paths.clear();
	state_speeds.clear();
	state_durations.clear();
	state_yaws.clear();
	state_sounds.clear();
	state_sound_loops.clear();
	state_sound_volumes.clear();

	if (data.contains("states")) {
		for (auto& [state_name, state_data] : data["states"].items()) {
			if (state_data.contains("start_pos") && state_data["start_pos"].is_array() && state_data["start_pos"].size() >= 3) {
				const auto& sp = state_data["start_pos"];
				state_start_positions[state_name] = Vector3(sp[0].get<float>(), sp[1].get<float>(), sp[2].get<float>());
			}
			if (state_data.contains("animation")) {
				state_animations[state_name] = state_data["animation"].get<std::string>();
			}
			if (state_data.contains("speed")) {
				state_speeds[state_name] = state_data["speed"].get<float>();
			}
			if (state_data.contains("duration")) {
				state_durations[state_name] = state_data["duration"].get<float>();
			}
			if (state_data.contains("yaw")) {
				state_yaws[state_name] = state_data["yaw"].get<float>() * DEG2RAD;
			}
			if (state_data.contains("path") && state_data["path"].is_array()) {
				std::vector<Vector3> waypoints;
				for (const auto& pt : state_data["path"]) {
					if (pt.is_array() && pt.size() >= 3) {
						waypoints.push_back(Vector3(pt[0].get<float>(), pt[1].get<float>(), pt[2].get<float>()));
					}
				}
				state_paths[state_name] = waypoints;
			}
			if (state_data.contains("transitions")) {
				for (auto& [signal, target_state] : state_data["transitions"].items()) {
					transitions[state_name][signal] = target_state.get<std::string>();
				}
			}
			if (state_data.contains("sound")) {
				state_sounds[state_name] = state_data["sound"].get<std::string>();
				state_sound_loops[state_name] = state_data.value("sound_loop", false);
				state_sound_volumes[state_name] = state_data.value("sound_volume", 0.7f);
			}
		}
	}

	Material* mat = new Material();
	//mat->shader = Shader::Get("data/shaders/skinning.vs", "data/shaders/texture.fs");
	mat->shader = Shader::Get("data/shaders/skinning.vs", "data/shaders/cel_shading.fs");

	mat->color = Vector4(1.f);
	mat->diffuse = Texture::Get("data/Testing Animations/target.png");

	Mesh* mesh = Mesh::Get("data/Testing Animations/target.mesh");
	target_obj = new EntityMesh(mesh, mat);

	if (state_animations.empty()) {
		state_animations[current_state] = "data/Testing Animations/target_walking.skanim";
	}

	if (state_animations.count(current_state)) {
		animator.playAnimation(state_animations[current_state].c_str());
	}
	target_obj->skeleton = &animator.getCurrentSkeleton();

	vcr_obj = getVCRMesh();
	if (vcr_obj) {
		vcr_floor_y = vcr_obj->model.getTranslation().y;
		vcr_scale = extractModelScale(vcr_obj->model);
	}

	World::instance->root->addChild(target_obj);

	if (state_start_positions.count(current_state)) {
		current_pos = state_start_positions[current_state];
	}

	onEnterState(current_state);

	current_yaw = target_yaw;

	return true;
}

void Target::onEnterState(const std::string& new_state) {
	if (active_state_channel != 0) {
		Audio::Stop(active_state_channel);
		active_state_channel = 0;
	}
	if (walk_channel != 0) {
		Audio::Stop(walk_channel);
		walk_channel = 0;
	}

	moving_to_start = false;
	auto sp_it = state_start_positions.find(new_state);
	if (sp_it != state_start_positions.end() && (sp_it->second - current_pos).length() > 0.15f) {
		moving_to_start = true;
		animator.playAnimation(walk_animation.c_str());
		if (!walk_sound.empty()) {
			walk_channel = Audio::Play(walk_sound, 0.5f, BASS_SAMPLE_LOOP);
		}
	}
	else {
		if (state_animations.count(new_state)) {
			animator.playAnimation(state_animations[new_state].c_str());
		}
		if (state_sounds.count(new_state)) {
			uint8_t flags = state_sound_loops[new_state] ? BASS_SAMPLE_LOOP : 0;
			active_state_channel = Audio::Play(state_sounds[new_state], state_sound_volumes[new_state], flags);
		}
	}




	current_waypoint = 0;
	//Find closest waypoint to the target (smoother paths)
	auto path_it = state_paths.find(new_state);
	if (path_it != state_paths.end() && !path_it->second.empty()) {
		float min_dist = (path_it->second[0] - current_pos).length();
		for (size_t i = 1; i < path_it->second.size(); ++i) {

			float dist = (path_it->second[i] - current_pos).length();
			if (dist < min_dist) {
				min_dist = dist;
				current_waypoint = i;
			}
		}
	}

	state_timer = 0.0f;

	if (state_yaws.count(new_state)) {
		target_yaw = state_yaws[new_state];
	}

	std::cout << "[Target AI] State changed to: " << new_state << std::endl;

	if (new_state == "WALK_TO_VCR") {
		vcr_obj = getVCRMesh();
		if (vcr_obj) {
			Vector3 vcr_pos = vcr_obj->model.getTranslation();
			vcr_floor_y = vcr_pos.y;
			vcr_scale = extractModelScale(vcr_obj->model);

			std::vector<Vector3> path;
			// Step down to the floor beside the desk first if starting elevated in the chair
			if (current_pos.y > vcr_floor_y + 0.1f) {
				path.push_back(Vector3(-12.0f, vcr_floor_y, 0.0f));
			}
			path.push_back(Vector3(vcr_pos.x, vcr_floor_y, vcr_pos.z));
			state_paths["WALK_TO_VCR"] = path;

			std::cout << "[Target AI] Walking to VCR at (" << vcr_pos.x << ", " << vcr_floor_y << ", " << vcr_pos.z << ")" << std::endl;
		}
		else {
			sendSignal("PATH_DONE");
		}
	}
	else if (new_state == "PICK_VCR") {
		if (!vcr_obj) vcr_obj = getVCRMesh();
		if (vcr_obj) {
			Vector3 pos = vcr_obj->model.getTranslation();
			vcr_floor_y = pos.y;
			vcr_scale = extractModelScale(vcr_obj->model);
			vcr_anchor_pos = Vector3(pos.x, vcr_floor_y, pos.z);
			vcr_start_yaw = extractModelYaw(vcr_obj->model);
			vcr_carry_blend = 0.0f;

			// Face the VCR while picking it up
			Vector3 to_vcr = vcr_anchor_pos - current_pos;
			if (fabs(to_vcr.x) > 0.001f || fabs(to_vcr.z) > 0.001f) {
				target_yaw = -atan2(to_vcr.x, to_vcr.z);
			}
		}
		std::cout << "[Target AI] Picking up VCR..." << std::endl;
	}
	else if (new_state == "CARRY_VCR") {
		vcr_carry_blend = 1.0f;
		std::cout << "[Target AI] Carrying VCR..." << std::endl;
	}
	else if (new_state == "DROP_VCR") {
		if (vcr_obj) {
			Vector3 forward(-sin(current_yaw), 0.0f, cos(current_yaw));
			forward.normalize();
			Vector3 drop_pos = current_pos + forward * 1.5f;
			vcr_anchor_pos = Vector3(drop_pos.x, vcr_floor_y, drop_pos.z);
			vcr_start_yaw = current_yaw + 90.0f * DEG2RAD;
			vcr_carry_blend = 1.0f;
		}
		std::cout << "[Target AI] Lowering VCR..." << std::endl;
	}
	else if (new_state == "FIX_FAN") {
		current_pos = Vector3(15.0, -1.0, 5.0);
	}
	else if (new_state == "RETURN_TO_DESK") {
		// Only finalize VCR floor placement if the target was actually handling/dropping the VCR
		if (vcr_carry_blend > 0.0f && vcr_obj) {
			vcr_obj->model.setIdentity();
			vcr_obj->model.translate(vcr_anchor_pos.x, vcr_floor_y, vcr_anchor_pos.z);
			vcr_obj->model.rotate(vcr_start_yaw, Vector3(0, 1, 0));
			vcr_obj->model.scale(vcr_scale.x, vcr_scale.y, vcr_scale.z);
		}
		vcr_carry_blend = 0.0f;
	}
	else if (new_state == "KILL" || new_state == "DEAD") {
		is_dead = true;
		if (new_state == "KILL") {
			std::cout << "[Target AI] Target eliminated! Level Complete." << std::endl;
		}
	}
}

bool Target::sendSignal(const std::string& signal) {
	auto state_it = transitions.find(current_state);
	if (state_it != transitions.end()) {
		auto signal_it = state_it->second.find(signal);
		if (signal_it != state_it->second.end()) {
			current_state = signal_it->second;
			onEnterState(current_state);
			return true;
		}
	}
	return false;
}

void Target::update(float delta_time) {
	//std::cout << "(" << current_pos.x << ", " << current_pos.y << ", " << current_pos.z << ") " << current_state << std::endl;
	animator.update(delta_time);

	if (moving_to_start) {
		Vector3 dest = state_start_positions[current_state];
		Vector3 diff = dest - current_pos;
		float dist = diff.length();
		float speed = state_speeds.count(current_state) ? state_speeds[current_state] : 10.0f;

		if (dist < 0.15f) {
			current_pos = dest;
			moving_to_start = false;
			state_timer = 0.0f;

			if (walk_channel != 0) {
				Audio::Stop(walk_channel);
				walk_channel = 0;
			}
			if (state_sounds.count(current_state)) {
				uint8_t flags = state_sound_loops[current_state] ? BASS_SAMPLE_LOOP : 0;
				active_state_channel = Audio::Play(state_sounds[current_state], state_sound_volumes[current_state], flags);
			}

			if (state_yaws.count(current_state)) {
				target_yaw = state_yaws[current_state];
			}
			if (state_animations.count(current_state)) {
				animator.playAnimation(state_animations[current_state].c_str());
			}
		}
		else {
			Vector3 dir = diff / dist;
			current_pos += dir * speed * delta_time;

			if (fabs(dir.x) > 0.001f || fabs(dir.z) > 0.001f) {
				target_yaw = -atan2(dir.x, dir.z);
			}
		}

		//Keep turning and updating transform while walking to start_pos
		current_yaw = smoothAngleTowards(current_yaw, target_yaw, turn_speed, delta_time);
		if (target_obj) {
			target_obj->model.setIdentity();
			target_obj->model.translate(current_pos.x, current_pos.y, current_pos.z);
			target_obj->model.rotate(current_yaw, Vector3(0, 1, 0));
			target_obj->model.scale(0.05f, 0.05f, 0.05f);
			target_obj->skeleton = &animator.getCurrentSkeleton();
			target_obj->update(delta_time);
		}
		return;
	}

	state_timer += delta_time;

	// 1. State timer (used by PICK_VCR, DROP_VCR, GO_CHAIR, and KILL)
	auto dur_it = state_durations.find(current_state);
	if (dur_it != state_durations.end() && state_timer >= dur_it->second) {
		Game_Level* gl = dynamic_cast<Game_Level*>(Game::instance->current_level);
		HackeableObject* fanHO = (gl && gl->rootHO) ? findHOByName(gl->rootHO, "fan") : nullptr;

		if (current_state == "USE_REMOTE") {
			std::string remote = fanHO ? fanHO->getValueByName("remote_controller", "Default") : "Default";

			Audio::Play("data/sounds/soft_click.wav", 0.9f);
			if (remote != "None") {
				turnOffFanFromTarget();
				gl->console->addLine(fanHO->name + ": Fan closed with remote");
				sendSignal("FAN_CLOSED");

			}
			else {
				sendSignal("REMOTE_FAILED");
			}
			return;
		}
		if (current_state == "FIX_FAN") {
			gl->console->addLine(fanHO->name + ": Fan closed manually");
			turnOffFanFromTarget();
		}
		sendSignal("TIMER_DONE");
		return;
	}

	// 2. Update VCR lift/lower blend synced to state duration
	if (current_state == "PICK_VCR") {
		float dur = state_durations.count("PICK_VCR") ? state_durations["PICK_VCR"] : (1.0f / vcr_lift_speed);
		vcr_carry_blend = (dur > 0.001f) ? std::min(1.0f, state_timer / dur) : 1.0f;
	}
	else if (current_state == "CARRY_VCR") {
		vcr_carry_blend = 1.0f;
	}
	else if (current_state == "DROP_VCR") {
		float dur = state_durations.count("DROP_VCR") ? state_durations["DROP_VCR"] : (1.0f / vcr_lift_speed);
		vcr_carry_blend = (dur > 0.001f) ? std::max(0.0f, 1.0f - (state_timer / dur)) : 0.0f;
	}
	else {
		vcr_carry_blend = 0.0f;
	}

	// 3. Waypoint movement (PICK_VCR and DROP_VCR have no path, so target stays in place)
	auto path_it = state_paths.find(current_state);
	if (path_it != state_paths.end() && current_waypoint < path_it->second.size()) {
		if (walk_channel == 0 && !walk_sound.empty()) {
			walk_channel = Audio::Play(walk_sound, 0.5f, BASS_SAMPLE_LOOP);
		}

		Vector3 target_wp = path_it->second[current_waypoint];
		Vector3 diff = target_wp - current_pos;
		bool is_final_vcr_step = (current_state == "WALK_TO_VCR" && current_waypoint == path_it->second.size() - 1);
		float dist = is_final_vcr_step ? sqrtf(diff.x * diff.x + diff.z * diff.z) : diff.length();
		float speed = state_speeds.count(current_state) ? state_speeds[current_state] : 3.0f;

		float reach_threshold = is_final_vcr_step ? 1.8f : 0.15f;

		if (dist < reach_threshold) {
			if (!is_final_vcr_step) {
				current_pos = target_wp;
			}
			else {
				current_pos.y = vcr_floor_y;
			}
			current_waypoint++;

			if (current_waypoint >= path_it->second.size()) {
				if (walk_channel != 0) {
					Audio::Stop(walk_channel);
					walk_channel = 0;
				}
				sendSignal("PATH_DONE");
			}
		}
		else {
			float total_dist = diff.length();
			if (total_dist > 0.0001f) {
				Vector3 dir = diff / total_dist;
				current_pos += dir * speed * delta_time;

				if (fabs(dir.x) > 0.001f || fabs(dir.z) > 0.001f) {
					target_yaw = -atan2(dir.x, dir.z);
				}
			}
		}
	}

	// 4. Smoothly interpolate current_yaw toward target_yaw
	current_yaw = smoothAngleTowards(current_yaw, target_yaw, turn_speed, delta_time);

	// 5. Smoothly lift, carry, or lower the VCR
	bool is_handling_vcr = (current_state == "PICK_VCR" || current_state == "CARRY_VCR" || current_state == "DROP_VCR");
	if (is_handling_vcr && vcr_obj && target_obj) {
		float eased = smoothStep01(vcr_carry_blend);

		Vector3 forward(-sin(current_yaw), 0.0f, cos(current_yaw));
		if (forward.length() < 0.001f) forward = Vector3(0, 0, 1);
		forward.normalize();

		Vector3 held_pos = current_pos + forward * vcr_forward_dist;
		held_pos.y = vcr_floor_y + vcr_carry_height;

		Vector3 final_pos = vcr_anchor_pos * (1.0f - eased) + held_pos * eased;

		float held_yaw = current_yaw + 90.0f * DEG2RAD;
		float yaw_diff = held_yaw - vcr_start_yaw;
		while (yaw_diff > PI)  yaw_diff -= 2.0f * PI;
		while (yaw_diff < -PI) yaw_diff += 2.0f * PI;
		float final_yaw = vcr_start_yaw + yaw_diff * eased;

		vcr_obj->model.setIdentity();
		vcr_obj->model.translate(final_pos.x, final_pos.y, final_pos.z);
		vcr_obj->model.rotate(final_yaw, Vector3(0, 1, 0));
		vcr_obj->model.scale(vcr_scale.x, vcr_scale.y, vcr_scale.z);
	}

	// 6. Update 3D model matrix
	if (target_obj) {
		target_obj->model.setIdentity();
		target_obj->model.translate(current_pos.x, current_pos.y, current_pos.z);
		target_obj->model.rotate(current_yaw, Vector3(0, 1, 0));
		target_obj->model.scale(0.05f, 0.05f, 0.05f);

		target_obj->skeleton = &animator.getCurrentSkeleton();
		target_obj->update(delta_time);
	}
}

void Target::render(Camera* camera) {
	if (!target_obj || !target_obj->mesh || !target_obj->material || !target_obj->material->shader)
		return;
	if (current_state.empty())
		return;

	camera->enable();

	glDisable(GL_BLEND);
	glEnable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);

	Shader* shader = target_obj->material->shader;
	shader->enable();

	shader->setUniform("u_color", target_obj->material->color);
	shader->setUniform("u_Kd", Vector3(1.0f, 1.0f, 1.0f));
	shader->setUniform("u_model", target_obj->model);
	shader->setUniform("u_camera_pos", camera->eye);
	shader->setUniform("u_camera_position", camera->eye);
	shader->setUniform("u_viewprojection", camera->viewprojection_matrix);

	// Match your room's light uniforms (or pull them from Game_Level if stored there)
	shader->setUniform("u_light_position", Game::instance->light->position);
	shader->setUniform("u_light_color", Game::instance->light->color);
	shader->setUniform("u_light_intensity", Game::instance->light->intensity);
	shader->setUniform("u_light_radius", Game::instance->light->radius);

	if (target_obj->material->diffuse) {
		shader->setTexture("u_texture", target_obj->material->diffuse, 0);
	}

	target_obj->mesh->renderAnimated(GL_TRIANGLES, &animator.getCurrentSkeleton());
	shader->disable();

	target_obj->mesh->renderBounding(target_obj->model, true);
}