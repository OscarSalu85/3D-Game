#pragma once

#include "framework/includes.h"
#include "framework/framework.h"
#include "framework/entities/entitymesh.h"
#include "framework/entities/content.h"
#include "framework/entities/functions.h"
#include "framework/extra/json.h"

class Console {
public:
	int max_lines = 10;
	std::vector<std::string> lines;
	void addLine(const std::string& line);
	void render();
};