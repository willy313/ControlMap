// The rules of a running game: which action is pressed, and what happens when the player chooses other inputs.
// Nothing here knows the system: whoever uses it passes the keyboard, and what SDL Object reads from the gamepad.
#pragma once
#include "settings.h"
#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <set>

namespace controlmap
{

// The keyboard and mouse. Control Map asks only for inputs that belong to an action. It asks for all others only while the
// player chooses an input, and until the inputs held down at that moment are released. It never keeps what was pressed.
class Keyboard
{
public:
	virtual ~Keyboard() = default;
	virtual bool isActive() = 0;                     // the game window is the active window. If not, no key is read
	virtual bool isDown(Input input) = 0;
	virtual bool isOtherKeyDown() = 0;               // a key that is not in the list of inputs, such as ö
};

enum class Event { Changed, Refused, SwitchedDevice };

// A mistake in the developer's events or settings. The text never names a key that was pressed
struct Warning
{
	int event;                                       // the number of the event with the mistake. 0: none, or not known
	std::string text;
};

class ControlMap;

// What all Control Map objects of a game have in common. It lives as long as the game, so choices survive a new frame
class Shared
{
public:
	// The gamepad, as SDL Object reads it: one bit for each button; and left stick X, Y, right stick X, Y, left and right trigger.
	// What is set during a loop counts in the next one. If nothing was set, all inputs of the gamepad are released.
	void setButtons(std::uint32_t buttons);
	void setAxes(const std::array<int, 6>& axes);

	Device lastDevice = Device::Keyboard;

private:
	friend class ControlMap;
	void startLoop(long number, Keyboard& keyboard);  // each object calls it, the first one in a loop does the work
	bool isDown(Input input, Keyboard& keyboard) const;
	void readGamepad();
	void ignoreHeldInputs(Keyboard& keyboard);

	int objects = 0;
	bool started = false;
	long loop = 0;

	bool hasButtons = false, hasAxes = false;        // set since the last loop
	int loopsWithOne = 0;                            // since one of the two is set, and never the other one
	std::uint32_t buttons = 0;
	std::array<int, 6> axes{};
	std::vector<bool> gamepad = std::vector<bool>(static_cast<std::size_t>(inputCount()));   // held down, for each input
	bool gamepadIsHere = false, gamepadIsNew = false;

	ControlMap* waiting = nullptr;                   // the object that waits for an input
	Input chosenLast = noInput;
	std::set<Input> ignored;                         // held down when the waiting ended. They do nothing until they are released

	using Choices = std::map<std::string, std::array<Input, 2>>;   // of the player, for the actions of an object, for each device
	std::map<std::string, Choices> choices;          // for each object, by name
};

class ControlMap
{
public:
	ControlMap(Settings settings, std::shared_ptr<Shared> shared, std::string objectName);
	~ControlMap();
	ControlMap(const ControlMap&) = delete;

	void update(long loop, Keyboard& keyboard);      // once in every loop, before the events
	std::vector<Event> takeEvents();

	// ---- Help for the developer ----
	std::function<int()> currentEvent = [] { return 0; };   // the number of the event that Fusion runs now
	void warn(std::string text) { warn(std::move(text), currentEvent()); }
	void warn(std::string text, int event);          // the same text is reported once for each event
	std::vector<Warning> takeWarnings();

	// ---- Actions ----
	bool wasPressed(std::string_view action);        // for one loop: with the first of its inputs
	bool isHeld(std::string_view action);
	bool wasReleased(std::string_view action);       // for one loop: with the last of its inputs

	void setButtons(std::uint32_t buttons);          // the gamepad, see Shared
	void setAxes(const std::array<int, 6>& axes);

	// ---- Choosing inputs ----
	void waitFor(std::string_view action, Keyboard& keyboard);
	void cancelWaiting(Keyboard& keyboard);
	bool isWaiting(std::string_view action);         // empty: for any action
	void reset();

	std::string inputOf(std::string_view action, Device device);   // empty: there is none
	std::string buttonLayout() const;                // what the player changed, as text
	void load(std::string_view buttonLayout);        // the defaults, and then what is in the text

	const Settings& settings() const { return now; }   // with the inputs that the player has chosen
	bool uses(Input input) const;

private:
	struct State { bool held = false, pressed = false, released = false; };
	struct Choice { std::string action; Input input; };
	enum class Answer { Chosen, Kept, NoDefault, NotTicked, IsFixed };   // the last three: refused

	int find(std::string_view action);               // warns if there is none
	template <class Do> void forEachInput(const Action& action, Do what) const;
	void rest();                                     // no action responds
	bool windowIsBack(Keyboard& keyboard);
	void readInputs(Keyboard& keyboard);
	void lookForChoice(Keyboard& keyboard);
	void endWaiting(Keyboard& keyboard);
	Answer choose(Action& action, Input input);
	void choose(const std::vector<Choice>& choices);
	void rememberChoices();
	void warnAboutGamepad();

	const Settings defaults;
	Settings now;
	const std::shared_ptr<Shared> shared;
	const std::string objectName;

	std::vector<State> states;                       // for each action
	std::vector<bool> down, muted;                   // for each input: in the last loop; does nothing until it is released
	bool isNew = true, wasActive = true, inputsChanged = false;
	Device deviceSeen;

	int waitingAction = -1;
	int waitingEvent = 0;                            // the number of the event that started the waiting
	std::vector<bool> heldWhileWaiting;              // for each input: pressed before, so it is not the player's answer
	bool otherHeldWhileWaiting = false;

	std::vector<Event> events;
	std::vector<Warning> warnings;
	std::set<std::pair<int, std::string>> warned;
	int buttonsEvent = -1, axesEvent = -1;             // the numbers of the events that set them. -1: this object never got them
};

}
