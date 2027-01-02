// The Fusion side: what the events of a game do with a Control Map object. The game is a stand-in, see DarkEdif.hpp.
#include "../../extension/Common.hpp"
#include "../../extension/Editor.hpp"
#include "../../extension/EditorWindows.hpp"
#include "../../extension/ObjectData.hpp"
#include "../helpers.h"
#include <cstdlib>

EDITDATA* mvReAllocEditData(mv*, EDITDATA* data, std::uint32_t newSize)
{
	const std::uint32_t oldSize = data->eHeader.extSize;
	auto* const moved = static_cast<EDITDATA*>(std::calloc(1, newSize));
	std::memcpy(static_cast<void*>(moved), data, std::min(oldSize, newSize));
	moved->eHeader.extSize = newSize;
	std::free(data);
	return moved;
}

// ---- The platform of the tests ----

static TestKeyboard testKeyboard;
static std::shared_ptr<Shared> application = std::make_shared<Shared>();
static const platform::MenuGuard* lastGuard = nullptr;

namespace platform
{

struct SharedTestKeyboard : Keyboard
{
	bool isActive() override { return testKeyboard.isActive(); }
	bool isDown(Input input) override { return testKeyboard.isDown(input); }
	bool isOtherKeyDown() override { return testKeyboard.isOtherKeyDown(); }
};

long loopNumber(RunHeader* game) { return game->loops; }
std::string nameOf(RunObjectMultiPlatPtr object) { return object->name; }
std::shared_ptr<Shared> shared(RunHeader*) { return application; }
std::unique_ptr<Keyboard> keyboard(RunHeader*) { return std::make_unique<SharedTestKeyboard>(); }
std::unique_ptr<MenuGuard> guardMenu(RunHeader*)
{
	auto guard = std::make_unique<MenuGuard>();
	lastGuard = guard.get();
	return guard;
}

}

// ---- What the user does in the windows of the editor. True: they click OK ----

static std::function<bool(Settings&)> userInInputWindow, userInActionWindow;
bool controlmap::showInputWindow(void*, Settings& settings) { return userInInputWindow(settings); }
bool controlmap::showActionWindow(void*, Settings& settings) { return userInActionWindow(settings); }

struct SavedObject
{
	SavedObject() { data->eHeader.extSize = sizeof(EDITDATA); }
	explicit SavedObject(const Settings& settings) : SavedObject() { CHECK(writeObject(nullptr, data, settings)); }
	~SavedObject() { std::free(data); }
	SavedObject(const SavedObject&) = delete;

	EDITDATA* data = static_cast<EDITDATA*>(std::calloc(1, sizeof(EDITDATA)));
};

// A frame of a game with one Control Map object. An application starts anew with each test
struct Game
{
	explicit Game(const Settings& settings = platformer(), bool isNewApplication = true) : saved(settings), object(header, "Control Map")
	{
		if (isNewApplication)
			application = std::make_shared<Shared>();
		testKeyboard = {};
		map = std::make_unique<Extension>(&object, saved.data, nullptr);
		map->Runtime.whenTriggered = [this](int condition)
		{
			events += condition == condition::OnChanged ? "changed " : condition == condition::OnRefused ? "refused " : condition == condition::OnDevice ? "device " : "? ";
			if (eventSheet)
				eventSheet(condition);
		};
		loop("");
	}
	// One loop of the game with these keys held down
	void loop(const std::string& keys)
	{
		testKeyboard.hold(keys);
		++header.loops;
		CHECK(map->Handle() == REFLAG::NONE);
	}
	std::string line(const char* title) const
	{
		for (const auto& line : map->FusionDebugger.lines)
			if (line.title == title)
				return line.text;
		return "no such line";
	}

	RunHeader header;
	SavedObject saved;
	RunObject object;
	std::unique_ptr<Extension> map;
	std::string events;
	std::function<void(int condition)> eventSheet;
};

TEST("the events of a platform game")
{
	Game game;
	game.loop("space");
	CHECK(game.map->WasPressed("jump") && game.map->IsHeld("jump") && !game.map->WasReleased("jump"));
	game.loop("");
	CHECK(!game.map->WasPressed("jump") && !game.map->IsHeld("jump") && game.map->WasReleased("jump"));
	CHECK_EQUAL(std::string(game.map->InputOf("jump", "keyboard")), "space");
	CHECK_EQUAL(std::string(game.map->InputOf("jump", "Gamepad")), "bottom");
	CHECK_EQUAL(std::string(game.map->LastDevice()), "keyboard");
	CHECK_EQUAL(game.events, "");
}

