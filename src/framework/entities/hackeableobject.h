#pragma once

#include "framework/includes.h"
#include "framework/framework.h"
#include "framework/entities/entitymesh.h"
#include "framework/entities/content.h"
#include "framework/entities/functions.h"
#include "framework/entities/content.h"

class HackeableObject {
public:
	HackeableObject() {};           
	virtual ~HackeableObject() {};  
	std::string name;

	bool open = true;
	std::string password = "";

	HackeableObject* parent = nullptr;
	std::vector<HackeableObject*> accessibleObjects;
	std::vector<Content*> files;

	EntityMesh* object = nullptr;

	void render(float w, float h, float x, float y);

};

