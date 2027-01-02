#include "control_map.h"
#include <algorithm>
#include <iterator>
#include <utility>

namespace controlmap
{

static std::string lowerCase(std::string_view text)
{
	std::string result(text);
	std::transform(result.begin(), result.end(), result.begin(), [](char c) { return lowerCase(c); });
	return result;
}

static std::size_t at(int index) { return static_cast<std::size_t>(index); }

// ---- The gamepad ----

void Shared::setButtons(std::uint32_t newButtons)
{
	buttons = newButtons;
	hasButtons = true;
}

void Shared::setAxes(const std::array<int, 6>& newAxes)
{
	axes = newAxes;
	hasAxes = true;
}

void Shared::readGamepad()
{
	const bool wasHere = gamepadIsHere;
	gamepadIsHere = hasButtons || hasAxes;
	gamepadIsNew = gamepadIsHere && !wasHere;

	// In the order of SDL's numbers. The one without a name is the button that belongs to the system of the gamepad
	static constexpr const char* buttonNames[] = { "bottom", "right", "left", "top", "back", nullptr, "start", "left_stick_click", "right_stick_click",
		"left_shoulder", "right_shoulder", "dpad_up", "dpad_down", "dpad_left", "dpad_right" };
	for (std::size_t i = 0; i < std::size(buttonNames); ++i)
		if (buttonNames[i])
			gamepad[at(findInput(buttonNames[i]))] = hasButtons && (buttons >> i & 1);

	// A stick counts as pressed above one half of its way, and as released only below a third, so that it does not flicker
	constexpr int pressedAbove = 32767 * 50 / 100, releasedBelow = 32767 * 35 / 100;
	static constexpr struct { const char* name; std::size_t axis; int direction; } directions[] = {
		{ "left_stick_left", 0, -1 }, { "left_stick_right", 0, 1 }, { "left_stick_up", 1, -1 }, { "left_stick_down", 1, 1 },
		{ "right_stick_left", 2, -1 }, { "right_stick_right", 2, 1 }, { "right_stick_up", 3, -1 }, { "right_stick_down", 3, 1 },
		{ "left_trigger", 4, 1 }, { "right_trigger", 5, 1 } };
	for (const auto& direction : directions)
	{
		const std::size_t input = at(findInput(direction.name));
		const int value = std::clamp(axes[direction.axis], -32768, 32767) * direction.direction;
		gamepad[input] = hasAxes && value > (gamepad[input] ? releasedBelow : pressedAbove);
	}
	loopsWithOne = hasButtons != hasAxes ? loopsWithOne + 1 : 0;
	hasButtons = hasAxes = false;
}

// ---- What the objects share ----

void Shared::startLoop(long number, Keyboard& keyboard)
{
	if (started && loop == number)
		return;
	started = true;
	loop = number;
	readGamepad();
	for (auto input = ignored.begin(); input != ignored.end();)
		input = isDown(*input, keyboard) ? std::next(input) : ignored.erase(input);
}

bool Shared::isDown(Input input, Keyboard& keyboard) const
{
	return keyboard.isActive() && (deviceOf(input) == Device::Gamepad ? gamepad[at(input)] : keyboard.isDown(input));
}

void Shared::ignoreHeldInputs(Keyboard& keyboard)
{
	for (Input input = 0; input < inputCount(); ++input)
		if (isDown(input, keyboard))
			ignored.insert(input);
}

// ---- An object ----

ControlMap::ControlMap(Settings settings, std::shared_ptr<Shared> sharedByAll, std::string name)
	: defaults(std::move(settings)), now(defaults), shared(std::move(sharedByAll)), objectName(std::move(name)), states(defaults.actions.size()),
	  down(at(inputCount())), muted(at(inputCount())), deviceSeen(shared->lastDevice), heldWhileWaiting(at(inputCount()))
{
	if (shared->objects++ == 0)
		shared->started = false;                 // a new frame, which counts its loops from the start again

	std::vector<Choice> chosen;
	for (const auto& [action, inputs] : shared->choices[objectName])
		for (const Input input : inputs)
			if (input != noInput)
				chosen.push_back({ action, input });
	choose(chosen);
	inputsChanged = false;
}

ControlMap::~ControlMap()
{
	--shared->objects;
	if (shared->waiting == this)
		shared->waiting = nullptr;
}

template <class Do> void ControlMap::forEachInput(const Action& action, Do what) const
{
	for (const Input input : { action.keyboard, action.gamepad })
		if (input != noInput)
			what(input);
	for (const Input input : action.fixed)
		what(input);
}

bool ControlMap::uses(Input wanted) const
{
	bool found = false;
	for (const Action& action : now.actions)
		forEachInput(action, [&](Input input) { found = found || input == wanted; });
	return found;
}

int ControlMap::find(std::string_view action)
{
	const int found = now.find(action);
	if (found == -1)
		warn("There is no action \"" + std::string(action) + "\"");
	return found;
}

std::vector<Event> ControlMap::takeEvents() { return std::exchange(events, {}); }

// ---- Help for the developer ----

static bool isAxis(std::string_view input)           // a direction of a stick, or a trigger
{
	const auto has = [&](const char* part) { return input.find(part) != std::string_view::npos; };
	return has("trigger") || (has("stick") && !has("click"));
}

void ControlMap::warn(std::string text, int event)
{
	if (warned.insert({ event, lowerCase(text) }).second)
		warnings.push_back({ event, std::move(text) });
}

std::vector<Warning> ControlMap::takeWarnings() { return std::exchange(warnings, {}); }

void ControlMap::setButtons(std::uint32_t buttons)
{
	shared->setButtons(buttons);
	buttonsEvent = currentEvent();
}

void ControlMap::setAxes(const std::array<int, 6>& axes)
{
	shared->setAxes(axes);
	axesEvent = currentEvent();
}

// The events pass only one half of the gamepad. That is right if nothing can use the other half, and normal for a few loops
void ControlMap::warnAboutGamepad()
{
	if (shared->loopsWithOne < 60 || (buttonsEvent == -1 && axesEvent == -1))
		return;
	const bool needsAxes = buttonsEvent != -1;
	bool isUsed = false;
	for (Input input = 0; input < inputCount(); ++input)
		isUsed = isUsed || (deviceOf(input) == Device::Gamepad && isAxis(nameOf(input)) == needsAxes && (now.allowed[at(input)] || uses(input)));
	if (isUsed)
		warn(needsAxes ? "This sets the gamepad buttons, but nothing sets the sticks and triggers" : "This sets the sticks and triggers, but nothing sets the gamepad buttons",
			needsAxes ? buttonsEvent : axesEvent);
}

// ---- Every loop ----

void ControlMap::update(long loop, Keyboard& keyboard)
{
	shared->startLoop(loop, keyboard);
	if (shared->waiting == this)
		lookForChoice(keyboard);
	if (shared->waiting)
		rest();
	else
		readInputs(keyboard);
	warnAboutGamepad();
	isNew = false;

	if (deviceSeen != shared->lastDevice)
	{
		deviceSeen = shared->lastDevice;
		events.push_back(Event::SwitchedDevice);
	}
}

void ControlMap::rest()
{
	std::fill(states.begin(), states.end(), State{});
	std::fill(down.begin(), down.end(), false);
}

// The click that brings back the window is not meant for the game
bool ControlMap::windowIsBack(Keyboard& keyboard)
{
	const bool wasActiveBefore = std::exchange(wasActive, keyboard.isActive());
	return wasActive && !wasActiveBefore;
}

void ControlMap::readInputs(Keyboard& keyboard)
{
	const bool isBack = windowIsBack(keyboard);
	std::vector<bool> downNow(down.size()), pressedNow(down.size());
	for (const Action& action : now.actions)
		forEachInput(action, [&](Input input)
		{
			const std::size_t i = at(input);
			const bool isDown = shared->isDown(input, keyboard);
			if (!isDown)
				muted[i] = false;
			else if (isBack || (inputsChanged && !down[i]))
				muted[i] = true;
			downNow[i] = isDown && !muted[i] && shared->ignored.count(input) == 0;

			// What is already held down when a frame starts is held, but it was not pressed in this frame
			const bool wasHeldBefore = isNew || (deviceOf(input) == Device::Gamepad && shared->gamepadIsNew);
			pressedNow[i] = downNow[i] && !down[i] && !wasHeldBefore;
			if (pressedNow[i])
				shared->lastDevice = deviceOf(input);
		});
	down = std::move(downNow);
	inputsChanged = false;

	for (std::size_t i = 0; i < states.size(); ++i)
	{
		const bool wasHeld = states[i].held;
		bool held = false, pressed = false;
		forEachInput(now.actions[i], [&](Input input) { held = held || down[at(input)]; pressed = pressed || pressedNow[at(input)]; });
		states[i] = { held, pressed && !wasHeld, wasHeld && !held };
	}
}

bool ControlMap::wasPressed(std::string_view action) { const int i = find(action); return i != -1 && states[at(i)].pressed; }
bool ControlMap::isHeld(std::string_view action) { const int i = find(action); return i != -1 && states[at(i)].held; }
bool ControlMap::wasReleased(std::string_view action) { const int i = find(action); return i != -1 && states[at(i)].released; }

// ---- Waiting for an input ----

void ControlMap::waitFor(std::string_view action, Keyboard& keyboard)
{
	const int wanted = find(action);
	if (wanted == -1)
		return;
	if (now.actions[at(wanted)].keyboard == noInput && now.actions[at(wanted)].gamepad == noInput)
	{
		warn("The player can't change the inputs of " + now.actions[at(wanted)].name + ": it has no default");
		return;
	}

	// The player may choose the mouse button while pointing at a button of the game that starts the waiting. That click is
	// the answer. It must not start the waiting again, no matter whether the click or the input comes first
	if (shared->waiting)
		shared->waiting->lookForChoice(keyboard);
	if (shared->chosenLast != noInput && shared->ignored.count(shared->chosenLast) != 0 && shared->isDown(shared->chosenLast, keyboard))
		return;
	if (shared->waiting == this && waitingAction == wanted)
		return;

	if (shared->waiting)
		shared->waiting->waitingAction = -1;
	shared->waiting = this;
	waitingAction = wanted;
	waitingEvent = currentEvent();
	for (Input input = 0; input < inputCount(); ++input)
		heldWhileWaiting[at(input)] = shared->isDown(input, keyboard);
	otherHeldWhileWaiting = keyboard.isActive() && keyboard.isOtherKeyDown();
}

void ControlMap::lookForChoice(Keyboard& keyboard)
{
	const bool isBack = windowIsBack(keyboard);
	std::vector<Input> pressed;
	for (Input input = 0; input < inputCount(); ++input)
	{
		const bool isDown = shared->isDown(input, keyboard);
		const bool wasHeldBefore = isBack || heldWhileWaiting[at(input)] || (deviceOf(input) == Device::Gamepad && shared->gamepadIsNew);
		if (isDown && !wasHeldBefore)
			pressed.push_back(input);
		heldWhileWaiting[at(input)] = isDown;
	}
	const bool otherIsDown = keyboard.isActive() && keyboard.isOtherKeyDown();
	std::string refusedBecause = otherIsDown && !otherHeldWhileWaiting && !isBack ? "Control Map doesn't know this key" : "";
	otherHeldWhileWaiting = otherIsDown;

	if (std::find(pressed.begin(), pressed.end(), escapeInput()) != pressed.end())
		return endWaiting(keyboard);

	for (const Input input : pressed)
	{
		const Answer answer = choose(now.actions[at(waitingAction)], input);
		if (answer != Answer::Chosen && answer != Answer::Kept)
		{
			refusedBecause = answer == Answer::NoDefault ? "it has no " + std::string(deviceNames[static_cast<int>(deviceOf(input))]) + " default"
				: answer == Answer::NotTicked ? "the input is not ticked in Edit inputs" : "the input is a fixed input of another action";
			continue;
		}
		if (answer == Answer::Chosen)
		{
			rememberChoices();
			events.push_back(Event::Changed);
		}
		shared->chosenLast = input;
		shared->lastDevice = deviceOf(input);
		return endWaiting(keyboard);
	}
	if (refusedBecause.empty())
		return;
	warn("An input was refused for " + now.actions[at(waitingAction)].name + ": " + refusedBecause, waitingEvent);
	events.push_back(Event::Refused);
}

void ControlMap::endWaiting(Keyboard& keyboard)
{
	waitingAction = -1;
	shared->waiting = nullptr;
	shared->ignoreHeldInputs(keyboard);
}

void ControlMap::cancelWaiting(Keyboard& keyboard)
{
	if (shared->waiting == this)
		endWaiting(keyboard);
}

bool ControlMap::isWaiting(std::string_view action)
{
	if (shared->waiting != this)
		return false;
	return action.empty() || find(action) == waitingAction;
}

// ---- Choices ----

ControlMap::Answer ControlMap::choose(Action& action, Input input)
{
	Input& current = action.input(deviceOf(input));
	if (current == noInput)
		return Answer::NoDefault;
	if (current == input || action.hasFixed(input))
		return Answer::Kept;
	if (!now.allowed[at(input)])
		return Answer::NotTicked;
	for (const Action& other : now.actions)
		if (other.hasFixed(input))
			return Answer::IsFixed;

	for (Action& other : now.actions)
		if (other.input(deviceOf(input)) == input)
			other.input(deviceOf(input)) = current;      // the two swap
	current = input;
	return Answer::Chosen;
}

// Starts from the defaults. Names that do not exist any more are skipped
void ControlMap::choose(const std::vector<Choice>& choices)
{
	now = defaults;
	for (const Choice& choice : choices)
		if (const int action = now.find(choice.action); action != -1)
			choose(now.actions[at(action)], choice.input);
	inputsChanged = true;
}

// Objects in different frames can have the same name and other actions: their choices stay
void ControlMap::rememberChoices()
{
	Shared::Choices& choices = shared->choices[objectName];
	for (std::size_t i = 0; i < now.actions.size(); ++i)
	{
		const Action& action = now.actions[i];
		const auto changed = [&](Device device) { return action.input(device) == defaults.actions[i].input(device) ? noInput : action.input(device); };
		choices[lowerCase(action.name)] = { changed(Device::Keyboard), changed(Device::Gamepad) };
	}
}

void ControlMap::reset()
{
	choose({});
	rememberChoices();
	events.push_back(Event::Changed);
}

std::string ControlMap::inputOf(std::string_view actionName, Device device)
{
	const int i = find(actionName);
	if (i == -1)
		return {};
	const Action& action = now.actions[at(i)];
	if (action.input(device) != noInput)
		return nameOf(action.input(device));
	const auto fixed = std::find_if(action.fixed.begin(), action.fixed.end(), [&](Input input) { return deviceOf(input) == device; });
	return fixed == action.fixed.end() ? std::string() : nameOf(*fixed);
}

// ---- The button layout as text: jump/keyboard=k;use/gamepad=left ----

static bool isSpecial(char c) { return static_cast<unsigned char>(c) < ' ' || c == '%' || c == '/' || c == '=' || c == ';'; }
constexpr char hexDigits[] = "0123456789ABCDEF";

static std::string escaped(const std::string& name)
{
	std::string result;
	for (const char c : name)
		if (isSpecial(c))
			result.append({ '%', hexDigits[static_cast<unsigned char>(c) >> 4], hexDigits[c & 15] });
		else
			result += c;
	return result;
}

static std::string unescaped(std::string_view name)
{
	const std::string_view digits(hexDigits);
	std::string result;
	for (std::size_t i = 0; i < name.size(); ++i)
	{
		const std::size_t high = i + 2 < name.size() ? digits.find(name[i + 1]) : digits.npos;
		const std::size_t low = i + 2 < name.size() ? digits.find(name[i + 2]) : digits.npos;
		if (name[i] != '%' || high == digits.npos || low == digits.npos)
			result += name[i];
		else
		{
			result += static_cast<char>(high * 16 + low);
			i += 2;
		}
	}
	return result;
}

std::string ControlMap::buttonLayout() const
{
	std::string text;
	for (std::size_t i = 0; i < now.actions.size(); ++i)
		for (const Device device : { Device::Keyboard, Device::Gamepad })
			if (const Input input = now.actions[i].input(device); input != defaults.actions[i].input(device))
				text += (text.empty() ? "" : ";") + escaped(now.actions[i].name) + "/" + deviceNames[static_cast<int>(device)] + "=" + nameOf(input);
	return text;
}

void ControlMap::load(std::string_view text)
{
	std::vector<Choice> choices;
	bool isUnclear = false;
	while (!text.empty())
	{
		const std::size_t end = std::min(text.find(';'), text.size());
		const std::string_view part = text.substr(0, end);
		text.remove_prefix(std::min(end + 1, text.size()));
		const std::size_t slash = part.find('/'), equals = part.find('=');
		const bool isChoice = slash != std::string_view::npos && equals != std::string_view::npos && slash < equals;
		const Input input = isChoice ? findInput(part.substr(equals + 1)) : noInput;
		if (input == noInput || part.substr(slash + 1, equals - slash - 1) != deviceNames[static_cast<int>(deviceOf(input))])
		{
			isUnclear = true;
			continue;
		}
		choices.push_back({ unescaped(part.substr(0, slash)), input });
		if (const std::string& action = choices.back().action; now.find(action) == -1)
			warn("The button layout has an action that does not exist: \"" + action + "\"");
	}
	if (isUnclear)
		warn(choices.empty() ? "The button layout could not be read. The defaults are used" : "A part of the button layout could not be read");
	choose(choices);
	rememberChoices();
}

}