TEST("the events of a menu for the controls")
{
	Game game;
	std::string file, shown;
	game.eventSheet = [&](int condition)
	{
		if (condition != condition::OnChanged)
			return;
		file = game.map->ButtonLayout();
		shown = game.map->InputOf("jump", game.map->LastDevice());
	};
	game.map->WaitForInput("jump");
	CHECK(game.map->IsWaiting("jump") && game.map->IsWaiting("") && !game.map->IsWaiting("use"));
	game.loop("delete");
	CHECK_EQUAL(game.events, "refused ");
	game.loop("k");
	CHECK_EQUAL(game.events, "refused changed ");
	CHECK_EQUAL(file, "jump/keyboard=k");
	CHECK_EQUAL(shown, "k");
	CHECK(!game.map->IsWaiting(""));

	Game later;
	later.map->LoadButtonLayout(file.c_str());
	later.loop("");
	CHECK_EQUAL(later.events, "");
	CHECK_EQUAL(std::string(later.map->InputOf("jump", "keyboard")), "k");
	later.map->ResetInputs();
	CHECK_EQUAL(later.events, "");                       // actions never trigger at once
	later.loop("");
	CHECK_EQUAL(later.events, "changed ");
	CHECK_EQUAL(std::string(later.map->ButtonLayout()), "");

	later.map->WaitForInput("jump");
	later.map->CancelWaiting();
	CHECK(!later.map->IsWaiting(""));
}

TEST("an event that starts the waiting again does not run without end")
{
	Game game;
	game.eventSheet = [&](int) { game.map->ResetInputs(); };
	game.map->ResetInputs();
	for (int i = 0; i < 3; ++i)
		game.loop("");
	CHECK_EQUAL(game.events, "changed changed changed ");
}

TEST("the gamepad, as SDL Object passes it")
{
	Game game;
	game.map->SetButtons(0);
	game.loop("");
	game.map->SetButtons(1);
	game.map->SetSticks(-32768, 0, 0, 0, 0, 0);
	game.loop("");
	CHECK(game.map->WasPressed("jump") && game.map->IsHeld("left"));
	CHECK_EQUAL(game.events, "device ");
	CHECK_EQUAL(std::string(game.map->LastDevice()), "gamepad");
	game.loop("");
	CHECK(game.map->WasReleased("jump") && game.map->WasReleased("left"));
}

TEST("Alt opens no menu while an action uses it, or while waiting")
{
	Settings settings;
	add(settings, "run", "shift", "none");
	Game game(settings);
	CHECK(!lastGuard->keep);
	game.map->WaitForInput("run");
	game.loop("");
	CHECK(lastGuard->keep);
	game.loop("alt");
	CHECK(lastGuard->keep);
	game.map->ResetInputs();
	game.loop("");
	CHECK(!lastGuard->keep);
}

TEST("choices stay in the next frame, and end with the application")
{
	Game first;
	first.map->WaitForInput("jump");
	first.loop("k");
	first.map.reset();
	Game second(platformer(), false);
	CHECK_EQUAL(std::string(second.map->InputOf("jump", "keyboard")), "k");
	Game restarted;
	CHECK_EQUAL(std::string(restarted.map->InputOf("jump", "keyboard")), "space");
}

// ---- The debugger ----

TEST("the debugger shows problems and actions, and never keys")
{
	Game game;
	CHECK(!game.map->IsHeld("jmup"));
	game.loop("space a q");
	CHECK_EQUAL(game.line("Last problem: "), "There is no action \"jmup\"");
	CHECK_EQUAL(game.map->FusionDebugger.log, "There is no action \"jmup\"\n");
	CHECK_EQUAL(game.line("Held down: "), "left, jump");
	game.loop("");
	game.loop("");
	CHECK_EQUAL(game.line("Held down: "), "none");
	CHECK_EQUAL(game.line("Device: "), "keyboard. This object gets no gamepad state from your events");
	CHECK_EQUAL(game.line("Build: "), "0");
	const int updates = game.map->FusionDebugger.updates;
	game.loop("");
	CHECK_EQUAL(game.map->FusionDebugger.updates, updates);
	game.map->SetButtons(0);
	game.map->WaitForInput("jump");
	game.loop("");
	CHECK_EQUAL(game.line("Held down: "), "waiting for a new input");
	CHECK_EQUAL(game.line("Device: "), "keyboard");
}

