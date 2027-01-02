#include "helpers.h"

// A frame with one or more Control Map objects
struct Frame
{
	explicit Frame(const Settings& settings = platformer(), std::shared_ptr<Shared> shared = std::make_shared<Shared>(), const std::string& name = "Control Map")
		: shared(std::move(shared)), map(settings, this->shared, name) {}

	// One loop with these inputs held down. Returns what happened
	std::string hold(const std::string& names)
	{
		keyboard.hold(names);
		std::uint32_t buttons = 0;
		for (const Input input : std::set<Input>(keyboard.down))
			if (const char* const order[] = { "bottom", "right", "left", "top", "back", "guide", "start" }; deviceOf(input) == Device::Gamepad)
				for (unsigned i = 0; i < 7; ++i)
					if (order[i] == std::string(nameOf(input)))
						buttons |= 1u << i, keyboard.down.erase(input);
		if (gamepad)
			shared->setButtons(buttons);
		return loop();
	}
	std::string loop()
	{
		map.update(++number, keyboard);
		std::string happened;
		const auto add = [&](const std::string& what) { happened += (happened.empty() ? "" : " ") + what; };
		for (const Action& action : map.settings().actions)
		{
			if (map.wasPressed(action.name))
				add("+" + action.name);
			if (map.isHeld(action.name))
				add(action.name);
			if (map.wasReleased(action.name))
				add("-" + action.name);
		}
		for (const Event event : map.takeEvents())
			add(event == Event::Changed ? "changed" : event == Event::Refused ? "refused" : "device:" + std::string(deviceNames[static_cast<int>(shared->lastDevice)]));
		return happened;
	}
	std::string warnings()
	{
		std::string text;
		for (const Warning& warning : map.takeWarnings())
			text += (warning.event ? std::to_string(warning.event) + ": " : "") + warning.text + "\n";
		return text;
	}
	void waitFor(const std::string& action) { map.waitFor(action, keyboard); }
	std::string inputOf(const char* action, Device device = Device::Keyboard) { return map.inputOf(action, device); }

	std::shared_ptr<Shared> shared;
	ControlMap map;
	TestKeyboard keyboard;
	bool gamepad = true;
	long number = 0;
};

TEST("an action is pressed for one loop, held, and released for one loop")
{
	Frame frame;
	CHECK_EQUAL(frame.hold(""), "");
	CHECK_EQUAL(frame.hold("space"), "+jump jump");
	CHECK_EQUAL(frame.hold("space"), "jump");
	CHECK_EQUAL(frame.hold(""), "-jump");
	CHECK_EQUAL(frame.hold(""), "");
}

TEST("with several inputs, the first press and the last release count")
{
	Frame frame;
	frame.hold("");
	CHECK_EQUAL(frame.hold("a"), "+left left");
	CHECK_EQUAL(frame.hold("a arrow_left"), "left");
	CHECK_EQUAL(frame.hold("arrow_left"), "left");
	CHECK_EQUAL(frame.hold("a"), "left");           // from one to the other in the same loop
	CHECK_EQUAL(frame.hold(""), "-left");
}

TEST("events write names in upper or lower case, and a wrong name is reported once")
{
	Frame frame;
	frame.hold("");
	frame.hold("space");
	CHECK(frame.map.isHeld("JUMP"));
	CHECK(!frame.map.isHeld("jmup"));
	CHECK(!frame.map.isHeld("jmup"));
	CHECK_EQUAL(frame.warnings(), "There is no action \"jmup\"\n");
}

TEST("an input that is held down when a frame starts is held, but not pressed")
{
	Frame frame;
	CHECK_EQUAL(frame.hold("a bottom"), "left jump");
	CHECK_EQUAL(frame.hold("bottom"), "-left jump");
}

// ---- Not a keylogger ----

