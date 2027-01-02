#!/usr/bin/env python3
"""The actions, conditions and expressions of Control Map (docs/spec.md).

This is the one place where they are listed. Run it after a change:

    python3 extension/menus.py            writes DarkExt.json, MenuIds.hpp and the links in Extension.cpp
    python3 extension/menus.py --check    only checks that these files are up to date
    python3 extension/menus.py --release  freezes the numbers, when a version is published

The events in a Fusion project refer to actions, conditions and expressions by number. released_ids.json therefore
keeps the numbers of a published version, and new entries get the next ones, wherever they stand in the menu.
"""
import json
import re
import sys
from pathlib import Path

HERE = Path(__file__).parent
RELEASED = HERE / "released_ids.json"

# Fusion has shown very long texts as blank
LONGEST_PROMPT = 70
LONGEST_EVENT_TEXT = 90

SEPARATOR = "---"


def entry(function, label, title, *parameters, **more):
	return {"function": function, "label": label, "title": title, "parameters": parameters, **more}


def text(prompt): return ["Text", prompt]
def integer(prompt): return ["Integer", prompt]


ACTION = text("Action name, for example jump")

ACTIONS = [
	entry("WaitForInput", "Wait for a new input", "Wait for a new input for %0", ACTION),
	entry("CancelWaiting", "Cancel waiting", "Cancel waiting for a new input"),
	SEPARATOR,
	entry("ResetInputs", "Reset to defaults", "Reset inputs to defaults"),
	entry("LoadButtonLayout", "Load button layout", "Load button layout from %0", text("Text that you saved from ButtonLayout$(")),
	SEPARATOR,
	entry("SetButtons", "Set gamepad buttons", "Set gamepad buttons to %0",
		integer("All button states, from Gamepad_GetAllButtons in SDL Object")),
	entry("SetSticks", "Set gamepad sticks and triggers", "Set sticks to (%0, %1) and (%2, %3), triggers to %4 and %5",
		integer("Left stick X (gamepad axis 0 in SDL Object)"), integer("Left stick Y (gamepad axis 1)"),
		integer("Right stick X (gamepad axis 2)"), integer("Right stick Y (gamepad axis 3)"),
		integer("Left trigger (gamepad axis 4)"), integer("Right trigger (gamepad axis 5)")),
]

# With event=True the extension triggers the condition itself
CONDITIONS = [
	entry("WasPressed", "Action was pressed", "%o : %0 was pressed", ACTION),
	entry("IsHeld", "Action is held down", "%o : %0 is held down", ACTION),
	entry("WasReleased", "Action was released", "%o : %0 was released", ACTION),
	SEPARATOR,
	entry("OnChanged", "Input was changed", "%o : Input was changed", event=True),
	entry("OnRefused", "Input was refused", "%o : Input was refused", event=True),
	entry("IsWaiting", "Is waiting for an input", "%o : Is waiting for an input for %0", text("Action name (empty = any action)")),
	SEPARATOR,
	entry("OnDevice", "Player switched device", "%o : Player switched device", event=True),
]

EXPRESSIONS = [
	entry("InputOf", "Get input of an action", "Input$(", ACTION, text("Device: keyboard or gamepad"), returns="Text"),
	entry("ButtonLayout", "Get button layout as text", "ButtonLayout$(", returns="Text"),
	SEPARATOR,
	entry("LastDevice", "Get last used device", "LastDevice$(", returns="Text"),
]

# When this list changes, Extension::Version must be one more, see ObjectData.hpp. Each button opens a window (Editor.cpp).
PROPERTIES = [
	{
		"Title": "Inputs",
		"Type": "Edit button",
		"Info": "Opens the window where you tick the inputs that the player can choose",
		"DefaultState": "Edit inputs",
	},
	{
		"Title": "Actions",
		"Type": "Edit button",
		"Info": "Opens the window with the actions and their default inputs. For other controls, such as driving, add another Control Map object",
		"DefaultState": "Edit actions",
	},
	{
		"Title": "Send errors to output window",
		"Type": "Checkbox",
		"Info": "Shows mistakes in your events, such as a wrong action name, in the output window of Fusion's debugger",
		"DefaultState": True,
	},
]


def numbered(kind, menu):
	"""The entries in the order of their numbers"""
	entries = {item["function"]: item for item in menu if item != SEPARATOR}
	released = json.loads(RELEASED.read_text())[kind] if RELEASED.exists() else []
	missing = [function for function in released if function not in entries]
	if missing:
		sys.exit(f"{kind}: {', '.join(missing)} was published and must stay")
	return [entries[function] for function in released + [f for f in entries if f not in released]]


