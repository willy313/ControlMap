// The Inputs window: which inputs the player can choose.
#ifdef _WIN32
#include "../EditorWindows.hpp"
#include "Window.hpp"

namespace controlmap
{

namespace
{

constexpr int windowWidth = 360, windowHeight = 344, listHeight = 238;
enum { KeyboardList = 100, KeyboardAll, KeyboardNone, GamepadList, GamepadAll, GamepadNone, RestoreDefaults };

class InputWindow : public Window
{
public:
	explicit InputWindow(Settings& settings) : settings(settings) {}

private:
	void makeControls() override
	{
		for (Input input = 0; input < inputCount(); ++input)
			if (input != escapeInput())
				inputs[static_cast<int>(deviceOf(input))].push_back(input);
		makeGroup("Keyboard and mouse", KeyboardList, 8);
		makeGroup("Gamepad", GamepadList, 184);
		makeButton(RestoreDefaults, "Restore &defaults", { 8, 296, 76, buttonHeight });
		makeLine({ 8, 319, 236, 20 });
		makeOkAndCancel(352, 322);
		showProblem();
		focus(KeyboardList);
	}

	void makeGroup(const char* title, int list, int x)
	{
		make(0, L"BUTTON", title, BS_GROUPBOX, { x, 4, 168, 286 });
		makeTickList(list, { x + 8, 18, 152, listHeight }, inputsOf(list), [this](Input input) { return settings.allowed[static_cast<std::size_t>(input)]; });
		makeButton(list + 1, "Select all", { x + 8, 266, 50, buttonHeight });
		makeButton(list + 2, "Select none", { x + 62, 266, 56, buttonHeight });
	}

	const std::vector<Input>& inputsOf(int list) const { return inputs[list == KeyboardList ? 0 : 1]; }

	void tick(int list, const std::function<bool(Input)>& wanted)
	{
		for (std::size_t i = 0; i < inputsOf(list).size(); ++i)
			setTick(list, static_cast<int>(i), wanted(inputsOf(list)[i]));
	}

	void readTicks()
	{
		for (const int list : { KeyboardList, GamepadList })
			for (std::size_t i = 0; i < inputsOf(list).size(); ++i)
				settings.allowed[static_cast<std::size_t>(inputsOf(list)[i])] = isTicked(list, static_cast<int>(i));
	}

	// True: there is one
	bool showProblem()
	{
		readTicks();
		const auto problem = firstProblem(settings);
		showLine(problem ? problem->text : "The player can choose the ticked inputs.", problem.has_value());
		return problem.has_value();
	}

	void onCommand(int id) override
	{
		switch (id)
		{
		case KeyboardAll: case GamepadAll:
			tick(id - 1, [](Input) { return true; });
			break;
		case KeyboardNone: case GamepadNone:
			tick(id - 2, [](Input) { return false; });
			break;
		case RestoreDefaults:
			for (const int list : { KeyboardList, GamepadList })
				tick(list, [](Input input) { return infoOf(input).allowed; });
			break;
		case IDOK:
			if (showProblem())
				MessageBeep(MB_ICONWARNING);
			else
				close(IDOK);
			return;
		case IDCANCEL:
			close(IDCANCEL);
			return;
		default:
			return;
		}
		showProblem();
	}

	LRESULT onNotify(NMHDR& message) override
	{
		const int list = static_cast<int>(message.idFrom);
		if ((list == KeyboardList || list == GamepadList) && onTickList(list, message))
			showProblem();
		return 0;
	}

	Settings& settings;
	std::vector<Input> inputs[2];                     // in the lists, for each device
};

}

bool showInputWindow(void* parent, Settings& settings)
{
	Settings changed = settings;
	if (!InputWindow(changed).open(static_cast<HWND>(parent), "Control Map: Inputs", windowWidth, windowHeight) || changed == settings)
		return false;
	settings = std::move(changed);
	return true;
}

}
#endif
