#include "inputs.h"
#include <algorithm>
#include <iterator>

namespace controlmap
{

// The order is the one in the windows
static const InputInfo inputs[] = {
	{ "arrow_up", true }, { "arrow_down", true }, { "arrow_left", true }, { "arrow_right", true },
	{ "space", true }, { "enter", true }, { "shift", true }, { "ctrl", true }, { "alt", true }, { "tab", true },
	{ "backspace", false }, { "insert", false }, { "delete", false },
	{ "mouse_left", true }, { "mouse_right", true }, { "mouse_middle", true },
	{ "a", true }, { "b", true }, { "c", true }, { "d", true }, { "e", true }, { "f", true }, { "g", true }, { "h", true }, { "i", true },
	{ "j", true }, { "k", true }, { "l", true }, { "m", true }, { "n", true }, { "o", true }, { "p", true }, { "q", true }, { "r", true },
	{ "s", true }, { "t", true }, { "u", true }, { "v", true }, { "w", true }, { "x", true }, { "y", true }, { "z", true },
	{ "0", true }, { "1", true }, { "2", true }, { "3", true }, { "4", true }, { "5", true }, { "6", true }, { "7", true }, { "8", true }, { "9", true },
	{ "numpad_0", true }, { "numpad_1", true }, { "numpad_2", true }, { "numpad_3", true }, { "numpad_4", true },
	{ "numpad_5", true }, { "numpad_6", true }, { "numpad_7", true }, { "numpad_8", true }, { "numpad_9", true },
	{ "escape", false },
	// From here on the gamepad: names by position, in the way that SDL sees every gamepad
	{ "bottom", true }, { "right", true }, { "left", true }, { "top", true }, { "start", false }, { "back", true },
	{ "dpad_up", true }, { "dpad_down", true }, { "dpad_left", true }, { "dpad_right", true },
	{ "left_shoulder", true }, { "right_shoulder", true }, { "left_trigger", true }, { "right_trigger", true },
	{ "left_stick_up", true }, { "left_stick_down", true }, { "left_stick_left", true }, { "left_stick_right", true }, { "left_stick_click", true },
	{ "right_stick_up", true }, { "right_stick_down", true }, { "right_stick_left", true }, { "right_stick_right", true }, { "right_stick_click", true },
};

int inputCount() { return static_cast<int>(std::size(inputs)); }
const InputInfo& infoOf(Input input) { return inputs[input]; }
const char* nameOf(Input input) { return input == noInput ? "none" : inputs[input].name; }

Input findInput(std::string_view name)
{
	const auto found = std::find_if(std::begin(inputs), std::end(inputs), [&](const InputInfo& info) { return sameName(info.name, name); });
	return found == std::end(inputs) ? noInput : static_cast<Input>(found - std::begin(inputs));
}

Input escapeInput()
{
	static const Input escape = findInput("escape");
	return escape;
}

Device deviceOf(Input input) { return input > escapeInput() ? Device::Gamepad : Device::Keyboard; }

char lowerCase(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; }

bool sameName(std::string_view a, std::string_view b)
{
	return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](char x, char y) { return lowerCase(x) == lowerCase(y); });
}

}
