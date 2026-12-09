/*  by Javi Agenjo 2013 UPF  javi.agenjo@gmail.com
	This class encapsulates the game, is in charge of creating the game, getting the user input, process the update and render.
*/

#pragma once

#include "framework/includes.h"
#include "framework/camera.h"
#include "framework/utils.h"
#include "framework/entities/entity.h"
#include "framework/entities/hackeableobject.h"
#include "graphics/shader.h"
#include "graphics/mesh.h"
#include "graphics/texture.h"
#include "graphics/light.h"
#include "framework/level.h"
#include "framework/ui.h"

struct MatrixColumn {
	float x = 0.0f;
	float y = 0.0f;
	float speed = 140.0f;
	int length = 12;
	float char_timer = 0.0f;
	std::vector<char> glyphs;
};

class Game
{
public:
	static Game* instance;

	//window
	SDL_Window* window;
	int window_width;
	int window_height;

	HCHANNEL theme_channel = 0;

	//some globals
	long frame;
    float time;
	float elapsed_time;
	int fps;
	bool must_exit;

	Entity* cube;
	Entity* sphere;

	Shader* shader;
	Texture* texture;

	Texture* dog;
	Texture* cat;
	Texture* vcr_def;

	Shader* ui_shader;
	Mesh* quad_mesh;
	Texture* ui_background;
	Texture* ui_background_darker;
	Texture* ui_button;

	bool on_top = false;

	Light* light = nullptr;

	UI* menu = nullptr;
	UI* options = nullptr;

	HackeableObject* currentHO = nullptr;
	HackeableObject* rootHO = nullptr;

	//some vars
	Camera* camera; //our global camera

	std::vector<Level*> levels;
	Level* current_level = nullptr;

	HackeableObject* activeCameraHO = nullptr;

	bool mouse_locked; //tells if the mouse is locked (not seen)

	// Matrix rain effect for menus
	bool matrix_enabled = true;
	std::vector<MatrixColumn> matrix_columns;
	float matrix_last_w = 0.0f;
	float matrix_last_h = 0.0f;

	Game( int window_width, int window_height, SDL_Window* window );

	//main functions
	void render( void );
	void update( double dt );

	void initMatrixEffect(int w, int h);
	void updateMatrixEffect(double seconds_elapsed, int w, int h);
	void renderMatrixEffect();

	void setMouseLocked(bool must_lock);

	//events
	void onKeyDown( SDL_KeyboardEvent event );
	void onKeyUp(SDL_KeyboardEvent event);
	void onMouseButtonDown( SDL_MouseButtonEvent event );
	void onMouseButtonUp(SDL_MouseButtonEvent event);
	void onMouseWheel(SDL_MouseWheelEvent event);
	void onGamepadButtonDown(SDL_JoyButtonEvent event);
	void onGamepadButtonUp(SDL_JoyButtonEvent event);
	void onResize(int width, int height);
	void drawUIQuad(Texture* tex, Shader* ui_shader, Mesh* quad_mesh, float w, float h, float x, float y, bool button);
	void renderLightIcon(Texture* icon_tex, Shader* ui_shader, Mesh* quad_mesh);
};
