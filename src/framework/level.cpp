#include "framework/level.h"
#include "framework/utils.h"
#include "framework/input.h"
#include "game/game.h"
#include "framework/entities/world.h"
#include <algorithm>

Game_Level::Game_Level(int id_new, json* ho_json, json* cam_json) : Level(id_new) {
	if (!ho_json || !cam_json) return;

	rootHO = HackeableObject::constructHackeableObjects(*ho_json);
	currentHO = rootHO;
	console = new Console();
	HackeableObject::linkHackableObjectsToMeshes(rootHO, World::instance->root);
	HackeableObject::linkCamerasToHackableObjects(rootHO, *cam_json);

	target = new Target();
	target->loadFromFile("data/automata1.json");
}

void Game_Level::render(Vector2 window_size) {
	if (!currentHO) return;

	float width = (float)window_size.x;
	float height = (float)window_size.y / 3.0f;
	float pos_x = 0.0f;
	float pos_y = (float)window_size.y - height;

	Game* g = Game::instance;
	g->drawUIQuad(g->ui_background, g->ui_shader, g->quad_mesh, width, height, pos_x, pos_y, false);
	if (!currentHO->enteringpassword) {
		g->drawUIQuad(g->ui_background_darker, g->ui_shader, g->quad_mesh, width, 40.0f, pos_x, pos_y, false);
	}
	if (Game::instance->activeCameraHO) {
		if (Game::instance->activeCameraHO->name == "sec_cam") {
			drawText(width - 220, 20, "WASD to rotate\nEQ to change zoom", Vector3(1.0f, 1.0f, 1.0f), 2);
		}
		else if (Game::instance->activeCameraHO->name == "vcr") {
			drawText(width - 160,20, "WASD to move", Vector3(1.0f, 1.0f, 1.0f), 2);
		}
	}
	currentHO->render(width, height, 0, 0, true);
	console->render();
}

void Game_Level::update(double seconds_elapsed, Vector2 window_size) {
	if (!rootHO || !currentHO) return;

	if (target) {
		target->update((float)seconds_elapsed);
	}

	HackeableObject::updateHackableObjectFunctions(rootHO, (float)seconds_elapsed);

	float width = (float)window_size.x;
	float height = (float)window_size.y / 3.0f;
	currentHO->update(width, height, 0, 0, true);
}

void Menu_Level::render(Vector2 window_size) {
	if (menu) menu->render();
}

void Menu_Level::update(double seconds_elapsed, Vector2 window_size) {
	if (menu) menu->update();
}

void Tutorial_Level::render(Vector2 window_size) {

}

void Tutorial_Level::update(double seconds_elapsed, Vector2 window_size) {

}

static std::string wrapChatText(const std::string& text, size_t max_chars_per_line) {
	if (max_chars_per_line == 0) return text;

	std::string result;
	size_t start = 0;

	while (start < text.size()) {
		size_t newline_pos = text.find('\n', start);
		std::string paragraph = (newline_pos == std::string::npos)
			? text.substr(start)
			: text.substr(start, newline_pos - start);

		size_t line_start = 0;
		while (line_start < paragraph.size()) {
			size_t remaining = paragraph.size() - line_start;
			if (remaining <= max_chars_per_line) {
				result += paragraph.substr(line_start);
				break;
			}

			size_t break_pos = paragraph.rfind(' ', line_start + max_chars_per_line);
			if (break_pos == std::string::npos || break_pos <= line_start) {
				result += paragraph.substr(line_start, max_chars_per_line);
				line_start += max_chars_per_line;
			}
			else {
				result += paragraph.substr(line_start, break_pos - line_start);
				line_start = break_pos + 1;
			}
			result += '\n';
		}

		if (newline_pos == std::string::npos) break;
		result += '\n';
		start = newline_pos + 1;
	}

	return result;
}

static size_t countLines(const std::string& text) {
	if (text.empty()) return 1;
	size_t lines = 1;
	for (char c : text) {
		if (c == '\n') ++lines;
	}
	return lines;
}

static void getIntroButtonRect(Vector2 window_size, float& out_x, float& out_y, float& out_w, float& out_h) {
	out_w = 220.0f;
	out_h = 44.0f;
	out_x = window_size.x - out_w - 40.0f;
	out_y = window_size.y - out_h - 36.0f;
}

static void getSkipIntroButtonRect(Vector2 window_size, float& out_x, float& out_y, float& out_w, float& out_h) {
	out_w = 220.0f;
	out_h = 44.0f;
	out_x = window_size.x - out_w - 40.0f;
	out_y = 36.0f;
}

static bool isPointInRect(Vector2 pt, float x, float y, float w, float h) {
	return pt.x >= x && pt.x <= x + w && pt.y >= y && pt.y <= y + h;
}

