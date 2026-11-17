#include "target.h"
#include <fstream>

//load automata from json file
bool Target::loadFromFile(const std::string& filepath) {
	std::ifstream file(filepath);
	if (!file.is_open()) return false;

	json data;
	file >> data;

	current_state = data.value("initial_state", "");
	transitions.clear();

	if (data.contains("states")) {
		for (auto& [state_name, state_data] : data["states"].items()) {
			if (state_data.contains("transitions")) {
				for (auto& [signal, target_state] : state_data["transitions"].items()) {
					transitions[state_name][signal] = target_state.get<std::string>();
				}
			}
		}
	}
	return true;
}

//change state if current state accepts this signal
bool Target::sendSignal(const std::string& signal) {
	auto state_it = transitions.find(current_state);
	if (state_it != transitions.end()) {
		auto signal_it = state_it->second.find(signal);
		if (signal_it != state_it->second.end()) {
			current_state = signal_it->second;
			return true;
		}
	}
	return false;
}