#include "framework/console.h"
#include "game/game.h"

#define NOTONTOPTAB Vector3(1, 1, 1)

void Console::render() {
	float height = Game::instance->window_height;
	float width = Game::instance->window_width;
	int i = 0;
	for (const auto& line : lines) {
		//std::cout << line << std::endl;
		drawText(width/3 * 2.2, height/3 * 2 + 10 * i + 50,line, NOTONTOPTAB,1);
		i++;
	}
}

void Console::addLine(const std::string& line) {
	if (lines.size() >= max_lines) {
		lines.erase(lines.begin());
	}
	lines.push_back(line);
}

