#pragma once

#include "framework/includes.h"
#include "framework/framework.h"

class Configuration {
public:
	Configuration() {};
	virtual ~Configuration() {};
	std::string name;
	int currentidx = 0;
	std::vector<std::string> options;
	bool ontopfront = false;
	bool ontopback = false;

	std::string getCurrentOption() {
		if (currentidx >= 0 && currentidx < options.size()) {
			return options[currentidx];
		}
		return "";
	}
};

class Content {
public:
	std::string name = "";
	std::string type = "";
	bool ontop = false;
	Content() {}; 			// Constructor
	virtual ~Content() {}; 	// Destructor
};

class TextContent : public Content {
public:
	std::string text;
};


class ConfigContent : public Content {
public:
	std::vector<Configuration*> configurations;
};
