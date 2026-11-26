#pragma once

#include "framework/includes.h"
#include "framework/framework.h"
#include "framework/entities/entitymesh.h"
#include "framework/entities/content.h"
#include "framework/entities/functions.h"
#include "framework/extra/json.h"

class UI_Element {
public:
	std::string name;
	std::string type;
	std::string text;
	int size_font = 1;
	float center_x_offset = 0;
	float center_y_offset = 0;
	Vector3 Color;

	virtual void render(float dx, float dy) = 0;
	virtual void update(float dx, float dy) = 0;
};

class UI {
public:
	std::vector<UI_Element*> ui_elements;
	UI(std::string json);
	void render();
	void update();
};

class UI_Title : public UI_Element {
public:
	void render(float dx, float dy) override;
	void update(float dx, float dy) override;
};

class UI_Function {
public:
	std::string type;
	virtual void execute() = 0;
};

class UI_Button : public UI_Element {
public:
	bool on_top = false;
	Vector3 on_Top_Color;
	UI_Function* function = nullptr; // Puntero para mantener el polimorfismo
	float x_size = 0;
	float y_size = 0;

	bool isInsideBox(float dx, float dy);
	void render(float dx, float dy) override;
	void update(float dx, float dy) override;
};

class UI_Load_Level_Function : public UI_Function {
public:
	int idx = 0;
	void execute() override;
};

class UI_Toggle_Bool_Function : public UI_Function {
public:
	void execute() override;
};