#include "entitymesh.h"
#include "framework/camera.h"
#include "graphics/shader.h"

#include <algorithm>

void EntityMesh::render(Camera* camera)
{
	glDisable(GL_BLEND);
	glEnable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);

	Shader *shader = material->shader;

	shader->enable();
	shader->setUniform("u_color", Vector4(1, 1, 1, 1));
	shader->setUniform("u_model", model);
	shader->setUniform("u_viewprojection", camera->viewprojection_matrix);
	shader->setTexture("u_texture", material->diffuse, 0);

	// Do the draw call
	mesh->render(GL_TRIANGLES);

	// Disable shader
	shader->disable();
}

void EntityMesh::update(float delta_time)
{
	for (int i = 0; i < children.size(); ++i) {
		children[i]->update(delta_time);
	}
}
