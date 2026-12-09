#include "framework/level.h"
#include "framework/utils.h"
#include "framework/input.h"
#include "game/game.h"
#include "framework/entities/world.h"
#include <algorithm>
#include "framework/scene_parser.h"

json* loadHOJson(const std::string& filepath);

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

static bool isPointInRect(Vector2 pt, float x, float y, float w, float h) {
	return pt.x >= x && pt.x <= x + w && pt.y >= y && pt.y <= y + h;
}

static void switchToGameLevel(int target_id) {
	if (!Game::instance) return;

	for (Level* lvl : Game::instance->levels) {
		if (lvl && lvl->id == target_id) {
			std::cout << "Level Loaded: " << lvl->name << std::endl;
			Game::instance->current_level = lvl;
			return;
		}
	}

	for (Level* lvl : Game::instance->levels) {
		if (dynamic_cast<Game_Level*>(lvl)) {
			std::cout << "Level Loaded: " << lvl->name << std::endl;
			Game::instance->current_level = lvl;
			return;
		}
	}
}

void restartGameLevel(int game_level_id) {
	BASS_Stop();
	BASS_Start();

	Game::instance->camera = nullptr;
	Game::instance->activeCameraHO = nullptr;

	if (World::instance && World::instance->root) {
		World::instance->root->children.clear();
		SceneParser parser;
		parser.parse("data/myscene.scene", World::instance->root);
	}

	json* ho_json = loadHOJson("data/hackeableObjects/ho.json");
	json* cam_json = loadHOJson("data/cameras.json");

	Level* fresh_level = new Game_Level(game_level_id, ho_json, cam_json);

	for (size_t i = 0; i < Game::instance->levels.size(); ++i) {
		if (Game::instance->levels[i]->id == game_level_id) {
			delete Game::instance->levels[i];
			Game::instance->levels[i] = fresh_level;
			Game::instance->current_level = nullptr;
			break;
		}
	}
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

static void getTutPrevRect(Vector2 window_size, float& out_x, float& out_y, float& out_w, float& out_h) {
	out_w = 180.0f;
	out_h = 44.0f;
	out_x = 60.0f;
	out_y = window_size.y - out_h - 40.0f;
}

static void getTutNextRect(Vector2 window_size, float& out_x, float& out_y, float& out_w, float& out_h) {
	out_w = 200.0f;
	out_h = 44.0f;
	out_x = window_size.x - out_w - 60.0f;
	out_y = window_size.y - out_h - 40.0f;
}

Game_Level::Game_Level(int id_new, json* ho_json, json* cam_json) : Level(id_new) {
	if (!ho_json || !cam_json) return;

	rootHO = HackeableObject::constructHackeableObjects(*ho_json);
	currentHO = rootHO;
	console = new Console();
	if (World::instance && World::instance->root) {
		HackeableObject::linkHackableObjectsToMeshes(rootHO, World::instance->root);
	}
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
	if (!g) return;

	g->drawUIQuad(g->ui_background, g->ui_shader, g->quad_mesh, width, height, pos_x, pos_y, false);
	if (!currentHO->enteringpassword) {
		g->drawUIQuad(g->ui_background_darker, g->ui_shader, g->quad_mesh, width, 40.0f, pos_x, pos_y, false);
	}

	if (Game::instance->activeCameraHO) {
		if (Game::instance->activeCameraHO->name == "sec_cam") {
			drawText(width - 320, 20, "WASD/Direction Keys to rotate\nEQ to change zoom", Vector3(1.0f, 1.0f, 1.0f), 2);
		}
		else if (Game::instance->activeCameraHO->name == "vcr") {
			drawText(width - 320, 20, "WASD/Direction Keys to move", Vector3(1.0f, 1.0f, 1.0f), 2);
		}
	}

	currentHO->render(width, height, 0, 0, true);
	if (console) console->render();
}

void Game_Level::update(double seconds_elapsed, Vector2 window_size) {
	if (!rootHO || !currentHO) return;

	bool game_sound = (Game::instance && Game::instance->activeCameraHO != nullptr && Game::instance->current_level->id == 3);
	BASS_SetConfig(BASS_CONFIG_GVOL_SAMPLE, game_sound ? 10000 : 0);

	if (target) {
		target->update((float)seconds_elapsed);

		if (target->is_dead) {

			death_timer += (float)seconds_elapsed;
			if (death_timer >= end_delay) 
			{
				restartGameLevel(3);
				Game::instance->camera = nullptr;
				Game::instance->activeCameraHO = nullptr;
				switchToGameLevel(5);
				BASS_SetConfig(BASS_CONFIG_GVOL_SAMPLE, 0);

				Game::instance->theme_channel = 0;
				HSTREAM stream = BASS_StreamCreateFile(FALSE, "data/sounds/theme1.wav", 0, 0, BASS_SAMPLE_LOOP);
				if (stream != 0) {
					BASS_ChannelSetAttribute(stream, BASS_ATTRIB_VOL, 0.02f);
					BASS_ChannelPlay(stream, FALSE);
					Game::instance->theme_channel = stream;
				}

				return;
			}
		}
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

Tutorial_Level::Tutorial_Level(int id_new) : Level(id_new) {
	slides = {
		{
			"1. HACKABLE OBJECTS & TABS",
			"- accesible_objects: Browse connected devices.\n"
			"  Green devices are open; Red devices require a password.\n"
			"- content: Read emails/notes for clues and adjust config files (<< / >>).\n"
			"- functions: Trigger device actions in the real world."
		},
		{
			"2. CAMERA, ROBOT & PASSWORD CONTROLS",
			"- Security Camera: Use WASD / Arrows to rotate, Q / E to zoom.\n"
			"- Vacuum Robot (VCR): Use WASD / Arrows to drive and bump objects.\n"
			"- Locked Devices: Type the password on your keyboard and click Send."
		},
		{
			"3. MISSION OBJECTIVE",
			"- Check the right-hand terminal for live system feedback.\n"
			"- Combine clues, config tweaks, and device functions to eliminate the target.\n"
			"- There is no game over - experiment until you find the right chain."
		}
	};
}

void Tutorial_Level::update(double seconds_elapsed, Vector2 window_size) {
	if (slides.empty()) return;

	Vector2 mp = Input::mouse_position;

	if (current_slide > 0) {
		float px, py, pw, ph;
		getTutPrevRect(window_size, px, py, pw, ph);
		prev_hovered = isPointInRect(mp, px, py, pw, ph);
		if (prev_hovered && Input::wasMousePressed(SDL_BUTTON_LEFT)) {
			--current_slide;
			return;
		}
	}
	else {
		prev_hovered = false;
	}

	float nx, ny, nw, nh;
	getTutNextRect(window_size, nx, ny, nw, nh);
	next_hovered = isPointInRect(mp, nx, ny, nw, nh);
	if (next_hovered && Input::wasMousePressed(SDL_BUTTON_LEFT)) {
		if (current_slide + 1 < slides.size()) {
			++current_slide;
		}
		else {
			current_slide = 0;
			switchToGameLevel(game_level_id);
		}
	}
}

void Tutorial_Level::render(Vector2 window_size) {
	if (slides.empty()) return;

	Game* g = Game::instance;
	float panel_x = 60.0f;
	float panel_y = 70.0f;
	float panel_w = window_size.x - 120.0f;
	float panel_h = window_size.y - 180.0f;

	if (g) {
		g->drawUIQuad(g->ui_background, g->ui_shader, g->quad_mesh, panel_w, panel_h, panel_x, panel_y, false);
		g->drawUIQuad(g->ui_background_darker, g->ui_shader, g->quad_mesh, panel_w, 48.0f, panel_x, panel_y, false);
	}

	const Slide& slide = slides[current_slide];
	std::string counter = std::to_string(current_slide + 1) + " / " + std::to_string(slides.size());

	drawText(panel_x + 20.0f, panel_y + 14.0f, slide.title, Vector3(0.4f, 1.0f, 0.6f), 2.0f);
	drawText(panel_x + panel_w - 90.0f, panel_y + 14.0f, counter, Vector3(1.0f, 1.0f, 1.0f), 2.0f);

	float scale = 1.6f;
	float available_w = std::max(panel_w - 60.0f, 100.0f);
	size_t max_chars = std::max((size_t)(available_w / (8.0f * scale)), (size_t)16);
	std::string wrapped_body = wrapChatText(slide.body, max_chars);

	drawText(panel_x + 30.0f, panel_y + 80.0f, wrapped_body, Vector3(1.0f, 1.0f, 1.0f), scale);

	if (current_slide > 0) {
		float px, py, pw, ph;
		getTutPrevRect(window_size, px, py, pw, ph);
		if (g) g->drawUIQuad(g->ui_background_darker, g->ui_shader, g->quad_mesh, pw, ph, px, py, false);
		Vector3 p_col = prev_hovered ? Vector3(0.5f, 0.5f, 0.5f) : Vector3(1.0f, 1.0f, 1.0f);
		drawText(px + 20.0f, py + 12.0f, "< Prev", p_col, 2.0f);
	}

	float nx, ny, nw, nh;
	getTutNextRect(window_size, nx, ny, nw, nh);
	if (g) g->drawUIQuad(g->ui_background_darker, g->ui_shader, g->quad_mesh, nw, nh, nx, ny, false);
	Vector3 n_col = next_hovered ? Vector3(0.5f, 0.5f, 0.5f) : Vector3(1.0f, 1.0f, 1.0f);
	std::string next_label = (current_slide + 1 < slides.size()) ? "Next >" : "Start Game";
	drawText(nx + 20.0f, ny + 12.0f, next_label, n_col, 2.0f);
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
	bool left_clicked = Input::wasMousePressed(SDL_BUTTON_LEFT);

	if (!finished) {
		float skip_x, skip_y, skip_w, skip_h;
		getSkipIntroButtonRect(window_size, skip_x, skip_y, skip_w, skip_h);
		skip_button_hovered = isPointInRect(mp, skip_x, skip_y, skip_w, skip_h);
		if (skip_button_hovered && left_clicked) {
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
		if (go_button_hovered && left_clicked) {
			switchToGameLevel(game_level_id);
			return;
		}
	}
	else {
		go_button_hovered = false;
	}

	if (finished || messages.empty()) return;

	// Advance immediately when clicking anywhere outside the Skip button
	if (left_clicked && !skip_button_hovered) {
		message_timer = 0.0f;
		if (current_index + 1 < messages.size()) {
			++current_index;
		}
		else {
			finished = true;
		}
		return;
	}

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

		drawText(40.0f, window_size.y - 48.0f, "Click to continue...", Vector3(0.7f, 0.7f, 0.7f), 1.5f);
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