TEST("only assigned keys are read, others only while waiting, and none without the window")
{
	Frame frame;
	frame.hold("");
	frame.hold("space");
	CHECK(frame.keyboard.asked == (std::set<std::string>{ "a", "d", "space", "e", "arrow_left", "arrow_right", "escape" }));

	frame.waitFor("jump");
	frame.hold("");
	CHECK(frame.keyboard.asked.count("q") == 1);
	CHECK(frame.keyboard.asked.count("other") == 1);
	frame.hold("k");
	frame.hold("");
	frame.keyboard.asked.clear();
	frame.hold("");
	CHECK(frame.keyboard.asked == (std::set<std::string>{ "a", "d", "k", "e", "arrow_left", "arrow_right", "escape" }));

	frame.keyboard.active = false;                 // the test keyboard complains about every question
	frame.hold("space");
	frame.waitFor("jump");
	frame.hold("k");
}

TEST("everything is released when the window is not active, and the click that brings it back does nothing")
{
	Settings settings = platformer();
	add(settings, "attack", "mouse_left", "none");
	Frame frame(settings);
	frame.hold("");
	CHECK_EQUAL(frame.hold("space"), "+jump jump");
	frame.hold("space bottom");
	frame.keyboard.active = false;
	CHECK_EQUAL(frame.hold("space bottom"), "-jump");
	CHECK_EQUAL(frame.hold("space bottom"), "");
	frame.keyboard.active = true;
	CHECK_EQUAL(frame.hold("space mouse_left"), "");
	CHECK_EQUAL(frame.hold(""), "");
	CHECK_EQUAL(frame.hold("mouse_left"), "+attack attack device:keyboard");
}

TEST("the click that brings back the window is not chosen")
{
	Frame frame;
	frame.hold("");
	frame.waitFor("jump");
	frame.hold("");
	frame.keyboard.active = false;
	frame.hold("");
	frame.keyboard.active = true;
	CHECK_EQUAL(frame.hold("mouse_left"), "");
	CHECK(frame.map.isWaiting("jump"));
	frame.hold("");
	CHECK_EQUAL(frame.hold("mouse_left"), "changed");
}

// ---- The gamepad ----

TEST("each button of SDL has its input")
{
	const char* const names[] = { "bottom", "right", "left", "top", "back", "", "start", "left_stick_click", "right_stick_click", "left_shoulder", "right_shoulder",
		"dpad_up", "dpad_down", "dpad_left", "dpad_right" };
	Settings settings;
	for (const char* const name : names)
		if (*name)
			add(settings, name, "none", name);
	Frame frame(settings);
	for (unsigned i = 0; i < std::size(names); ++i)
	{
		frame.shared->setButtons(0);
		frame.loop();
		frame.shared->setButtons(1u << i);
		frame.loop();
		for (const char* const name : names)
			if (*name)
				CHECK_EQUAL(frame.map.wasPressed(name), name == names[i]);
	}
	frame.shared->setButtons(0xffff8020u);          // buttons that Control Map does not know
	CHECK_EQUAL(frame.loop(), "-dpad_right");
}

TEST("sticks and triggers are pressed above a half and released below a third")
{
	const char* const names[] = { "left_stick_right", "left_stick_down", "right_stick_right", "right_stick_down", "left_trigger", "right_trigger",
		"left_stick_left", "left_stick_up", "right_stick_left", "right_stick_up" };
	Settings settings;
	for (const char* const name : names)
		add(settings, name, "none", name);
	Frame frame(settings);
	frame.gamepad = false;
	const auto axis = [&](std::size_t number, int value)
	{
		std::array<int, 6> axes{};
		axes[number] = value;
		frame.shared->setAxes(axes);
		return frame.loop();
	};
	axis(0, 0);
	axis(0, 32767);                                  // the player switches to the gamepad
	axis(0, 0);
	for (std::size_t i = 0; i < 6; ++i)
	{
		const std::string name = names[i];
		CHECK_EQUAL(axis(i, 16000), "");
		CHECK_EQUAL(axis(i, 17000), "+" + name + " " + name);
		CHECK_EQUAL(axis(i, 12000), name);
		CHECK_EQUAL(axis(i, 11000), "-" + name);
		CHECK_EQUAL(axis(i, -32768), i < 4 ? "+" + std::string(names[i + 6]) + " " + names[i + 6] : "");
		axis(i, 0);
	}
}

