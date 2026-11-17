#pragma once
#include <string>
#include <map>
#include "framework/extra/json.h"

using json = nlohmann::json;

class Target {
public:
	std::string current_state;
	//maps: state_name -> (signal_name -> next_state_name)
	std::map<std::string, std::map<std::string, std::string>> transitions;

	bool loadFromFile(const std::string& filepath);
	bool sendSignal(const std::string& signal);
};