TEST("errors go to the output window with the number of the event, unless the option is off")
{
	for (const bool isOn : { true, false })
	{
		Game game;
		game.saved.data->Props.unchecked = !isOn;
		game.map = std::make_unique<Extension>(&game.object, game.saved.data, nullptr);
		DarkEdif::runningEvent = 42;
		CHECK(!game.map->IsHeld("jmp"));
		CHECK_EQUAL(std::string(game.map->InputOf("jump", "Playstation")), "space");
		CHECK_EQUAL(std::string(game.map->InputOf("jump", "GAMEPAD")), "bottom");
		DarkEdif::runningEvent = -1;                     // the messages are sent after the event
		game.loop("");
		CHECK_EQUAL(game.map->FusionDebugger.log, isOn ? "Event 42: There is no action \"jmp\"\nEvent 42: There is no device \"Playstation\". Use keyboard or gamepad\n" : "");
		CHECK_EQUAL(game.line("Last problem: "), "Event 42: There is no device \"Playstation\". Use keyboard or gamepad");
	}
}

TEST("damaged settings are an error")
{
	Game game;
	++game.saved.data->settingsSize;
	game.map = std::make_unique<Extension>(&game.object, game.saved.data, nullptr);
	game.loop("");
	CHECK_EQUAL(game.map->FusionDebugger.log, "The settings of this object are damaged\n");
}

// ---- The editor ----

// What DarkEdif does with an object of an older version, see its DLL_UpdateEditStructure. tests/upgrade/ tests the real one
static EDITDATA* upgraded(const EDITDATA* old)
{
	auto* const made = static_cast<EDITDATA*>(std::calloc(1, sizeof(EDITDATA) + 20));   // one more property
	made->eHeader.extSize = sizeof(EDITDATA) + 20;
	made->eHeader.extVersion = 2;
	CHECK(EDITDATA::MigrateMiddle(nullptr, old, made));
	return static_cast<EDITDATA*>(keepSettings(old, made));
}

TEST("an object of an older version keeps its settings")
{
	SavedObject object(platformer());
	object.data->eHeader.extVersion = 1;
	EDITDATA* data = upgraded(object.data);
	CHECK_EQUAL(data->eHeader.extVersion, 2u);
	bool damaged = true;
	CHECK(readObject(data, damaged) == platformer());
	CHECK(!damaged);
	mv fusion;
	CHECK(writeObject(&fusion, data, Settings()));
	CHECK(readObject(data, damaged) == Settings());
	std::free(data);

	CHECK(keepSettings(object.data, nullptr) == nullptr);   // nothing changed
	SavedObject empty;
	data = upgraded(empty.data);
	CHECK(readObject(data, damaged) == Settings());
	CHECK(!damaged);
	std::free(data);
	++object.data->settingsSize;
	data = upgraded(object.data);
	readObject(data, damaged);
	CHECK(damaged);
	std::free(data);
}

TEST("a new object has no actions, and works")
{
	SavedObject object;
	bool damaged = true;
	CHECK(readObject(object.data, damaged) == Settings());
	CHECK(!damaged);
	RunHeader header;
	RunObject inFrame(header, "Control Map");
	Extension map(&inFrame, object.data, nullptr);
	map.Handle();
	CHECK_EQUAL(std::string(map.InputOf("jump", "keyboard")), "");
}

TEST("the buttons open their windows, and OK saves")
{
	SavedObject object;
	userInActionWindow = [](Settings& settings) { settings = platformer(); return true; };
	userInInputWindow = [](Settings& settings) { settings.allowed[static_cast<std::size_t>(findInput("delete"))] = true; return true; };
	mv fusion;
	CHECK(editProperty(&fusion, object.data, "Actions"));
	CHECK(editProperty(&fusion, object.data, "Inputs"));
	Settings wanted = platformer();
	wanted.allowed[static_cast<std::size_t>(findInput("delete"))] = true;
	bool damaged = true;
	CHECK(readObject(object.data, damaged) == wanted);

	userInActionWindow = [](Settings& settings) { settings.actions.clear(); return false; };   // Cancel
	CHECK(!editActions(&fusion, object.data));
	CHECK(!editProperty(&fusion, object.data, "Something else"));
	CHECK(readObject(object.data, damaged) == wanted);

	userInActionWindow = [](Settings& settings) { settings.actions.resize(1); return true; };   // shorter than before
	CHECK(editActions(&fusion, object.data));
	CHECK_EQUAL(readObject(object.data, damaged).actions.size(), 1u);
}

TEST("damaged settings open as a new object")
{
	SavedObject object(platformer());
	bool damaged = false;
	object.data->settingsSize += 1;                      // more than there is
	CHECK(readObject(object.data, damaged) == Settings());
	CHECK(damaged);
	object.data->settingsSize -= 1;
	object.data->settingsStart += 1;
	object.data->settingsSize -= 1;                      // does not start with "ControlMap 1"
	CHECK(readObject(object.data, damaged) == Settings());
	CHECK(damaged);
}
