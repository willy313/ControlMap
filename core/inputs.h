// All inputs that Control Map knows, with the names that events and saved button layouts use. A name never changes.
#pragma once
#include <string_view>

namespace controlmap
{

enum class Device { Keyboard, Gamepad };         // the mouse belongs to the keyboard
constexpr const char* deviceNames[] = { "keyboard", "gamepad" };

using Input = int;                               // the place in the list of inputs, which may change with a new version
constexpr Input noInput = -1;

struct InputInfo
{
	const char* name;
	bool allowed;                                // ticked in a new object: the player can choose it
};

int inputCount();
const InputInfo& infoOf(Input input);
const char* nameOf(Input input);                 // "none" for noInput
Device deviceOf(Input input);
Input findInput(std::string_view name);          // noInput: there is none with this name

// Escape cancels while the game waits for an input. The player can never choose it, but it can be a fixed input
Input escapeInput();

// ---- Names that people type: upper and lower case are the same ----

char lowerCase(char c);
bool sameName(std::string_view a, std::string_view b);

}
