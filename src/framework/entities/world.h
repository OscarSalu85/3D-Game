#pragma once

#include "framework/entities/entity.h"

class World {
public:
	static World* instance;

	Entity* root;

	World();
	~World();

	std::vector<Entity*> getAllEntities();
};