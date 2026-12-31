#ifdef _WIN32
#include "Keys.hpp"
#include <cstring>
#include <string_view>

namespace controlmap
{

int keyOf(Input input)
{
	static constexpr struct { std::string_view name; int key; } keys[] = {
		{ "arrow_up", VK_UP }, { "arrow_down", VK_DOWN }, { "arrow_left", VK_LEFT }, { "arrow_right", VK_RIGHT }, { "space", VK_SPACE },
		{ "enter", VK_RETURN }, { "shift", VK_SHIFT }, { "ctrl", VK_CONTROL }, { "alt", VK_MENU }, { "tab", VK_TAB }, { "backspace", VK_BACK },
		{ "insert", VK_INSERT }, { "delete", VK_DELETE }, { "escape", VK_ESCAPE },
		{ "mouse_left", VK_LBUTTON }, { "mouse_right", VK_RBUTTON }, { "mouse_middle", VK_MBUTTON } };
	if (input == noInput || deviceOf(input) == Device::Gamepad)
		return 0;
	const std::string_view name = nameOf(input);
	constexpr std::string_view numpad = "numpad_";
	if (name.size() == 1)
		return name[0] >= 'a' ? name[0] - 'a' + 'A' : name[0];
	if (name.substr(0, numpad.size()) == numpad)
		return VK_NUMPAD0 + (name.back() - '0');
	for (const auto& entry : keys)
		if (entry.name == name)
			return entry.key;
	return 0;
}

Input inputOf(int key)
{
	for (Input input = 0; input < inputCount(); ++input)
		if (key != 0 && keyOf(input) == key)
			return input;
	return noInput;
}

}
#endif
