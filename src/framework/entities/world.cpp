#include "framework/entities/world.h"

World* World::instance = nullptr;

World::World() {
	instance = this;
	root = new Entity();
}

World::~World() {
	if (root) {
		delete root;
		root = nullptr;
	}
	instance = nullptr;
}