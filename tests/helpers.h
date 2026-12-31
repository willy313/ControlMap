#pragma once
#include "../core/control_map.h"
#include "check.h"
#include <set>
#include <sstream>

using namespace controlmap;

// "space bottom escape": the inputs with these names
inline std::vector<Input> inputs(const std::string& names)
{
	std::istringstream words(names);
	std::vector<Input> result;
	for (std::string name; words >> name;)
	{
		if (findInput(name) == noInput)
			fail(__FILE__, __LINE__, "there is no input " + name);
		result.push_back(findInput(name));
	}
	return result;
}

inline void add(Settings& settings, const std::string& name, const std::string& keyboard, const std::string& gamepad, const std::string& fixed = "")
{
	settings.actions.push_back({ name, findInput(keyboard), findInput(gamepad), inputs(fixed) });
}

// The example of the design
inline Settings platformer()
{
	Settings settings;
	add(settings, "left", "a", "left_stick_left", "arrow_left dpad_left");
	add(settings, "right", "d", "left_stick_right", "arrow_right dpad_right");
	add(settings, "jump", "space", "bottom");
	add(settings, "use", "e", "left");
	add(settings, "pause", "none", "none", "escape start");
	return settings;
}

// A keyboard that a test presses, and that remembers which keys it was asked for
class TestKeyboard : public Keyboard
{
public:
	bool isActive() override { return active; }
	bool isDown(Input input) override
	{
		if (!active)
			fail(__FILE__, __LINE__, "a key was read while the window is not active");
		asked.insert(nameOf(input));
		return down.count(input) != 0;
	}
	bool isOtherKeyDown() override
	{
		if (!active)
			fail(__FILE__, __LINE__, "a key was read while the window is not active");
		asked.insert("other");
		return otherDown;
	}
	void hold(const std::string& names) { down.clear(); for (const Input input : inputs(names)) down.insert(input); }

	bool active = true, otherDown = false;
	std::set<Input> down;
	std::set<std::string> asked;
};
