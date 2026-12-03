#include "framework/console.h"
#include "game/game.h"

#define NOTONTOPTAB Vector3(1, 1, 1)

void Console::render() {
	float height = Game::instance->window_height;
	float width = Game::instance->window_width;
	float font_size = width / 1000;
	int i = 0;
	max_lines = (int)(std::max(((height / 3 - 50) / (20 * font_size)) , 1.0f));
	while (lines.size() > max_lines) {
		lines.erase(lines.begin());
	}

	Game* g = Game::instance;
	g->drawUIQuad(g->ui_background_darker, g->ui_shader, g->quad_mesh, width/3, height/3, width / 3 *2.1f, height / 3*2, false);
	drawText(width / 3 * 2.1f + 20, height / 3 * 2 + 15, "terminal", NOTONTOPTAB, 2);
	for (const auto& line : lines) {
		//std::cout << line << std::endl;
		drawText(width / 3 * 2.1f + 40, height/3 * 2 + 20 * font_size * i + 50,line, NOTONTOPTAB,font_size);
		i++;
	}
}

void Console::addLine(const std::string& line) {
	if (lines.size() >= max_lines) {
		lines.erase(lines.begin());
	}
	lines.push_back(line);
}

