#include "framework/entities/hackeableobject.h"
#include "framework/utils.h"
#include "framework/input.h"
#include "game/game.h"

#define TABMARGIN 200.f
#define MARGIN 30.f
#define NOTONTOPTAB Vector3(1, 1, 1)
#define ONTOPTAB Vector3(0.5, 0.5, 0.5)
#define OPEN Vector3(0, 1, 0)
#define CLOSED Vector3(1, 0, 0)
#define ONTOPOPEN Vector3(0, 0.5, 0)
#define ONTOPCLOSED Vector3(0.5, 0, 0)

bool isInsideBox(Vector2 mp, float min_x, float min_y, float width, float height) {
	if (mp.x >= min_x && mp.x <= min_x + width && mp.y >= min_y && mp.y <= min_y + height) {
		return true;
	}
	return false;
}

Vector3 whichColor(bool ontop, Vector3 ontopcolor, Vector3 notontopcolor) {
	Vector3 color = notontopcolor;
	if (ontop) color = ontopcolor;
	return color;
}

void HackeableObject::render(float w, float h, float x, float y, bool root) {
	if (root) {
		if(enteringpassword) {
			drawText(x + MARGIN * 3 / 2, y + h * 2 + MARGIN * 3 / 2, passwordHO->name, CLOSED, 2);
			drawText(x + MARGIN * 3 / 2, y + h * 2 + MARGIN * 3 / 2 + 30, "Enter Password: ", CLOSED, 2);
			drawText(x + MARGIN * 8, y + h * 2 + MARGIN * 3 / 2 + 30, writtenpassword + "_", NOTONTOPTAB, 2);

			Vector3 color = whichColor(enterontop, ONTOPTAB, NOTONTOPTAB);
			drawText(x + MARGIN * 16, y + h * 2 + MARGIN * 3 / 2 + 30, "Send", color, 2);
		}
		else {
			// Accessible Objects tab
			int i = 0;
			Vector3 tabcolor = whichColor(ontopao, ONTOPTAB, NOTONTOPTAB);
			drawText(x + MARGIN / 2, y + h * 2 + MARGIN / 2, "accesible_objects", tabcolor, 2);

			// Content tab
			if (this->files.size() != 0)
			{
				tabcolor = whichColor(ontopfiles, ONTOPTAB, NOTONTOPTAB);
				drawText(x + MARGIN / 2 + TABMARGIN + TABMARGIN / 2 * i, y + h * 2 + MARGIN / 2, "content", tabcolor, 2);
				i++;
			}
			// Functions 
			if (this->functions.size() != 0)
			{
				tabcolor = whichColor(ontopfunctions, ONTOPTAB, NOTONTOPTAB);
				drawText(x + MARGIN / 2 + TABMARGIN + TABMARGIN / 2 * i, y + h * 2 + MARGIN / 2, "functions", tabcolor, 2);
				i++;
			}

			// Files rendering
			if (tab == "files") {
				int i = 0;
				for (const auto& file : this->files) {
					tabcolor = whichColor(file->ontop, ONTOPTAB, NOTONTOPTAB);
					drawText(x + MARGIN * 3 / 2, y + h * 2 + MARGIN * 3 / 2 + i, file->name, tabcolor, 2);
					i += 30;
				}
			}

			if (tab == "functions") {
				int i = 0;
				for (const auto& f : this->functions) {
					tabcolor = whichColor(f->ontop, ONTOPTAB, NOTONTOPTAB);
					drawText(x + MARGIN * 3 / 2, y + h * 2 + MARGIN * 3 / 2 + i, f->name, tabcolor, 2);
					i += 30;
				}
			}
			// TextFiles
			if (tab == "textfile") {
				tabcolor = NOTONTOPTAB;
				drawText(x + MARGIN * 3 / 2, y + h * 2 + MARGIN * 3 / 2, ((TextContent*)this->currentContent)->text, tabcolor, 2);
			}

			if (tab == "configfile") {
				Vector3 frontcolor = NOTONTOPTAB;
				Vector3 backcolor = NOTONTOPTAB;
				tabcolor = NOTONTOPTAB;

				ConfigContent* configfile = (ConfigContent*)this->currentContent;
				for (const auto& config : configfile->configurations) {
					frontcolor = whichColor(config->ontopfront,ONTOPTAB, NOTONTOPTAB);
					backcolor = whichColor(config->ontopback, ONTOPTAB, NOTONTOPTAB);

					drawText(x + MARGIN * 3 / 2, y + h * 2 + MARGIN * 3 / 2 + i, config->name, tabcolor, 2);
					drawText(x + MARGIN * 8, y + h * 2 + MARGIN * 3 / 2 + i, "<<", backcolor, 2);
					drawText(x + MARGIN * 9, y + h * 2 + MARGIN * 3 / 2 + i, config->getCurrentOption(), tabcolor, 2);
					drawText(x + MARGIN * 12, y + h * 2 + MARGIN * 3 / 2 + i, ">>", frontcolor, 2);
					i += 30;
				}
			}

			if (tab == "accobjs") {
				Vector3 color = OPEN;
				Vector3 parentColor = OPEN;
				if (this->open) {
					color = whichColor(ontop, ONTOPOPEN, OPEN);
				}
				else {
					color = whichColor(ontop, ONTOPCLOSED, CLOSED);
				}
				if (!parent) {
					drawText(x + MARGIN * 3 / 2, y + h * 2 + MARGIN * 3 / 2, this->name, color, 2);
				}
				else {
					if (parent->open) {
						parentColor = whichColor(parent->ontop, ONTOPOPEN, OPEN) * 0.7f;
					}
					else {
						parentColor = whichColor(parent->ontop, ONTOPCLOSED, CLOSED) * 0.7f;
					}
					drawText(x + MARGIN * 3 / 2 + TABMARGIN* 2/3, y + h * 2 + MARGIN * 3 / 2, this->name, color, 2);
					drawText(x + MARGIN * 3 / 2, y + h * 2 + MARGIN * 3 / 2, parent->name + " << ", parentColor, 2);
				}
			}
		}
	}
	if (!enteringpassword) {
		// Recursive rendering of accessible objects 
		if (tab == "accobjs") {
			if (!root) {
				Vector3 color = OPEN;
				if (this->open) {
					color = whichColor(ontop, ONTOPOPEN, OPEN);
				}
				else {
					color = whichColor(ontop, ONTOPCLOSED, CLOSED);
				}

				drawText(x + MARGIN * 3 / 2, y + h * 2 + MARGIN * 3 / 2, this->name, color, 2);
			}
			if (this->accessibleObjects.size() != 0 && this->open) {
				// (this->accessibleObjects.size() != 0) {
				int i = 0;
				for (const auto& child : this->accessibleObjects) {
					i += 30;
					child->render(w, h, x + MARGIN, y + i, false);
				}
			}
		}
	}
}

