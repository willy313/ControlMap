#include "helpers.h"

static std::string problem(const Settings& settings)
{
	const auto found = firstProblem(settings);
	return found ? found->text : "none";
}

TEST("every input has its own name, and names are found in upper and lower case")
{
	for (Input input = 0; input < inputCount(); ++input)
		CHECK_EQUAL(findInput(nameOf(input)), input);
	CHECK_EQUAL(findInput("SPACE"), findInput("space"));
	CHECK_EQUAL(findInput("none"), noInput);
	CHECK_EQUAL(findInput(""), noInput);
	CHECK(deviceOf(findInput("mouse_left")) == Device::Keyboard);
	CHECK(deviceOf(findInput("escape")) == Device::Keyboard);
	CHECK(deviceOf(findInput("bottom")) == Device::Gamepad);
	CHECK(deviceOf(findInput("left")) == Device::Gamepad);
}

TEST("all inputs are ticked in a new object, except for a few")
{
	const Settings settings;
	std::string unticked;
	for (Input input = 0; input < inputCount(); ++input)
		if (!settings.allowed[static_cast<std::size_t>(input)])
			unticked += std::string(nameOf(input)) + " ";
	CHECK_EQUAL(unticked, "backspace insert delete escape start ");
	CHECK_EQUAL(problem(settings), "none");
}

TEST("problems name the actions and the input")
{
	CHECK_EQUAL(problem(platformer()), "none");

	Settings same = platformer();
	same.actions[3].keyboard = findInput("space");
	CHECK_EQUAL(problem(same), "jump and use both have \"space\". Choose another input for one of them.");
	CHECK_EQUAL(firstProblem(same)->action, 3);
	CHECK(firstProblem(same)->column == Column::Keyboard);

	Settings withFixed = platformer();
	withFixed.actions[3].fixed = inputs("bottom");
	CHECK_EQUAL(problem(withFixed), "jump and use both have \"bottom\". Choose another input for one of them.");
	CHECK(firstProblem(withFixed)->column == Column::Fixed);

	Settings twice = platformer();
	twice.actions[2].fixed = inputs("space");
	CHECK_EQUAL(problem(twice), "jump has \"space\" twice. Remove one of them.");

	Settings unticked = platformer();
	unticked.allowed[static_cast<std::size_t>(findInput("space"))] = false;
	CHECK_EQUAL(problem(unticked), "\"space\" is the default for jump. Tick it, or choose another default first.");

	Settings names = platformer();
	names.actions[3].name = "Jump";
	CHECK_EQUAL(problem(names), "Two actions have the name Jump. Give one of them another name.");
	names.actions[3].name = "";
	CHECK_EQUAL(problem(names), "Type a name for this action.");
}

TEST("a new action gets a name that is free")
{
	Settings settings;
	CHECK_EQUAL(freeName(settings), "action1");
	add(settings, "Action1", "none", "none");
	CHECK_EQUAL(freeName(settings), "action2");
}

TEST("settings are the same after saving and reading")
{
	Settings settings = platformer();
	settings.allowed[static_cast<std::size_t>(findInput("delete"))] = true;
	settings.allowed[static_cast<std::size_t>(findInput("tab"))] = false;
	settings.actions[0].name = "nach links gehen, ö";
	const auto read = controlmap::read(save(settings));
	CHECK(read.has_value());
	CHECK_EQUAL(save(*read), save(settings));
	CHECK(read->allowed == settings.allowed);
	CHECK_EQUAL(read->actions[0].name, "nach links gehen, ö");
	CHECK_EQUAL(read->actions[4].fixed.size(), 2u);
}

TEST("reading skips what it does not know, and refuses what is not from Control Map")
{
	const auto read = controlmap::read("ControlMap 1\ntick f77\nfuture thing\nkeyboard a\naction jump\nkeyboard bottom\ncolor red\ngamepad bottom\nfixed x\nfixed x\nfixed\ntick escape\n");
	CHECK(read.has_value());
	CHECK_EQUAL(save(*read), "ControlMap 1\naction jump\ngamepad bottom\nfixed x");
	CHECK(!controlmap::read("").has_value());
	CHECK(!controlmap::read("ControlMap 10\naction jump").has_value());
}

TEST("a line break in a name cannot break the saved settings")
{
	Settings settings;
	add(settings, "jump\nfixed a", "space", "none");
	CHECK_EQUAL(controlmap::read(save(settings))->actions[0].name, "jump fixed a");
}
