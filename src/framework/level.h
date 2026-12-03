#pragma once

#include "framework/includes.h"
#include "framework/framework.h"
#include "framework/entities/entitymesh.h"
#include "framework/entities/content.h"
#include "framework/entities/functions.h"
#include "framework/ui.h"
#include "framework/entities/hackeableobject.h"
#include "framework/extra/json.h"
#include "framework/entities/target.h"
#include "framework/console.h"

using json = nlohmann::json;

class Level {
public:
	std::string name;
	int id;

	Level(int id_new) : id(id_new) {}
	virtual ~Level() = default;

	virtual void render(Vector2 window_size) = 0;
	virtual void update(double seconds_elapsed, Vector2 window_size) = 0;

	virtual HackeableObject* getCurrentHO() { return nullptr; }
	virtual void setCurrentHO(HackeableObject* ho) {}
};

class Game_Level : public Level {
public:
	HackeableObject* currentHO = nullptr;
	HackeableObject* rootHO = nullptr;
	HackeableObject* activeCameraHO = nullptr;
	Console *console;

	Target* target = nullptr;

	Game_Level(int id_new) : Level(id_new) {}
	Game_Level(int id_new, json* ho_json, json* cam_json);

	void render(Vector2 window_size) override;
	void update(double seconds_elapsed, Vector2 window_size) override;

	HackeableObject* getCurrentHO() override { return currentHO; }
	void setCurrentHO(HackeableObject* ho) override { currentHO = ho; }
};

class Menu_Level : public Level {
public:
	UI* menu = nullptr;

	Menu_Level(int id_new) : Level(id_new) {}
	Menu_Level(int id_new, UI* ui) : Level(id_new), menu(ui) {}

	void render(Vector2 window_size) override;
	void update(double seconds_elapsed, Vector2 window_size) override;
};