void HackeableObject::update(float w, float h, float x, float y, bool root) {
	Vector2 mp = Input::mouse_position;
	if (root) {
		if (enteringpassword) {
			if (isInsideBox(mp, x + MARGIN * 16, y + h * 2 + MARGIN * 3 / 2 + 30, TABMARGIN, MARGIN)) {
				if (Input::wasMousePressed(SDL_BUTTON_LEFT)) {
					std::cout << "Enter Button pressed " << std::endl;
					if (writtenpassword == passwordHO->password) {
						std::cout << "Password correct" << std::endl;
						passwordHO->open = true;
					}
					else {
						std::cout << "Password incorrect" << std::endl;
					}
					enteringpassword = false;
					passwordHO = nullptr;
					writtenpassword = "";
					enterontop = false;
					tab = "accobjs";
				}
				enterontop = true;
			}
			else{
				enterontop = false;
			}
		}

		else {
			if (tab == "configfile") {
				int i = 0;
				ConfigContent* configfile = (ConfigContent*)this->currentContent;
				for (const auto& config : configfile->configurations) {
					if (isInsideBox(mp, x + MARGIN * 8, y + h * 2 + MARGIN * 3 / 2 + i, MARGIN, MARGIN)) {
						if (Input::wasMousePressed(SDL_BUTTON_LEFT)) {
							std::cout << "Back Pressed: "<< config->name << std::endl;
							int temp = config->currentidx - 1;
							if (temp < 0) {
								temp = config->options.size() - 1;
							}
							config->currentidx = temp;
						}
						config->ontopback = true;
					}
					else config->ontopback = false;

					if (isInsideBox(mp, x + MARGIN * 12, y + h * 2 + MARGIN * 3 / 2 + i, MARGIN, MARGIN)) {
						if (Input::wasMousePressed(SDL_BUTTON_LEFT)) {
							std::cout << "Front Pressed: " << config->name << std::endl;
							config->currentidx = (config->currentidx + 1) % config->options.size();
						}
						config->ontopfront = true;
					}
					else config->ontopfront = false;
					i += 30;
				}
			}
			int i = 1;
			if (isInsideBox(mp, -MARGIN / 2, h * 2, TABMARGIN, MARGIN)) {
				if (Input::wasMousePressed(SDL_BUTTON_LEFT)) {
					std::cout << "Accessible Objects pressed " << std::endl;
					tab = "accobjs";
				}
				this->ontopao = true;
			}
			else this->ontopao = false;

			i = 0;
			if (this->files.size() != 0) {
				if (isInsideBox(mp, i * TABMARGIN / 2 + TABMARGIN + MARGIN / 2, h * 2, TABMARGIN / 2, MARGIN)) {
					if (Input::wasMousePressed(SDL_BUTTON_LEFT)) {
						std::cout << "Files pressed " << std::endl;
						Game::instance->currentHO = this;
						this->tab = "files";
					}
					this->ontopfiles = true;
				}
				else this->ontopfiles = false;
				i++;
			}

			if (this->functions.size() != 0) {
				if (isInsideBox(mp, i * TABMARGIN / 2 + TABMARGIN + MARGIN / 2, h * 2, TABMARGIN / 2, MARGIN)) {
					if (Input::wasMousePressed(SDL_BUTTON_LEFT)) {
						std::cout << "Functions pressed " << std::endl;
						Game::instance->currentHO = this;
						this->tab = "functions";
					}
					this->ontopfunctions = true;
				}
				else this->ontopfunctions = false;
			}

			if (tab == "files") {
				int i = 0;
				for (const auto& file : this->files) {
					if (isInsideBox(mp, x + MARGIN / 2, y + h * 2 + MARGIN * 3 / 2 + i, MARGIN * 8, MARGIN / 2)) {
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

			else if (tab == "functions") {
				int i = 0;
				for (const auto& f : this->functions) {
					if (isInsideBox(mp, x + MARGIN / 2, y + h * 2 + MARGIN * 3 / 2 + i, MARGIN * 8, MARGIN / 2)) {
						if (Input::wasMousePressed(SDL_BUTTON_LEFT)) {
							std::cout << "function pressed: " << f->name << std::endl;
							f->execute(this);
						}
						f->ontop = true;
					}
					else f->ontop = false;
					i += 30;
				}
			}
			else if (tab == "accobjs") {
				if (!parent) {
					if (isInsideBox(mp, x + MARGIN * 3 / 2, MARGIN * 3 / 2 + y + h * 2, MARGIN * 7 / 2, MARGIN / 2)) {
						if (Input::wasMousePressed(SDL_BUTTON_LEFT)) {
							std::cout << "Object pressed: " << this->name << std::endl;
							if (this->open) {
								Game::instance->currentHO = this;
								this->ontop = false;
							}
							else {
								std::cout << "Object is closed " << std::endl;
								//Game::instance->currentHO = this;
								//this->ontop = false;
								Game::instance->currentHO->passwordHO = this;
								Game::instance->currentHO->enteringpassword = true;
							}
						}
						this->ontop = true;
					}
					else this->ontop = false;
				}
				else {
					if (isInsideBox(mp, x + TABMARGIN * 2 / 3 + MARGIN, MARGIN * 3 / 2 + y + h * 2, MARGIN * 7 / 2, MARGIN / 2)) {
						if (Input::wasMousePressed(SDL_BUTTON_LEFT)) {
							std::cout << "Object pressed: " << this->name << std::endl;
							if (this->open) {
								Game::instance->currentHO = this;
								this->ontop = false;
							}
							else {
								std::cout << "Object is closed " << std::endl;
								//Game::instance->currentHO = this;
								//this->ontop = false;
								Game::instance->currentHO->passwordHO = this;
								Game::instance->currentHO->enteringpassword = true;

							}

						}
						this->ontop = true;
					}
					else this->ontop = false;

					if (isInsideBox(mp, x + MARGIN, MARGIN * 3 / 2 + y + h * 2, MARGIN * 4, MARGIN / 2)) {
						if (Input::wasMousePressed(SDL_BUTTON_LEFT)) {
							std::cout << "Object pressed: " << parent->name << std::endl;
							if (this->open) {
								Game::instance->currentHO = parent;
								parent->ontop = false;
							}
							else {
								std::cout << "Object is closed " << std::endl;
								//Game::instance->currentHO = parent;
								//parent->ontop = false;
								Game::instance->currentHO->passwordHO = this;
								Game::instance->currentHO->enteringpassword = true;
							}

						}
						parent->ontop = true;
					}
					else parent->ontop = false;
				}
			}
		}
	}
	if (!enteringpassword) {
		if (tab == "accobjs") {
			if (!root) {
				if (isInsideBox(mp, x + -MARGIN / 2, MARGIN * 3 / 2 + y + h * 2, MARGIN * 7 / 2, MARGIN / 2)) {
					if (Input::wasMousePressed(SDL_BUTTON_LEFT)) {
						std::cout << "Object pressed: " << this->name << std::endl;
						if (this->open) {
							Game::instance->currentHO = this;
							this->ontop = false;
						}
						else {
							std::cout << "Object is closed " << std::endl;
							//Game::instance->currentHO = this;
							//this->ontop = false;
							Game::instance->currentHO->passwordHO = this;
							Game::instance->currentHO->enteringpassword = true;
						}

					}
					this->ontop = true;
				}
				else this->ontop = false;
			}
			if (this->accessibleObjects.size() != 0 && this->open) {
				//if (this->accessibleObjects.size() != 0){
				int i = 0;
				for (const auto& child : this->accessibleObjects) {
					i += 30;
					child->update(w, h, x + MARGIN, y + i, false);
				}
			}
		}
	}
}