TEST("without a state in a loop, the inputs of the gamepad are released")
{
	Frame frame;
	frame.hold("");
	CHECK_EQUAL(frame.hold("bottom"), "+jump jump device:gamepad");
	frame.gamepad = false;
	CHECK_EQUAL(frame.hold(""), "-jump");
	frame.gamepad = true;
	CHECK_EQUAL(frame.hold("bottom"), "jump");       // connected again with the button held down: not a new press
}

// ---- The device used last ----

TEST("the device changes with inputs that an action uses")
{
	Frame frame;
	frame.hold("");
	CHECK_EQUAL(frame.hold("bottom"), "+jump jump device:gamepad");
	CHECK_EQUAL(frame.hold("bottom q mouse_left"), "jump");
	CHECK_EQUAL(frame.hold("bottom space"), "jump device:keyboard");
	CHECK_EQUAL(frame.hold(""), "-jump");
}

// ---- Choosing inputs ----

TEST("the player chooses a new input, which replaces the one of the same device")
{
	Frame frame;
	frame.hold("");
	frame.waitFor("jump");
	CHECK(frame.map.isWaiting("jump"));
	CHECK(frame.map.isWaiting(""));
	CHECK(!frame.map.isWaiting("use"));
	CHECK_EQUAL(frame.hold(""), "");
	CHECK_EQUAL(frame.hold("k"), "changed");
	CHECK(!frame.map.isWaiting(""));
	CHECK_EQUAL(frame.inputOf("jump"), "k");
	CHECK_EQUAL(frame.inputOf("jump", Device::Gamepad), "bottom");
	CHECK_EQUAL(frame.hold("k"), "");               // still the same press
	CHECK_EQUAL(frame.hold(""), "");
	CHECK_EQUAL(frame.hold("space"), "");
	CHECK_EQUAL(frame.hold("k"), "+jump jump");

	frame.hold("");
	frame.waitFor("jump");
	CHECK_EQUAL(frame.hold("top"), "changed device:gamepad");
	CHECK_EQUAL(frame.inputOf("jump"), "k");
	CHECK_EQUAL(frame.inputOf("jump", Device::Gamepad), "top");
}

TEST("nothing responds while waiting, and what is held down is not chosen")
{
	Frame frame;
	frame.hold("");
	CHECK_EQUAL(frame.hold("a enter"), "+left left");
	frame.waitFor("jump");
	CHECK_EQUAL(frame.hold("a enter"), "");
	CHECK(frame.map.isWaiting("jump"));
	CHECK_EQUAL(frame.hold(""), "");
	CHECK_EQUAL(frame.hold("enter"), "changed");
	CHECK_EQUAL(frame.inputOf("jump"), "enter");
}

TEST("two actions swap")
{
	Frame frame;
	frame.hold("");
	frame.waitFor("jump");
	CHECK_EQUAL(frame.hold("e"), "changed");
	CHECK_EQUAL(frame.inputOf("jump"), "e");
	CHECK_EQUAL(frame.inputOf("use"), "space");
}

TEST("escape cancels, and does not pause the game")
{
	Frame frame;
	frame.hold("");
	frame.waitFor("jump");
	CHECK_EQUAL(frame.hold("escape"), "");
	CHECK(!frame.map.isWaiting(""));
	CHECK_EQUAL(frame.hold("escape"), "");
	frame.hold("");
	CHECK_EQUAL(frame.hold("escape"), "+pause pause");
	CHECK_EQUAL(frame.inputOf("jump"), "space");
}

TEST("the same input again ends the waiting without a change")
{
	Frame frame;
	frame.hold("");
	frame.waitFor("jump");
	CHECK_EQUAL(frame.hold("space"), "");
	CHECK(!frame.map.isWaiting(""));
}

