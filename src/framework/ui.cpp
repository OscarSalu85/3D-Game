#include "framework/ui.h"
#include "framework/input.h"
#include "game/game.h"

using json = nlohmann::json;
#include <fstream>
#include <iostream>

json* loadHOJson(const std::string& filepath);

UI::UI(std::string json_file) {
	json ui_json = *loadHOJson(json_file);
	if (ui_json.contains("ui_elements") && ui_json["ui_elements"].is_array()) {
		for (const auto& element : ui_json["ui_elements"]) {
			UI_Element *el;
			std::string type = element.value("type", "");
			if (type == "title") {
				UI_Title *title = new UI_Title();
				el = title;
			}
			else if (type == "button") {
				UI_Button* button = new UI_Button();

				if (element.contains("on_top_color") && element["on_top_color"].is_array()) {
					button->x_size = element.value("x_size", 0);
					button->y_size = element.value("y_size", 0);
					button->on_Top_Color.x = element["on_top_color"][0];
					button->on_Top_Color.y = element["on_top_color"][1];
					button->on_Top_Color.z = element["on_top_color"][2];
				}
				std::string function = element.value("function", "");
				if (function == "load_level") {
					UI_Load_Level_Function* llfunction = new UI_Load_Level_Function();
					llfunction->idx = element.value("level_id", 0);
					button->function = dynamic_cast<UI_Function*>(llfunction);
				}
				el = button;
			}

			el->type = type;
			el->name = element.value("name", "");

			el->size_font = element.value("size_font", 1);
			el->center_x_offset = element.value("center_x_offset_%", 0.0f);
			el->center_y_offset = element.value("center_y_offset_%", 0.0f);

			if (element.contains("color") && element["color"].is_array()) {
				el->Color.x = element["color"][0];
				el->Color.y = element["color"][1];
				el->Color.z = element["color"][2];
			}

			el->name = element.value("text", "");
			this->ui_elements.push_back(el);
		}
	}
}

void UI::render() {
	for (UI_Element *ui_el : ui_elements) {
		ui_el->render(0,0);
	}

};

void UI::update() {
	for (UI_Element* ui_el : ui_elements) {
		ui_el->update(0,0);
	}
};

void UI_Title::render(float dx, float dy) {
	float height = Game::instance->window_height;
	float width = Game::instance->window_width;
	float center_x = width * this->center_x_offset / 100 + dx;
	float center_y = height * this->center_y_offset / 100 + dy;


	drawText(center_x - (this->name.size()*this->size_font)*5/2, center_y, this->name, this->Color, this->size_font);
};
void UI_Title::update(float dx, float dy) {

};

bool UI_Button::isInsideBox(float dx, float dy) {
	Vector2 mp = Input::mouse_position;
	float height = Game::instance->window_height;
	float width = Game::instance->window_width;
	float center_x = width * this->center_x_offset / 100 + dx;
	float center_y = height * this->center_y_offset / 100 + dy;

	float min_x = center_x - this->x_size / 2;
	float max_x = center_x + this->x_size / 2;

	float min_y = center_y - this->y_size / 2;
	float max_y = center_y + this->y_size / 2;
	

	if (mp.x >= min_x && mp.x <= max_x && mp.y >= min_y && mp.y <= max_y) {
		return true;
	}
	return false;
}

Vector3 whichColor(bool ontop, Vector3 ontopcolor, Vector3 notontopcolor);

void UI_Button::render(float dx, float dy) {
	float height = Game::instance->window_height;
	float width = Game::instance->window_width;
	float center_x = width * this->center_x_offset / 100 + dx;
	float center_y = height * this->center_y_offset / 100 + dy;

	float min_x = center_x - this->x_size / 2;
	float max_x = center_x + this->x_size / 2;

	float min_y = center_y - this->y_size / 2;
	float max_y = center_y + this->y_size / 2;

	Vector3 color = whichColor(this->on_top,this->on_Top_Color,this->Color);

	drawText(min_x, center_y, this->name, color, this->size_font);
};
void UI_Button::update(float dx, float dy) {
	if (isInsideBox(dx, dy)) {
		this->on_top = true;
		if (Input::wasMousePressed(SDL_BUTTON_LEFT)) {
			std::cout << "Button pressed: " << this->name << std::endl;
			this->function->execute();
		}
	}
	else this->on_top = false;
};

void UI_Load_Level_Function::execute() {
	for (const auto& level : Game::instance->levels) {
		if (level->id == this->idx) {
			std::cout << "Level Loaded: "<< level->name << std::endl;
			Game::instance->current_level = level;
			break;
		}
	}
};
