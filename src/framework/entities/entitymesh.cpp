#include "entitymesh.h"
#include "framework/camera.h"
#include "graphics/shader.h"
#include "game/game.h"

#include <algorithm>

void EntityMesh::render(Camera* camera)
{
	//std::cout << "Rendering entity: " << this->name << std::endl;
	glDisable(GL_BLEND);
	glEnable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);

	//std::cout << "load shader: " << std::endl;
	Shader* shader = nullptr;
	//shader = this->material->shader;
	if (skeleton && this->material && this->material->shader) {
		shader = this->material->shader;
	}
	else {
		shader = Game::instance->shader;
	}

	shader->enable();
	//std::cout << "Set uniforms: " << std::endl;
	shader->setUniform("u_color", color);
	shader->setUniform("u_model", model);

	if (skeleton) {
		// Animated path (skinning.vs + texture.fs)
		shader->setUniform("u_camera_pos", camera->eye);
		shader->setUniform("u_viewprojection", camera->viewprojection_matrix);
		shader->setUniform("u_light_position", Game::instance->light->position);
		shader->setUniform("u_light_color", Game::instance->light->color);
		shader->setUniform("u_light_intensity", Game::instance->light->intensity);
		shader->setUniform("u_light_radius", Game::instance->light->radius);

		if (material && material->diffuse) {
			shader->setTexture("u_texture", material->diffuse, 0);
		}

		mesh->renderAnimated(GL_TRIANGLES, skeleton);
	}
	else {
		//Lights
		shader->setUniform("u_light_position", Game::instance->light->position);
		shader->setUniform("u_light_color", Game::instance->light->color);
		shader->setUniform("u_light_intensity", Game::instance->light->intensity);
		shader->setUniform("u_light_radius", Game::instance->light->radius);

		shader->setUniform("u_camera_position", camera->eye);
		shader->setUniform("u_viewprojection", camera->viewprojection_matrix);

		/*
		Texture* active_texture = text ? text : (material ? material->diffuse : nullptr);
		if (active_texture) {
			shader->setTexture("u_texture", active_texture, 0);
		}
		*/

		shader->setUniform("u_Kd", Vector3(1.0f, 1.0f, 1.0f));

		// Do the draw call
		mesh->render(GL_TRIANGLES);
	}

	

	Vector3 pos = model.getTranslation();
	//std::cout << "Entity " << name << " position: " << pos.x << ", " << pos.y << ", " << pos.z << std::endl;

	//mesh->renderBounding(this->model,true);
	if (highlight) {
		mesh->renderBounding(this->model, false);
	}

	// Disable shader
	shader->disable();
}

void EntityMesh::update(float delta_time)
{
	for (int i = 0; i < children.size(); ++i) {
		children[i]->update(delta_time);
	}
}