TEST("inputs that are not ticked, belong to others for good, or are unknown are refused")
{
	Frame frame;
	frame.hold("");
	frame.waitFor("jump");
	for (const char* const name : { "delete", "arrow_left", "start" })
	{
		CHECK_EQUAL(frame.hold(name), "refused");
		CHECK_EQUAL(frame.hold(name), "");
		CHECK_EQUAL(frame.hold(""), "");
		CHECK(frame.map.isWaiting("jump"));
	}
	frame.keyboard.otherDown = true;
	CHECK_EQUAL(frame.hold(""), "refused");
	CHECK_EQUAL(frame.hold(""), "");
	frame.keyboard.otherDown = false;
	CHECK_EQUAL(frame.hold("delete k"), "changed");  // a good one in the same loop counts
}

TEST("a device without a default cannot be changed")
{
	Settings settings = platformer();
	add(settings, "map", "tab", "none");
	Frame frame(settings);
	frame.hold("");
	frame.waitFor("map");
	CHECK_EQUAL(frame.hold("bottom"), "refused");
	CHECK_EQUAL(frame.hold("m"), "changed");
	frame.hold("");
	frame.waitFor("pause");
	CHECK(!frame.map.isWaiting(""));
	CHECK_EQUAL(frame.warnings(), "An input was refused for map: it has no gamepad default\nThe player can't change the inputs of pause: it has no default\n");
}

// ---- Warnings for the developer ----

TEST("a warning has the event with the mistake, and comes once for each event")
{
	Frame frame;
	int event = 12;
	frame.map.currentEvent = [&] { return event; };
	for (const int number : { 12, 42, 12, 42 })
	{
		event = number;
		frame.map.isHeld("jmp");
	}
	CHECK_EQUAL(frame.warnings(), "12: There is no action \"jmp\"\n42: There is no action \"jmp\"\n");
	CHECK_EQUAL(frame.warnings(), "");
}

TEST("a refused input tells why, with the event that started the waiting, and never which key it was")
{
	Frame frame;
	int event = 7;
	frame.map.currentEvent = [&] { return event; };
	frame.hold("");
	frame.waitFor("jump");
	event = 99;
	for (const char* const name : { "delete", "insert", "arrow_left", "start" })
	{
		frame.hold(name);
		frame.hold("");
	}
	frame.keyboard.otherDown = true;
	frame.hold("");
	CHECK_EQUAL(frame.warnings(), "7: An input was refused for jump: the input is not ticked in Edit inputs\n"
		"7: An input was refused for jump: the input is a fixed input of another action\n"
		"7: An input was refused for jump: Control Map doesn't know this key\n");
	frame.keyboard.otherDown = false;
	frame.hold("");
	CHECK_EQUAL(frame.hold("delete k"), "changed");
	CHECK_EQUAL(frame.warnings(), "");
}

TEST("only one half of the gamepad is set")
{
	Settings noSticks = platformer();
	for (Input input = 0; input < inputCount(); ++input)
		if (const std::string name = nameOf(input); name.find("stick") != name.npos || name.find("trigger") != name.npos)
			noSticks.allowed[static_cast<std::size_t>(input)] = false;
	for (Action& action : noSticks.actions)
		action.gamepad = noInput;
	const auto play = [](const Settings& settings, bool buttons, bool sticks, int loops)
	{
		Frame frame(settings);
		frame.gamepad = false;
		frame.map.currentEvent = [] { return 5; };
		for (int i = 0; i < loops; ++i)
		{
			if (buttons)
				frame.map.setButtons(0);
			if (sticks)
				frame.map.setAxes({});
			frame.loop();
		}
		return frame.warnings();
	};
	CHECK_EQUAL(play(platformer(), true, true, 200), "");
	CHECK_EQUAL(play(platformer(), false, false, 200), "");
	CHECK_EQUAL(play(platformer(), true, false, 30), "");
	CHECK_EQUAL(play(platformer(), true, false, 200), "5: This sets the gamepad buttons, but nothing sets the sticks and triggers\n");
	CHECK_EQUAL(play(platformer(), false, true, 200), "5: This sets the sticks and triggers, but nothing sets the gamepad buttons\n");
	CHECK_EQUAL(play(noSticks, true, false, 200), "");
}

