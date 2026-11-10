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

std::vector<Entity*> World::getAllEntities() {
	std::vector<Entity*> entities;
	std::vector<Entity*> toExplore;
	toExplore.push_back(root);
	while(toExplore.size() > 0){
		Entity* current = toExplore.back();
		toExplore.pop_back();
		if (current->children.size() > 0) {
			for (Entity* child : current->children) {
				toExplore.push_back(child);
			}
		}
		entities.push_back(current);
	}
	return entities;

}