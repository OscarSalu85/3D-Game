#include "framework/entities/hackeableobject.h"
#include "framework/utils.h"
#include "framework/input.h"
#include "game/game.h"

#define TABMARGIN 200.f
#define MARGIN 30.f
#define NOTONTOPTAB Vector3(1, 1, 1);
#define ONTOPTAB Vector3(0.5, 0.5, 0.5);
#define OPEN Vector3(0, 1, 0);
#define CLOSED Vector3(1, 0, 0);
#define ONTOPOPEN Vector3(0, 0.5, 0);
#define ONTOPCLOSED Vector3(0.5, 0, 0);

void HackeableObject::render(float w, float h, float x, float y, bool root) {
	if (root) {
		int i = 1;
		Vector3 tabcolor = NOTONTOPTAB;
		if (ontopao) {
			tabcolor = ONTOPTAB;
		}

		drawText(x + MARGIN / 2, y + h * 2 + MARGIN / 2, "accesible_objects", tabcolor, 2);
		if (this->files.size() != 0)
		{
			tabcolor = NOTONTOPTAB;
			if (ontopfiles) {
				tabcolor = ONTOPTAB;
			}
			drawText(x + MARGIN / 2 + TABMARGIN * i, y + h * 2 + MARGIN / 2, "content", tabcolor, 2);
			i++;
		}

		if (tab == "files") {
			int i = 0;
			for (const auto& file : this->files) {
				Vector3 tabcolor = NOTONTOPTAB;
				if (file->ontop) {
					tabcolor = ONTOPTAB;
				}
				drawText(MARGIN + x + MARGIN / 2, MARGIN + y + h * 2 + MARGIN / 2 + i, file->name, tabcolor, 2);
				i += 30;
			}
		}
		if (tab == "textfile") {
			tabcolor = NOTONTOPTAB;
			drawText(MARGIN + x + MARGIN / 2, MARGIN + y + h * 2 + MARGIN / 2, ((TextContent*)this->currentContent)->text, tabcolor, 2);
		}
	}

	if (tab == "accobjs") {
		Vector3 color = OPEN;
		if (ontop) color = ONTOPOPEN;
		if (!this->open) {
			color = CLOSED;
			if (ontop) color = ONTOPCLOSED;
		}
		drawText(MARGIN + x + MARGIN / 2, MARGIN + y + h * 2 + MARGIN / 2, this->name, color, 2);
		//if (this->accessibleObjects.size() != 0 && this->open){
		if (this->accessibleObjects.size() != 0) {
			int i = 0;
			for (const auto& child : this->accessibleObjects) {
				i += 30;
				child->render(w, h, x + MARGIN, y + i, false);
			}
		}
	}
}

void HackeableObject::update(float w, float h, float x, float y, bool root) {
	Vector2 mp = Input::mouse_position;
	if (root) {
		int i = 1;
		Vector3 tabcolor = NOTONTOPTAB;
		if (mp.y > h * 2 && mp.y < h * 2 + MARGIN*3/2 && mp.x > - MARGIN / 2 && mp.x < TABMARGIN + MARGIN/2){
			if (Input::wasMousePressed(SDL_BUTTON_LEFT)) {
				std::cout << "Accessible Objects pressed " << std::endl;
				tab = "accobjs";
			}
			this->ontopao = true;
		}
		else this->ontopao = false;

		if (this->files.size() != 0) {
			if (mp.y > h * 2 && mp.y < h * 2 + MARGIN * 3 / 2 && mp.x > TABMARGIN + MARGIN / 2 && mp.x < TABMARGIN * 2 + MARGIN / 2) {
				if (Input::wasMousePressed(SDL_BUTTON_LEFT)) {
					std::cout << "Files pressed " << std::endl;
					Game::instance->currentHO = this;
					this->tab = "files";
				}
				this->ontopfiles = true;
			}
			else this->ontopfiles = false;
		}
		if (tab == "files") {
			int i = 0;
			for (const auto& file : this->files) {
				if (mp.y > MARGIN + y + h * 2 + MARGIN / 2 + i && mp.y < i + MARGIN * 3 / 2 + y + h * 2 + MARGIN / 2 && mp.x > x + -MARGIN / 2 && mp.x < x + MARGIN * 4) {
					if (Input::wasMousePressed(SDL_BUTTON_LEFT)) {
						std::cout << "file pressed: " << file->name << std::endl;
						currentContent = file;
						if (file->type == "textfile")
							tab = "textfile";
						else if (file->type == "configfile")
							tab = "configfile";
					}
					file->ontop = true;
				}
				else file->ontop = false;
				i += 30;
			}
		}
	}

	if (tab == "accobjs") {
		if (mp.y > MARGIN + y + h * 2 + MARGIN / 2 && mp.y < MARGIN * 3 / 2 + y + h * 2 + MARGIN / 2 && mp.x > x + -MARGIN / 2 && mp.x < x + MARGIN * 4) {
			if (Input::wasMousePressed(SDL_BUTTON_LEFT)) {
				std::cout << "Object pressed: " << this->name << std::endl;
				Game::instance->currentHO = this;
			}
			this->ontop = true;
		}
		else this->ontop = false;

		if (this->accessibleObjects.size() != 0) {
			int i = 0;
			for (const auto& child : this->accessibleObjects) {
				i += 30;
				child->update(w, h, x + MARGIN, y + i, false);
			}
		}
	}
}