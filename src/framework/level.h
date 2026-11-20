#pragma once

#include "framework/includes.h"
#include "framework/framework.h"
#include "framework/entities/entitymesh.h"
#include "framework/entities/content.h"
#include "framework/entities/functions.h"
#include "framework/entities/content.h"
#include "framework/entities/hackeableobject.h"
#include "framework/extra/json.h"


using json = nlohmann::json;

class Level {
public:
	Level() {};
	virtual ~Level() {};
	std::string name;
	int id;

	HackeableObject* currentHO = nullptr;
	HackeableObject* rootHO = nullptr;

	HackeableObject* activeCameraHO = nullptr;

	Level(int id_new, json* ho_json, json* cam_json);
	void render(Vector2 window_size);
	void update(double seconds_elapsed, Vector2 window_size);

};