NUMBERED = {kind: numbered(kind, menu)
	for kind, menu in (("Actions", ACTIONS), ("Conditions", CONDITIONS), ("Expressions", EXPRESSIONS))}


def check_texts():
	for kind, entries in NUMBERED.items():
		for item in entries:
			if len(item["title"]) >= LONGEST_EVENT_TEXT:
				sys.exit(f"This event text is too long: {item['title']}")
			if kind != "Expressions" and [int(n) for n in re.findall(r"%(\d)", item["title"])] != list(range(len(item["parameters"]))):
				sys.exit(f"This event text must have each parameter once, in order: {item['title']}")
			for _, prompt in item["parameters"]:
				if len(prompt) >= LONGEST_PROMPT:
					sys.exit(f"This prompt is too long: {prompt}")


def check_functions():
	"""The functions in Extension.hpp must take and return what the menus say: the SDK passes the values without a check"""
	types = {"Text": "const TCHAR*", "Integer": "int"}
	header = (HERE / "Extension.hpp").read_text()
	for kind, entries in NUMBERED.items():
		for item in entries:
			result = {"Actions": "void", "Conditions": "bool"}.get(kind) or types[item["returns"]]
			parameters = ", ".join(re.escape(types[type]) + r" \w+" for type, _ in item["parameters"])
			if not re.search(rf"\t{re.escape(result)} {item['function']}\({parameters}\);", header):
				sys.exit(f"Extension.hpp does not declare {item['function']} as the menus describe it")


def dark_ext():
	"""The description of the extension that the DarkEdif SDK reads"""
	def fusion_menu(kind, menu):
		return [item if item == SEPARATOR else [NUMBERED[kind].index(item), item["label"]] for item in menu]

	def description(item):
		result = {"Title": item["title"]}
		if "returns" in item:
			result["Returns"] = item["returns"]
		if item["parameters"]:
			result["Parameters"] = list(item["parameters"])
		return result

	language = {
		"About": {
			"Name": "Control Map",
			"Author": "Control Map",
			"Comment": "Remembers which input belongs to which action, and lets the player change it",
			"Copyright": "See https://github.com/willy313/ControlMap",
			"Help": "",
			"URL": "https://github.com/willy313/ControlMap",
		},
		"ActionMenu": fusion_menu("Actions", ACTIONS),
		"ConditionMenu": fusion_menu("Conditions", CONDITIONS),
		"ExpressionMenu": fusion_menu("Expressions", EXPRESSIONS),
		"Actions": [description(item) for item in NUMBERED["Actions"]],
		"Conditions": [{**description(item), "Triggered": item.get("event", False)} for item in NUMBERED["Conditions"]],
		"Expressions": [description(item) for item in NUMBERED["Expressions"]],
		"Properties": PROPERTIES,
	}
	return json.dumps({"Identifier": "CMAP", "Dependencies": [""], "UK English": language}, indent="\t") + "\n"


def menu_ids():
	events = [f"constexpr int {item['function']} = {number};"
		for number, item in enumerate(NUMBERED["Conditions"]) if item.get("event")]
	return "\n".join([
		"// Written by menus.py. The numbers of the conditions that the extension triggers itself.",
		"#pragma once", "", "namespace condition", "{", *events, "}", ""])


def linked_source():
	"""Extension.cpp with a link from every number to its function. The SDK's build tool looks for them in that file."""
	links = [f"\tLink{kind[:-1]}({number}, {item['function']});"
		for kind, entries in NUMBERED.items() for number, item in enumerate(entries)]
	source = (HERE / "Extension.cpp").read_text()
	start, end = "\t// Written by menus.py\n", "\t// End of the links\n"
	return re.sub(re.escape(start) + ".*?" + re.escape(end), lambda _: start + "\n".join(links) + "\n" + end, source, flags=re.S)


def main():
	check_texts()
	check_functions()
	files = {"DarkExt.json": dark_ext(), "MenuIds.hpp": menu_ids(), "Extension.cpp": linked_source()}
	if "--release" in sys.argv:
		files["released_ids.json"] = json.dumps(
			{kind: [item["function"] for item in entries] for kind, entries in NUMBERED.items()}, indent="\t") + "\n"
	for name, content in files.items():
		path = HERE / name
		if "--check" not in sys.argv:
			path.write_text(content)
		elif not path.exists() or path.read_text() != content:
			sys.exit(f"{name} is not up to date: run python3 extension/menus.py")
	print(", ".join(f"{len(entries)} {kind.lower()}" for kind, entries in NUMBERED.items()))


if __name__ == "__main__":
	main()