TEST("a button layout that cannot be read")
{
	const auto load = [](const char* text) { Frame frame; frame.map.load(text); return frame.warnings(); };
	CHECK_EQUAL(load(""), "");
	CHECK_EQUAL(load("jump/keyboard=k;use/gamepad=top"), "");
	CHECK_EQUAL(load("1920x1080"), "The button layout could not be read. The defaults are used\n");
	CHECK_EQUAL(load("jump/keyboard=k;use/gamepad=k"), "A part of the button layout could not be read\n");
	CHECK_EQUAL(load("jmp/keyboard=k"), "The button layout has an action that does not exist: \"jmp\"\n");
}

TEST("a click that is chosen cannot start the waiting again")
{
	Frame frame;
	frame.hold("");
	frame.waitFor("jump");
	CHECK_EQUAL(frame.hold("mouse_left"), "changed");
	frame.waitFor("jump");                           // the same click is on the button of the menu
	CHECK(!frame.map.isWaiting(""));
	frame.hold("mouse_left");
	frame.waitFor("use");
	CHECK(!frame.map.isWaiting(""));
	frame.hold("");
	frame.waitFor("use");
	CHECK(frame.map.isWaiting("use"));
}

TEST("the same, when Fusion runs the event for the click before the object sees it")
{
	Frame frame;
	frame.hold("");
	frame.waitFor("jump");
	frame.hold("");
	frame.keyboard.hold("mouse_left");
	frame.waitFor("use");
	CHECK(!frame.map.isWaiting(""));
	CHECK_EQUAL(frame.hold("mouse_left"), "changed");
	CHECK_EQUAL(frame.inputOf("jump"), "mouse_left");
	CHECK_EQUAL(frame.inputOf("use"), "e");
}

TEST("waiting can move to another action, and can be cancelled")
{
	Frame frame;
	frame.hold("");
	frame.waitFor("jump");
	frame.hold("");
	frame.waitFor("use");
	CHECK(!frame.map.isWaiting("jump"));
	frame.hold("");
	frame.map.cancelWaiting(frame.keyboard);
	CHECK(!frame.map.isWaiting(""));
	CHECK_EQUAL(frame.hold("space"), "+jump jump");
}

// ---- Several objects ----

TEST("while one object waits, no other one responds")
{
	Frame walking;
	Settings settings;
	add(settings, "steer_left", "a", "left_stick_left");
	add(settings, "horn", "space", "bottom");
	Frame driving(settings, walking.shared, "Driving");
	walking.hold(""), driving.hold("");
	CHECK_EQUAL(walking.hold("space"), "+jump jump");
	CHECK_EQUAL(driving.hold("space"), "+horn horn");
	walking.hold(""), driving.hold("");

	driving.waitFor("horn");
	CHECK_EQUAL(walking.hold("e"), "");
	CHECK_EQUAL(driving.hold("e"), "changed");
	CHECK(!walking.map.isWaiting(""));
	CHECK_EQUAL(walking.hold("e"), "");
	CHECK_EQUAL(driving.hold("e"), "");
	walking.hold(""), driving.hold("");
	CHECK_EQUAL(walking.hold("e"), "+use use");      // another object may have the same input
	CHECK_EQUAL(driving.hold("e"), "+horn horn");
}

TEST("the waiting ends with its object")
{
	const auto shared = std::make_shared<Shared>();
	Frame walking(platformer(), shared);
	{
		Frame driving(platformer(), shared, "Driving");
		walking.hold(""), driving.hold("");
		driving.waitFor("jump");
	}
	CHECK_EQUAL(walking.hold("space"), "+jump jump");
}

TEST("the gamepad and the device are shared")
{
	Frame walking;
	Frame driving(platformer(), walking.shared, "Driving");
	driving.gamepad = false;
	walking.hold(""), driving.hold("");
	CHECK_EQUAL(walking.hold("bottom"), "+jump jump device:gamepad");
	CHECK_EQUAL(driving.hold(""), "+jump jump device:gamepad");
}

