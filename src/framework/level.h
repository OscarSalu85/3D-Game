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
#include "framework/intro.h"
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
	Console* console = nullptr;

	Target* target = nullptr;

	float death_timer = 0.0f;
	float end_delay = 3.0f; 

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

class Tutorial_Level : public Level {
public:
	struct Slide {
		std::string title;
		std::string body;
	};

	std::vector<Slide> slides;
	size_t current_slide = 0;

	bool prev_hovered = false;
	bool next_hovered = false;
	int game_level_id = 3;

	Tutorial_Level(int id_new);

	void render(Vector2 window_size) override;
	void update(double seconds_elapsed, Vector2 window_size) override;
};

class Intro_Level : public Level {
public:
	std::vector<Message> messages;
	size_t current_index = 0;
	float message_timer = 0.0f;
	float message_duration = 5.5f;
	bool finished = false;

	std::string skip_button_label = "Skip Intro";
	bool skip_button_hovered = false;

	std::string go_button_label = "Access IP";
	bool go_button_hovered = false;
	int game_level_id = 4;

	Intro_Level(int id_new) : Level(id_new) {}
	Intro_Level(int id_new, json* intro_json);

	void render(Vector2 window_size) override;
	void update(double seconds_elapsed, Vector2 window_size) override;
};
