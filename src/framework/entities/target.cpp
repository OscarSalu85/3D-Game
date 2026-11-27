#include "target.h"
#include <fstream>
#include "framework/entities/world.h"

//load automata from json file
bool Target::loadFromFile(const std::string& state_machine) {
	std::ifstream file(state_machine);
	if (!file.is_open()) return false;

	json data;
	file >> data;

	current_state = data.value("initial_state", "");
	transitions.clear();
	state_animations.clear();

	if (data.contains("states")) {
		for (auto& [state_name, state_data] : data["states"].items()) {
			if (state_data.contains("animation")) {
				state_animations[state_name] = state_data["animation"].get<std::string>();
			}
			if (state_data.contains("speed")) {
				state_speeds[state_name] = state_data["speed"].get<float>();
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
		}
	}

	Material* mat;
	mat = new Material();
	mat->shader = Shader::Get("data/shaders/skinning.vs", "data/shaders/texture.fs");
	mat->color = Vector4(1.f);
	mat->diffuse = Texture::Get("data/Testing Animations/target.png");

	Mesh* mesh = Mesh::Get("data/Testing Animations/target.mesh"); 
	target_obj = new EntityMesh(mesh, mat);

	target_obj->model.setIdentity();
	target_obj->model.scale(0.06f, 0.06f, 0.06f);
	target_obj->model.translate(-200.f, -60.f, 0.f);
	target_obj->model.rotate(180.0f * DEG2RAD, Vector3(0, 1, 0));

	//if JSON has no "animation" field per state yet
	if (state_animations.empty()) {
		state_animations[current_state] = "data/Testing Animations/target_walking.skanim";
	}

	if (state_animations.count(current_state)) {
		animator.playAnimation(state_animations[current_state].c_str());
	}
	target_obj->skeleton = &animator.getCurrentSkeleton();

	World::instance->root->addChild(target_obj);
	


	return true;
}

//change state if current state accepts this signal
bool Target::sendSignal(const std::string& signal) {
	auto state_it = transitions.find(current_state);
	if (state_it != transitions.end()) {
		auto signal_it = state_it->second.find(signal);
		if (signal_it != state_it->second.end()) {
			current_state = signal_it->second;

			auto anim_it = state_animations.find(current_state);
			if (anim_it != state_animations.end()) {
				animator.playAnimation(anim_it->second.c_str());
			}
			return true;
		}
	}
	return false;
}

void Target::update(float delta_time) {
	animator.update(delta_time);

	auto path_it = state_paths.find(current_state);
	if (path_it != state_paths.end() && current_waypoint < path_it->second.size()) {
		Vector3 target_wp = path_it->second[current_waypoint];
		Vector3 diff = target_wp - current_pos;
		float dist = diff.length();
		float speed = state_speeds.count(current_state) ? state_speeds[current_state] : 3.0f;

		if (dist < 0.1f) {
			current_pos = target_wp;
			current_waypoint++;
			
			if (current_waypoint >= path_it->second.size()) {
				sendSignal("FAN_CLOSED");
				current_waypoint = 0;
			}
		}
		else {
			Vector3 dir = diff / dist;
			current_pos += dir * speed * delta_time;

			//face movement direction on Y axis
			if (fabs(dir.x) > 0.001f || fabs(dir.z) > 0.001f) {
				current_yaw = -atan2(dir.x, dir.z);
			}
		}
	}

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
	shader->setUniform("u_model", target_obj->model);
	shader->setUniform("u_camera_pos", camera->eye);
	shader->setUniform("u_viewprojection", camera->viewprojection_matrix);

	if (target_obj->material->diffuse) {
		shader->setTexture("u_texture", target_obj->material->diffuse, 0);
	}

	target_obj->mesh->renderAnimated(GL_TRIANGLES, &animator.getCurrentSkeleton());
	shader->disable();

	target_obj->mesh->renderBounding(target_obj->model, true);
}






