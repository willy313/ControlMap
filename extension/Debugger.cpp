// What Fusion's debugger shows about the object. It shows actions, never keys.
#include "Common.hpp"

using namespace controlmap;

#ifndef CONTROL_MAP_BUILD
#define CONTROL_MAP_BUILD 0                         // ci/assemble.ps1 sets the number of the build on GitHub
#endif

#if EditorBuild

static constexpr struct { const TCHAR* title; const char* id; } lines[] = {
	{ _T("Last problem: "), "problem" }, { _T("Held down: "), "held" }, { _T("Device: "), "device" }, { _T("Build: "), "build" } };

void Extension::updateDebugger()
{
	if (!listedInDebugger)
	{
		listedInDebugger = true;
		for (const auto& line : lines)
			FusionDebugger.AddItemToDebugger(line.title, _T("none"), nullptr, nullptr, 0, line.id);
	}
	const auto show = [this](std::size_t line, const std::string& text)
	{
		if (shownInDebugger[line] == text)
			return;
		shownInDebugger[line] = text;
		FusionDebugger.UpdateItemInDebugger(lines[line].id, DarkEdif::UTF8ToTString(text));
	};

	for (const std::string& warning : map.takeWarnings())
	{
		show(0, warning);
		FusionDebugger.CF25PlusLog(_T("Control Map: %s"), DarkEdif::UTF8ToTString(warning).c_str());
	}
	if (damaged)
		show(0, "The settings of this object are damaged");

	std::string held;
	for (const Action& action : map.settings().actions)
		if (held.size() < 100 && map.isHeld(action.name))
			held += (held.empty() ? "" : ", ") + action.name;
	show(1, map.isWaiting("") ? "waiting for a new input" : held.empty() ? "none" : held);

	++gamepadLoops;
	show(2, std::string(deviceNames[static_cast<int>(shared->lastDevice)]) + (gamepadLoops > 2 ? ". This object gets no gamepad state from your events" : ""));
	show(3, std::to_string(CONTROL_MAP_BUILD));
}

#else

void Extension::updateDebugger() { map.takeWarnings(); }

#endif