TEST("choices stay in the next frame, for each object by its name")
{
	const auto shared = std::make_shared<Shared>();
	{
		Frame walking(platformer(), shared), driving(platformer(), shared, "Driving");
		walking.hold(""), driving.hold("");
		walking.waitFor("jump");
		walking.hold("k"), driving.hold("k");
	}
	Frame walking(platformer(), shared), driving(platformer(), shared, "Driving");
	CHECK_EQUAL(walking.inputOf("jump"), "k");
	CHECK_EQUAL(driving.inputOf("jump"), "space");
	CHECK_EQUAL(walking.hold("k"), "");              // counts its loops from 1 again; this is still the choosing press
	walking.hold("");
	CHECK_EQUAL(walking.hold("k"), "+jump jump");
}

// ---- The button layout as text ----

TEST("the button layout has only what the player changed")
{
	Frame frame;
	frame.hold("");
	CHECK_EQUAL(frame.map.buttonLayout(), "");
	frame.waitFor("jump");
	frame.hold("e");
	frame.hold("");
	frame.waitFor("jump");
	frame.hold("top");
	CHECK_EQUAL(frame.map.buttonLayout(), "jump/keyboard=e;jump/gamepad=top;use/keyboard=space");

	Frame later;
	later.map.load(frame.map.buttonLayout());
	CHECK_EQUAL(later.map.buttonLayout(), frame.map.buttonLayout());
	CHECK_EQUAL(later.hold(""), "");                 // no event after loading
	later.map.load("");
	CHECK_EQUAL(later.map.buttonLayout(), "");
}

TEST("every order of the actions loads the same, also after a circle of swaps")
{
	Frame frame;
	for (const char* const text : { "left/keyboard=d;right/keyboard=space;jump/keyboard=a", "jump/keyboard=a;left/keyboard=d;right/keyboard=space" })
	{
		frame.map.load(text);
		CHECK_EQUAL(frame.map.buttonLayout(), "left/keyboard=d;right/keyboard=space;jump/keyboard=a");
	}
}

TEST("loading skips what does not fit any more, and never gives two actions the same input")
{
	Frame frame;
	frame.map.load("fly/keyboard=x;jump/keyboard=delete;use/keyboard=arrow_left;left/keyboard=nonsense;pause/keyboard=p;;garbage;=/;jump/gamepad=x;use/keyboard=x;jump/keyboard=x");
	CHECK_EQUAL(frame.map.buttonLayout(), "jump/keyboard=x;use/keyboard=space");
	CHECK_EQUAL(frame.hold(""), "");
}

TEST("names with special characters survive the text")
{
	Settings settings;
	add(settings, "a/b=c;d%2 ö", "space", "none");
	Frame frame(settings);
	frame.map.load("a%2Fb%3Dc%3Bd%252 ö/keyboard=k");
	CHECK_EQUAL(frame.inputOf("a/b=c;d%2 ö"), "k");
	CHECK_EQUAL(frame.map.buttonLayout(), "a%2Fb%3Dc%3Bd%252 ö/keyboard=k");
}

TEST("reset brings the defaults back and runs Input was changed once")
{
	Frame frame;
	frame.map.load("jump/keyboard=k");
	frame.map.reset();
	CHECK_EQUAL(frame.hold("space"), "changed");     // held down before it became the input: not a press
	CHECK_EQUAL(frame.hold(""), "");
	CHECK_EQUAL(frame.hold("space"), "+jump jump");
	Frame next(platformer(), frame.shared);
	CHECK_EQUAL(next.inputOf("jump"), "space");
}

TEST("the input of an action, or else its first fixed one")
{
	Frame frame;
	CHECK_EQUAL(frame.inputOf("left"), "a");
	CHECK_EQUAL(frame.inputOf("pause"), "escape");
	CHECK_EQUAL(frame.inputOf("pause", Device::Gamepad), "start");
	CHECK_EQUAL(frame.inputOf("nothing"), "");
}
