#include "framework/entities/hackeableobject.h"
#include "framework/utils.h"
#include "framework/input.h"
#include "game/game.h"
#include "framework/entities/world.h"
#include "framework/entities/functions.h"
#include "framework/level.h"
#include "framework/audio.h"
#include <algorithm>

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

std::string wrapText(const std::string& text, size_t max_chars_per_line) {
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

void HackeableObject::render(float w, float h, float x, float y, bool root) {
	if (root) {
		if (enteringpassword) {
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
				float scale = 1.5f;
				float text_x = x + MARGIN * 3 / 2;
				float console_x = w - 260.0f * (w / 1000.0f);
				float available_width = std::max(console_x - text_x - MARGIN, 50.0f);
				float char_width = 8.0f * scale;
				size_t max_chars = std::max((size_t)(available_width / char_width), (size_t)10);

				std::string wrapped = wrapText(((TextContent*)this->currentContent)->text, max_chars);
				drawText(text_x, y + h * 2 + MARGIN * 3 / 2, wrapped, tabcolor, scale);
			}

			if (tab == "configfile") {
				Vector3 frontcolor = NOTONTOPTAB;
				Vector3 backcolor = NOTONTOPTAB;
				tabcolor = NOTONTOPTAB;

				ConfigContent* configfile = (ConfigContent*)this->currentContent;
				for (const auto& config : configfile->configurations) {
					frontcolor = whichColor(config->ontopfront, ONTOPTAB, NOTONTOPTAB);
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
					drawText(x + MARGIN * 3 / 2 + TABMARGIN * 2 / 3, y + h * 2 + MARGIN * 3 / 2, this->name, color, 2);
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
	Level* curLevel = Game::instance->current_level;
	Game_Level* gameLevel = dynamic_cast<Game_Level*>(Game::instance->current_level);
	HackeableObject* curHO = curLevel ? curLevel->getCurrentHO() : nullptr;

	if (root) {
		if (enteringpassword) {
			if (isInsideBox(mp, x + MARGIN * 16, y + h * 2 + MARGIN * 3 / 2 + 30, TABMARGIN, MARGIN)) {
				if (Input::wasMousePressed(SDL_BUTTON_LEFT)) {
					gameLevel->console->addLine("Password entered");
					std::cout << "Enter Button pressed " << std::endl;
					if (writtenpassword == passwordHO->password) {
						gameLevel->console->addLine("Password is correct, access granted.");
						std::cout << "Password correct" << std::endl;
						passwordHO->open = true;
					}
					else {
						gameLevel->console->addLine("Password is incorrect");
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
			else {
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
							std::cout << "Back Pressed: " << config->name << std::endl;
							int temp = config->currentidx - 1;
							if (temp < 0) {
								temp = (int)config->options.size() - 1;
							}
							config->currentidx = temp;
							gameLevel->console->addLine(this->name + ": " + config->name + " set to " + config->options[config->currentidx]);
						}
						config->ontopback = true;
					}
					else config->ontopback = false;

					if (isInsideBox(mp, x + MARGIN * 12, y + h * 2 + MARGIN * 3 / 2 + i, MARGIN, MARGIN)) {
						if (Input::wasMousePressed(SDL_BUTTON_LEFT)) {
							std::cout << "Front Pressed: " << config->name << std::endl;
							config->currentidx = (config->currentidx + 1) % config->options.size();
							gameLevel->console->addLine(this->name + ": " + config->name + " set to " + config->options[config->currentidx]);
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
					gameLevel->console->addLine("Showing accessible Objects from " + this->name);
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
						gameLevel->console->addLine("Showing files from " + this->name);
						if (curLevel) curLevel->setCurrentHO(this);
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
						gameLevel->console->addLine("Showing functions from " + this->name);
						if (curLevel) curLevel->setCurrentHO(this);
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
							gameLevel->console->addLine(this->name + ": Showing " + file->name);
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
							gameLevel->console->addLine(this->name + ": Executing " + f->name);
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
							gameLevel->console->addLine("Accessing object " + this->name);
							if (this->open) {
								if (curLevel) curLevel->setCurrentHO(this);
								this->ontop = false;
							}
							else {
								std::cout << "Object is closed " << std::endl;
								gameLevel->console->addLine(this->name + " is closed");
								gameLevel->console->addLine(this->name + ": Entering password");
								if (curHO) {
									curHO->passwordHO = this;
									curHO->enteringpassword = true;
								}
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
							gameLevel->console->addLine("Accessing object " + this->name);
							if (this->open) {
								if (curLevel) curLevel->setCurrentHO(this);
								this->ontop = false;
							}
							else {
								std::cout << "Object is closed " << std::endl;
								gameLevel->console->addLine(this->name + " is closed");
								gameLevel->console->addLine(this->name + ": Entering password");
								if (curHO) {
									curHO->passwordHO = this;
									curHO->enteringpassword = true;
								}
							}
						}
						this->ontop = true;
					}
					else this->ontop = false;

					if (isInsideBox(mp, x + MARGIN, MARGIN * 3 / 2 + y + h * 2, MARGIN * 4, MARGIN / 2)) {
						if (Input::wasMousePressed(SDL_BUTTON_LEFT)) {
							std::cout << "Object pressed: " << parent->name << std::endl;
							gameLevel->console->addLine("Accessing object " + parent->name);
							if (this->open) {
								if (curLevel) curLevel->setCurrentHO(parent);
								parent->ontop = false;
							}
							else {
								std::cout << "Object is closed " << std::endl;
								gameLevel->console->addLine(parent->name + " is closed");
								gameLevel->console->addLine(parent->name + ": Entering password");
								if (curHO) {
									curHO->passwordHO = this;
									curHO->enteringpassword = true;
								}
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
						gameLevel->console->addLine("Accessing object " + this->name);
						if (this->open) {
							if (curLevel) curLevel->setCurrentHO(this);
							this->ontop = false;
						}
						else {
							std::cout << "Object is closed " << std::endl;
							gameLevel->console->addLine(this->name + " is closed");
							gameLevel->console->addLine(this->name + ": Entering password");
							if (curHO) {
								curHO->passwordHO = this;
								curHO->enteringpassword = true;
							}
						}
					}
					this->ontop = true;
				}
				else this->ontop = false;
			}
			if (this->accessibleObjects.size() != 0 && this->open) {
				int i = 0;
				for (const auto& child : this->accessibleObjects) {
					i += 30;
					child->update(w, h, x + MARGIN, y + i, false);
				}
			}
		}
	}
}

HackeableObject* HackeableObject::constructHackeableObjects(const json& jsonfile) {
	HackeableObject* current = new HackeableObject();
	current->name = jsonfile.value("name", "");
	std::cout << "Creating: " << current->name << std::endl;
	std::string open = jsonfile.value("open", "true");
	if (open == "true") {
		current->open = true;
	}
	else {
		current->open = false;
		current->password = jsonfile.value("password", "");
	}
	if (jsonfile.contains("functions") && jsonfile["functions"].is_array()) {
		for (const auto& f : jsonfile["functions"]) {
			if (f == "accessCamera") {
				AccessCamera* cameraFunction = new AccessCamera();
				cameraFunction->name = f;
				current->functions.push_back(cameraFunction);
			}
			else if (f == "toggleFan") {
				ToggleFan* fanFunction = new ToggleFan();
				fanFunction->name = f;
				current->functions.push_back(fanFunction);
			}
			else if (f == "controlRobot") {
				ControlRobot* robotFunction = new ControlRobot();
				robotFunction->name = f;
				current->functions.push_back(robotFunction);
			}
		}
	}
	if (jsonfile.contains("files") && jsonfile["files"].is_array()) {
		for (const auto& f : jsonfile["files"]) {
			std::string type = f.value("type", "");
			if (type == "textfile") {
				TextContent* textfile = new TextContent();
				textfile->text = f.value("text", "");
				textfile->name = f.value("name", "");
				textfile->type = type;
				current->files.push_back(textfile);
			}
			else if (type == "configfile") {
				ConfigContent* configfile = new ConfigContent();
				configfile->name = f.value("name", "");
				configfile->type = type;
				for (const auto& config : f["configurations"])
				{
					Configuration* c = new Configuration();
					c->name = config.value("name", "");
					c->currentidx = 0;
					for (const auto& option : config["options"]) {
						c->options.push_back(option.get<std::string>());
					}
					configfile->configurations.push_back(c);
				}
				current->files.push_back(configfile);
			}
		}
	}
	if (jsonfile.contains("accessibleObjects") && jsonfile["accessibleObjects"].is_array()) {
		for (const auto& ao : jsonfile["accessibleObjects"]) {
			HackeableObject* child = constructHackeableObjects(ao);
			current->accessibleObjects.push_back(child);
			child->parent = current;
		}
	}
	return current;
}

void HackeableObject::linkHackableObjectsToMeshes(HackeableObject* horoot, Entity* eroot) {
	if (!horoot || !eroot) return;

	//iterate through all entities
	for (Entity* child : eroot->children) {
		EntityMesh* mesh_child = dynamic_cast<EntityMesh*>(child);
		std::string entity_name = "scene/" + horoot->name + "/" + horoot->name + ".obj";
		if (mesh_child && mesh_child->name == entity_name) {
			horoot->object = mesh_child;
			std::cout << "Linked " << horoot->name << " to mesh " << mesh_child->name << std::endl;
			break;
		}
	}

	//iterate through all hackable object childrens recursively
	for (HackeableObject* child_ho : horoot->accessibleObjects) {
		linkHackableObjectsToMeshes(child_ho, eroot);
	}
}

void HackeableObject::linkCamerasToHackableObjects(HackeableObject* horoot, const json& camera_json) {
	if (!horoot) return;

	// look for a camera in json with the same name as this ho
	for (size_t i = 0; i < camera_json.size(); ++i) {
		const json& c = camera_json[i];
		if (c.value("name", "") == horoot->name) {
			Camera* new_camera = new Camera();

			Vector3 eye(c["eye"][0].get<float>(), c["eye"][1].get<float>(), c["eye"][2].get<float>());
			Vector3 center(c["center"][0].get<float>(), c["center"][1].get<float>(), c["center"][2].get<float>());
			Vector3 up(c["up"][0].get<float>(), c["up"][1].get<float>(), c["up"][2].get<float>());

			float fov = c.value("fov", 70.0f);
			float near_plane = c.value("near", 0.1f);
			float far_plane = c.value("far", 10000.0f);
			float aspect = (float)Game::instance->window_width / (float)Game::instance->window_height;

			new_camera->lookAt(eye, center, up);
			new_camera->setPerspective(fov, aspect, near_plane, far_plane);

			horoot->camera = new_camera;
			std::cout << "Linked camera to HO: " << horoot->name << std::endl;
			break;
		}
	}

	// link children recursively
	for (size_t i = 0; i < horoot->accessibleObjects.size(); ++i) {
		linkCamerasToHackableObjects(horoot->accessibleObjects[i], camera_json);
	}
}

std::string HackeableObject::getValueByName(const std::string& config_name, const std::string& default_val) {
	//iterate over all files belonging to this HO
	for (Content* file : files) {
		if (file && file->type == "configfile") {
			ConfigContent* config_file = static_cast<ConfigContent*>(file);
			for (const Configuration* config : config_file->configurations) {
				if (config && config->name == config_name) {
					std::string option = const_cast<Configuration*>(config)->getCurrentOption();
					if (!option.empty()) return option;
				}
			}
		}
	}
	return default_val;
}

void HackeableObject::updateHackableObjectFunctions(HackeableObject* ho, float seconds_elapsed) {
	if (!ho) return;

	Game_Level* gameLevel = dynamic_cast<Game_Level*>(Game::instance->current_level);
	Target* target = gameLevel ? gameLevel->target : nullptr;

	static HCHANNEL fan_channel = 0;
	static HCHANNEL cam_move_channel = 0;
	static float base_fan_freq = 44100.0f;

	if (!Game::instance->activeCameraHO && cam_move_channel != 0) {
		Audio::Stop(cam_move_channel);
		cam_move_channel = 0;
	}

	for (size_t i = 0; i < ho->functions.size(); ++i) {
		HOFunction* f = ho->functions[i];
		ToggleFan* fanFunc = dynamic_cast<ToggleFan*>(f);
		if (fanFunc && ho->object) {
			if (fanFunc->is_active) {
				if (fan_channel == 0) {
					fan_channel = Audio::Play("data/sounds/ceiling_fan.wav", 0.25f, BASS_SAMPLE_LOOP);
				}
				std::string speed_str = ho->getValueByName("max_speed", "0.0");
				float rotation_speed = std::stof(speed_str);
				ho->object->model.rotate(rotation_speed * seconds_elapsed, Vector3(0.0f, 1.0f, 0.0f));

				if (fan_channel != 0) {
					float pitch_mult = (rotation_speed >= 10.0f) ? 4.0f : 2.0f;
					BASS_ChannelSetAttribute(fan_channel, BASS_ATTRIB_FREQ, base_fan_freq * pitch_mult);
				}

				if (target && rotation_speed >= 10.0f) {
					target->sendSignal("FAN_OPENED");
				}
			}
			else {
				if (fan_channel != 0) {
					Audio::Stop(fan_channel);
					fan_channel = 0;
				}
				if (target) {
					target->sendSignal("FAN_CLOSED");
				}
			}
		}
	}

	if (ho->name == "vcr" && ho->object) {
		std::string display = ho->getValueByName("display", "Default");
		Mesh* mesh = ho->object->mesh;

		if (mesh) {
			Texture* target_tex = Game::instance->vcr_def;
			if (display == "Dog") target_tex = Game::instance->dog;
			else if (display == "Cat") target_tex = Game::instance->cat;

			for (auto& pair : mesh->materials) {
				pair.second.Kd_texture = target_tex;
			}
		}

		//u_color stays dedicated to the VCR screen light_color
		std::string color = ho->getValueByName("light_color", "Default");
		if (color == "Red") {
			ho->object->color = Vector4(1.0f, 0.0f, 0.0f, 1.0f);
		}
		else if (color == "Blue") {
			ho->object->color = Vector4(0.0f, 0.8f, 1.0f, 1.0f);
		}
		else {
			ho->object->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
		}
	}

	//u_Kd controls the hover highlight across the whole model for all objects
	if (ho->object && ho->object->mesh) {
		Vector3 highlight_kd = ho->ontop ? Vector3(1.8f, 1.8f, 0.2f) : Vector3(1.0f, 1.0f, 1.0f);
		for (auto& pair : ho->object->mesh->materials) {
			pair.second.Kd = highlight_kd;
		}
	}

	if (ho->object) { ho->object->highlight = ho->ontop; }

	//update camera & movement only for the object currently using the camera
	if (ho == Game::instance->activeCameraHO && ho->camera) {
		bool is_cam_moving = Input::isKeyPressed(SDL_SCANCODE_W) || Input::isKeyPressed(SDL_SCANCODE_A) ||
			Input::isKeyPressed(SDL_SCANCODE_S) || Input::isKeyPressed(SDL_SCANCODE_D) ||
			Input::isKeyPressed(SDL_SCANCODE_Q) || Input::isKeyPressed(SDL_SCANCODE_E) ||
			Input::isKeyPressed(SDL_SCANCODE_UP) || Input::isKeyPressed(SDL_SCANCODE_DOWN) ||
			Input::isKeyPressed(SDL_SCANCODE_LEFT) || Input::isKeyPressed(SDL_SCANCODE_RIGHT);

		if (is_cam_moving) {
			if (cam_move_channel == 0) {
				if (ho->object) {
					cam_move_channel = Audio::Play("data/sounds/engine.wav", 0.01f, BASS_SAMPLE_LOOP);
				}
				else {
					cam_move_channel = Audio::Play("data/sounds/camera.wav", 0.005f, BASS_SAMPLE_LOOP);
				}

			}
		}
		else if (cam_move_channel != 0) {
			Audio::Stop(cam_move_channel);
			cam_move_channel = 0;
		}


		if (ho->object) {
			//robot movement and camera update
			EntityMesh* robot_mesh = ho->object;

			static bool wasColliding = false;
			static float shakeTimer = 0.0f;

			bool isBeingCarried = (target && (target->current_state == "PICK_VCR" || target->current_state == "CARRY_VCR" || target->current_state == "DROP_VCR"));

			if (!isBeingCarried) {
				std::string speed_str = ho->getValueByName("max_speed", "0.0");
				float raw_speed = std::stof(speed_str);
				float move_speed = raw_speed * seconds_elapsed;

				float turn_speed = 2.0f * seconds_elapsed;

				Vector3 robot_pos = robot_mesh->model.getTranslation();

				float move_dir = 0.0f;
				if (Input::isKeyPressed(SDL_SCANCODE_A) || Input::isKeyPressed(SDL_SCANCODE_LEFT)) {
					robot_mesh->model.rotate(-turn_speed, Vector3(0.0f, 1.0f, 0.0f));
					gameLevel->console->addLine(ho->name + ": Rotating to the left");
				}
				if (Input::isKeyPressed(SDL_SCANCODE_D) || Input::isKeyPressed(SDL_SCANCODE_RIGHT)) {
					robot_mesh->model.rotate(turn_speed, Vector3(0.0f, 1.0f, 0.0f));
					gameLevel->console->addLine(ho->name + ": Rotating to the right");
				}
				if (Input::isKeyPressed(SDL_SCANCODE_W) || Input::isKeyPressed(SDL_SCANCODE_UP)) {
					move_dir -= 1.0f;
					gameLevel->console->addLine(ho->name + ": Moving forward");
				}
				if (Input::isKeyPressed(SDL_SCANCODE_S) || Input::isKeyPressed(SDL_SCANCODE_DOWN)) {
					move_dir += 1.0f;
					gameLevel->console->addLine(ho->name + ": Moving backward");
				}


				if (move_dir != 0.0f) {
					bool isBlocked = false;

					Vector3 move_vec = robot_mesh->model.rotateVector(Vector3(move_dir, 0.0f, 0.0f));
					Vector3 target_pos = robot_pos + (move_vec.normalize() * move_speed);

					Vector3 col_point, col_normal;
					Vector3 sphere_center = target_pos + Vector3(0.0f, 0.2f, 0.0f);
					float roomba_radius = 1.f;

					// Direct horizontal proximity check against the Target AI
					if (target) {
						float dx = sphere_center.x - target->current_pos.x;
						float dz = sphere_center.z - target->current_pos.z;
						float horiz_dist = sqrtf(dx * dx + dz * dz);
						if (horiz_dist < 2.2f) {
							isBlocked = true;
							if (raw_speed >= 10.0f) {
								target->sendSignal("VCR_BUMP");
							}
						}
					}
					if (!isBlocked) {
						for (Entity* entity : World::instance->getAllEntities()) {
							EntityMesh* mesh_entity = dynamic_cast<EntityMesh*>(entity);

							if (!mesh_entity || mesh_entity == robot_mesh || !mesh_entity->mesh)
								continue;

							if (mesh_entity->name.find("floor") != std::string::npos)
								continue;

							if (mesh_entity->mesh->testSphereCollision(mesh_entity->model, sphere_center, roomba_radius, col_point, col_normal)) {
								isBlocked = true;
								gameLevel->console->addLine(ho->name + ": VCR has bumped into an object");
								if (target && raw_speed >= 10.0f && mesh_entity == target->target_obj) {
									target->sendSignal("VCR_BUMP");
								}
								break;
							}
						}
					}

					if (!isBlocked) {
						robot_mesh->model.translate(move_dir * move_speed, 0.0f, 0.0f);
						wasColliding = false;
					}
					else if (!wasColliding) {
						wasColliding = true;
						shakeTimer = 0.25f;
						Audio::Play("data/sounds/bump.wav", 0.7f);
					}
				}
			}

			Vector3 robot_pos = robot_mesh->model.getTranslation();
			Vector3 robot_front = robot_mesh->model.rotateVector(Vector3(-1.0f, 0.0f, 0.0f));
			Vector3 robot_up = robot_mesh->model.topVector();

			Vector3 camera_eye = robot_pos + Vector3(0, 1.0f, 0) - robot_front.normalize() * 2.0f;
			Vector3 camera_center = camera_eye + robot_front + Vector3(0, 0.01f, 0);

			if (shakeTimer > 0.0f) {
				shakeTimer -= seconds_elapsed;
				float intensity = 0.08f * (shakeTimer / 0.25f);
				Vector3 shake_offset(
					((rand() / (float)RAND_MAX) * 2.0f - 1.0f) * intensity,
					((rand() / (float)RAND_MAX) * 2.0f - 1.0f) * intensity,
					((rand() / (float)RAND_MAX) * 2.0f - 1.0f) * intensity
				);
				camera_eye += shake_offset;
				camera_center += shake_offset;
			}

			ho->camera->lookAt(camera_eye, camera_center, robot_up);
		}
		else {
			//security cam
			float turn_speed = 1.0f * seconds_elapsed * ho->camera->fov / 60;
			float zoom_speed = 30.0f * seconds_elapsed;
			float max_angle = 45.0f * DEG2RAD;
			static float yaw = 0.0f;
			static float pitch = 0.0f;
			yaw = std::clamp(yaw, -max_angle, max_angle);
			pitch = std::clamp(pitch, -max_angle / 3, max_angle);
			Matrix44 mYaw;
			mYaw.setRotation(yaw, Vector3(0, 1, 0));
			Matrix44 mPitch;
			mPitch.setRotation(pitch, Vector3(-1, 0, 0));

			Matrix44 mRotation = mPitch * mYaw;
			Vector3 front = mRotation.frontVector().normalize();
			ho->camera->lookAt(ho->camera->eye, ho->camera->eye + front, mRotation.topVector());

			if (Input::isKeyPressed(SDL_SCANCODE_Q)) {
				gameLevel->console->addLine(ho->name + ": Zooming out, POV: " + std::format("{:.2f}", ho->camera->fov));
				if (ho->camera->fov < 60) ho->camera->fov += zoom_speed;
			}

			if (Input::isKeyPressed(SDL_SCANCODE_E)) {
				gameLevel->console->addLine(ho->name + ": Zooming in, POV: " + std::format("{:.2f}", ho->camera->fov));
				if (ho->camera->fov > 2) ho->camera->fov -= zoom_speed;
			}
			if (Input::isKeyPressed(SDL_SCANCODE_A) || Input::isKeyPressed(SDL_SCANCODE_LEFT)) {
				yaw -= turn_speed;
				gameLevel->console->addLine(ho->name + ": Moving left, Yaw: " + std::format("{:.2f}", yaw) + ", Pitch: " + std::format("{:.2f}", pitch));
			}
			if (Input::isKeyPressed(SDL_SCANCODE_D) || Input::isKeyPressed(SDL_SCANCODE_RIGHT)) {
				yaw += turn_speed;
				gameLevel->console->addLine(ho->name + ": Moving right, Yaw: " + std::format("{:.2f}", yaw) + ", Pitch: " + std::format("{:.2f}", pitch));
			}
			if (Input::isKeyPressed(SDL_SCANCODE_W) || Input::isKeyPressed(SDL_SCANCODE_UP)) {
				pitch -= turn_speed;
				gameLevel->console->addLine(ho->name + ": Moving up, Yaw: " + std::format("{:.2f}", yaw) + ", Pitch: " + std::format("{:.2f}", pitch));
			}
			if (Input::isKeyPressed(SDL_SCANCODE_S) || Input::isKeyPressed(SDL_SCANCODE_DOWN)) {
				pitch += turn_speed;
				gameLevel->console->addLine(ho->name + ": Moving down, Yaw: " + std::format("{:.2f}", yaw) + ", Pitch: " + std::format("{:.2f}", pitch));
			}
		}
	}

	//update children recursively
	for (size_t i = 0; i < ho->accessibleObjects.size(); ++i) {
		HackeableObject::updateHackableObjectFunctions(ho->accessibleObjects[i], seconds_elapsed);
	}
}