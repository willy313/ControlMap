#include "settings.h"
#include <algorithm>

namespace controlmap
{

bool Action::hasFixed(Input input) const { return std::find(fixed.begin(), fixed.end(), input) != fixed.end(); }

Settings::Settings()
{
	for (Input input = 0; input < inputCount(); ++input)
		allowed.push_back(infoOf(input).allowed);
}

int Settings::find(std::string_view name) const
{
	const auto found = std::find_if(actions.begin(), actions.end(), [&](const Action& action) { return sameName(action.name, name); });
	return found == actions.end() ? -1 : static_cast<int>(found - actions.begin());
}

bool operator==(const Settings& a, const Settings& b) { return save(a) == save(b); }

// ---- Checks ----

static std::string quoted(Input input) { return "\"" + std::string(nameOf(input)) + "\""; }

std::optional<Problem> firstProblem(const Settings& settings)
{
	struct Use { int action = -1; };
	std::vector<Use> uses(static_cast<std::size_t>(inputCount()));

	for (int i = 0; i < static_cast<int>(settings.actions.size()); ++i)
	{
		const Action& action = settings.actions[static_cast<std::size_t>(i)];
		if (action.name.empty())
			return Problem{ i, Column::Name, "Type a name for this action." };
		if (settings.find(action.name) != i)
			return Problem{ i, Column::Name, "Two actions have the name " + action.name + ". Give one of them another name." };

		std::vector<std::pair<Input, Column>> inputs{ { action.keyboard, Column::Keyboard }, { action.gamepad, Column::Gamepad } };
		for (const Input input : action.fixed)
			inputs.push_back({ input, Column::Fixed });
		for (const auto& [input, column] : inputs)
		{
			if (input == noInput)
				continue;
			if (column != Column::Fixed && !settings.allowed[static_cast<std::size_t>(input)])
				return Problem{ i, column, quoted(input) + " is the default for " + action.name + ". Tick it, or choose another default first." };
			Use& use = uses[static_cast<std::size_t>(input)];
			if (use.action == i)
				return Problem{ i, column, action.name + " has " + quoted(input) + " twice. Remove one of them." };
			if (use.action != -1)
				return Problem{ i, column, settings.actions[static_cast<std::size_t>(use.action)].name + " and " + action.name + " both have " + quoted(input)
					+ ". Choose another input for one of them." };
			use.action = i;
		}
	}
	return {};
}

std::string freeName(const Settings& settings)
{
	for (int number = 1;; ++number)
		if (const std::string name = "action" + std::to_string(number); settings.find(name) == -1)
			return name;
}

// ---- Saving: a line for each fact, so that an older version can skip what it does not know ----

constexpr std::string_view firstLine = "ControlMap 1";

std::string save(const Settings& settings)
{
	std::string saved(firstLine);
	const auto add = [&](const char* what, std::string_view value) { saved.append("\n").append(what).append(" ").append(value); };
	for (Input input = 0; input < inputCount(); ++input)
		if (settings.allowed[static_cast<std::size_t>(input)] != infoOf(input).allowed)
			add(infoOf(input).allowed ? "untick" : "tick", nameOf(input));
	for (const Action& action : settings.actions)
	{
		std::string name = action.name;
		std::replace_if(name.begin(), name.end(), [](char c) { return static_cast<unsigned char>(c) < ' '; }, ' ');
		add("action", name);
		if (action.keyboard != noInput)
			add("keyboard", nameOf(action.keyboard));
		if (action.gamepad != noInput)
			add("gamepad", nameOf(action.gamepad));
		for (const Input input : action.fixed)
			add("fixed", nameOf(input));
	}
	return saved;
}

std::optional<Settings> read(std::string_view saved)
{
	const auto nextLine = [&]
	{
		const std::size_t end = std::min(saved.find('\n'), saved.size());
		const std::string_view line = saved.substr(0, end);
		saved.remove_prefix(std::min(end + 1, saved.size()));
		return line;
	};
	if (nextLine() != firstLine)
		return {};

	Settings settings;
	while (!saved.empty())
	{
		const std::string_view line = nextLine();
		const std::size_t space = std::min(line.find(' '), line.size());
		const std::string_view what = line.substr(0, space), value = line.substr(std::min(space + 1, line.size()));
		if (what == "action")
		{
			settings.actions.emplace_back().name = value;
			continue;
		}
		const Input input = findInput(value);
		if (input == noInput)
			continue;
		if (what == "tick" || what == "untick")
			settings.allowed[static_cast<std::size_t>(input)] = what == "tick" && input != escapeInput();
		else if (settings.actions.empty())
			continue;
		else if (Action& action = settings.actions.back(); what == "fixed" && !action.hasFixed(input))
			action.fixed.push_back(input);
		else if (what == deviceNames[static_cast<int>(deviceOf(input))])
			action.input(deviceOf(input)) = input;
	}
	return settings;
}

}
