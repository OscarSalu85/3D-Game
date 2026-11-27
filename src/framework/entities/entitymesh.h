#pragma once

#include "framework/includes.h"
#include "framework/framework.h"
#include "framework/entities/entity.h"
#include "graphics/material.h"
#include "graphics/mesh.h"

class Camera;

class EntityMesh : public Entity{

public:
	Mesh *mesh = nullptr;
	Material* material = nullptr;
	Texture* text = nullptr;
	Vector4 color = Vector4(1, 1, 1, 1);

	bool highlight = false;

	Skeleton* skeleton = nullptr;


	EntityMesh(Mesh *msh, Material *mat) : Entity()  {
		mesh = msh;
		material = mat;
	
	}; 			// Constructor
	virtual ~EntityMesh() {}; 	// Destructor


	void render(Camera* camera);
	void update(float delta_time);

};
