#pragma once

#include "framework/includes.h"
#include "framework/framework.h"

class Configuration {
public:
	Configuration() {};
	virtual ~Configuration() {};
	std::string name;
	int currentidx = 0;
	std::string value = "";
	std::vector<std::string> options;

	void updateValue(int idx) {
		value = options[idx];
		currentidx = idx;
	}
};

class Content {
public:
	Content() {}; 			// Constructor
	virtual ~Content() {}; 	// Destructor

	virtual void render();
	virtual void update();
};

class TextContent : public Content {
public:
	std::string text;

	void render();
	void update();

};


class ConfigContent : public Content {
public:
	std::vector<Configuration*> configurations;
	void render();
	void update();


};