static void switchToGameLevel(int target_id) {
	for (const auto& level : Game::instance->levels) {
		if (level->id == target_id) {
			std::cout << "Level Loaded: " << level->name << std::endl;
			Game::instance->current_level = level;
			break;
		}
	}
}

Intro_Level::Intro_Level(int id_new, json* intro_json) : Level(id_new) {
	if (!intro_json) return;

	const json& root = *intro_json;
	if (!root.contains("messages") || !root["messages"].is_array()) return;

	for (const auto& msg : root["messages"]) {
		if (!msg.is_object()) continue;

		Message m;
		m.user = msg.value("user", "");
		m.content = msg.value("content", "");
		messages.push_back(m);
	}
}

void Intro_Level::update(double seconds_elapsed, Vector2 window_size) {
	Vector2 mp = Input::mouse_position;

	if (!finished) {
		float skip_x, skip_y, skip_w, skip_h;
		getSkipIntroButtonRect(window_size, skip_x, skip_y, skip_w, skip_h);
		skip_button_hovered = isPointInRect(mp, skip_x, skip_y, skip_w, skip_h);
		if (skip_button_hovered && Input::wasMousePressed(SDL_BUTTON_LEFT)) {
			switchToGameLevel(game_level_id);
			return;
		}
	}
	else {
		skip_button_hovered = false;
	}

	if (finished) {
		float btn_x, btn_y, btn_w, btn_h;
		getIntroButtonRect(window_size, btn_x, btn_y, btn_w, btn_h);

		go_button_hovered = isPointInRect(mp, btn_x, btn_y, btn_w, btn_h);
		if (go_button_hovered && Input::wasMousePressed(SDL_BUTTON_LEFT)) {
			switchToGameLevel(game_level_id);
			return;
		}
	}
	else {
		go_button_hovered = false;
	}

	if (finished || messages.empty()) return;

	message_timer += static_cast<float>(seconds_elapsed);

	if (message_timer >= message_duration) {
		message_timer = 0.0f;
		if (current_index + 1 < messages.size()) {
			++current_index;
		}
		else {
			finished = true;
		}
	}
}

void Intro_Level::render(Vector2 window_size) {
	if (!messages.empty()) {
		float scale = 1.5f;
		float margin_x = 40.0f;
		float start_y = 60.0f;
		float line_step = 22.0f * scale;
		float message_gap = 10.0f * scale;

		float available_width = std::max(window_size.x - margin_x * 2.0f, 100.0f);
		float char_width = 8.0f * scale;
		size_t max_chars = std::max((size_t)(available_width / char_width), (size_t)12);

		float cur_y = start_y;

		for (size_t idx = 0; idx <= current_index && idx < messages.size(); ++idx) {
			const Message& msg = messages[idx];
			std::string full_line = msg.user + ": " + msg.content;
			std::string wrapped = wrapChatText(full_line, max_chars);

			Vector3 color(1.0f, 1.0f, 1.0f);
			if (msg.user == "ReaperNet") {
				color = Vector3(0.4f, 1.0f, 0.6f);
			}
			else if (msg.user == "Crypto-Wallet") {
				color = Vector3(1.0f, 0.85f, 0.2f);
			}

			drawText(margin_x, cur_y, wrapped, color, scale);

			size_t lines_used = countLines(wrapped);
			cur_y += lines_used * line_step + message_gap;
		}
	}

	if (!finished) {
		float skip_x, skip_y, skip_w, skip_h;
		getSkipIntroButtonRect(window_size, skip_x, skip_y, skip_w, skip_h);

		if (Game::instance) {
			Game* g = Game::instance;
			g->drawUIQuad(g->ui_background_darker, g->ui_shader, g->quad_mesh, skip_w, skip_h, skip_x, skip_y, false);
		}

		Vector3 skip_color = skip_button_hovered ? Vector3(0.5f, 0.5f, 0.5f) : Vector3(1.0f, 1.0f, 1.0f);
		drawText(skip_x + 12.0f, skip_y + 12.0f, skip_button_label, skip_color, 2.0f);
	}

	if (finished) {
		float btn_x, btn_y, btn_w, btn_h;
		getIntroButtonRect(window_size, btn_x, btn_y, btn_w, btn_h);

		if (Game::instance) {
			Game* g = Game::instance;
			g->drawUIQuad(g->ui_background_darker, g->ui_shader, g->quad_mesh, btn_w, btn_h, btn_x, btn_y, false);
		}

		Vector3 btn_color = go_button_hovered ? Vector3(0.5f, 0.5f, 0.5f) : Vector3(1.0f, 1.0f, 1.0f);
		drawText(btn_x + 12.0f, btn_y + 12.0f, go_button_label, btn_color, 2.0f);
	}
}