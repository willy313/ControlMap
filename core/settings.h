// What the developer sets up in the two windows of the editor, and what is saved in the object.
#pragma once
#include "inputs.h"
#include <optional>
#include <string>
#include <vector>

namespace controlmap
{

struct Action
{
	std::string name;
	Input keyboard = noInput, gamepad = noInput;     // the defaults of what the player can change. noInput: nothing to change
	std::vector<Input> fixed;                        // always work

	Input& input(Device device) { return device == Device::Keyboard ? keyboard : gamepad; }
	Input input(Device device) const { return device == Device::Keyboard ? keyboard : gamepad; }
	bool hasFixed(Input input) const;
};

struct Settings
{
	Settings();                                      // a new object: no actions, and the usual inputs ticked
	std::vector<bool> allowed;                       // for each input: the player can choose it
	std::vector<Action> actions;

	int find(std::string_view name) const;           // -1: there is no such action
};

bool operator==(const Settings& a, const Settings& b);

// ---- Checks ----

enum class Column { Name, Keyboard, Gamepad, Fixed };

struct Problem
{
	int action;
	Column column;
	std::string text;                                // what is wrong, and what to do
};

std::optional<Problem> firstProblem(const Settings& settings);
std::string freeName(const Settings& settings);      // for a new action: action1, action2...

// ---- Saving ----

std::string save(const Settings& settings);
std::optional<Settings> read(std::string_view saved);   // nothing: these are not settings of Control Map

}
