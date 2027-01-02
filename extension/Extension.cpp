#include "Common.hpp"
#include "ObjectData.hpp"

using namespace controlmap;

Extension::Extension(RunObject* const object, const EDITDATA* const edPtr, const CreateObjectInfo* const)
	: rhPtr(object->get_rHo()->get_AdRunHeader()), rdPtr(object), Runtime(this), FusionDebugger(this),
	  shared(platform::shared(rhPtr)), keyboard(platform::keyboard(rhPtr)), menuGuard(platform::guardMenu(rhPtr)),
	  map(readObject(edPtr, damaged), shared, platform::nameOf(rdPtr))
{
#if EditorBuild
	sendsErrors = edPtr->Props.IsPropChecked("Send errors to output window");
#endif
	map.currentEvent = [this] { return currentEvent(); };
	if (damaged)
		map.warn("The settings of this object are damaged", 0);

	// Written by menus.py
	LinkAction(0, WaitForInput);
	LinkAction(1, CancelWaiting);
	LinkAction(2, ResetInputs);
	LinkAction(3, LoadButtonLayout);
	LinkAction(4, SetButtons);
	LinkAction(5, SetSticks);
	LinkCondition(0, WasPressed);
	LinkCondition(1, IsHeld);
	LinkCondition(2, WasReleased);
	LinkCondition(3, OnChanged);
	LinkCondition(4, OnRefused);
	LinkCondition(5, IsWaiting);
	LinkCondition(6, OnDevice);
	LinkExpression(0, InputOf);
	LinkExpression(1, ButtonLayout);
	LinkExpression(2, LastDevice);
	// End of the links
}

// The SDK's build tool looks for the links between the constructor and this line, so it must stay here
Extension::~Extension() = default;

// ---- Every loop ----

REFLAG Extension::Handle()
{
	map.update(platform::loopNumber(rhPtr), *keyboard);
	menuGuard->keep = map.isWaiting("") || map.uses(findInput("alt"));

	// Each event runs the user's actions at once. What these actions raise waits until the next loop
	for (const Event event : map.takeEvents())
		Runtime.GenerateEvent(event == Event::Changed ? condition::OnChanged : event == Event::Refused ? condition::OnRefused : condition::OnDevice);
	updateDebugger();
	return REFLAG::NONE;
}

// ---- Actions ----

void Extension::WaitForInput(const TCHAR* action) { map.waitFor(DarkEdif::TStringToUTF8(action), *keyboard); }
void Extension::CancelWaiting() { map.cancelWaiting(*keyboard); }
void Extension::ResetInputs() { map.reset(); }
void Extension::LoadButtonLayout(const TCHAR* text) { map.load(DarkEdif::TStringToUTF8(text)); }

void Extension::SetButtons(int buttons)
{
	map.setButtons(static_cast<std::uint32_t>(buttons));
	gamepadLoops = 0;
}

void Extension::SetSticks(int leftX, int leftY, int rightX, int rightY, int leftTrigger, int rightTrigger)
{
	map.setAxes({ leftX, leftY, rightX, rightY, leftTrigger, rightTrigger });
	gamepadLoops = 0;
}

// ---- Conditions ----

bool Extension::WasPressed(const TCHAR* action) { return map.wasPressed(DarkEdif::TStringToUTF8(action)); }
bool Extension::IsHeld(const TCHAR* action) { return map.isHeld(DarkEdif::TStringToUTF8(action)); }
bool Extension::WasReleased(const TCHAR* action) { return map.wasReleased(DarkEdif::TStringToUTF8(action)); }
bool Extension::IsWaiting(const TCHAR* action) { return map.isWaiting(DarkEdif::TStringToUTF8(action)); }

// Handle() triggers these
bool Extension::OnChanged() { return true; }
bool Extension::OnRefused() { return true; }
bool Extension::OnDevice() { return true; }

// ---- Expressions ----

const TCHAR* Extension::toFusion(const std::string& text) { return Runtime.CopyString(DarkEdif::UTF8ToTString(text).c_str()); }

const TCHAR* Extension::InputOf(const TCHAR* action, const TCHAR* device)
{
	const std::string name = DarkEdif::TStringToUTF8(device);
	const bool isGamepad = sameName(name, deviceNames[static_cast<int>(Device::Gamepad)]);
	if (!isGamepad && !sameName(name, deviceNames[static_cast<int>(Device::Keyboard)]))
		map.warn("There is no device \"" + name + "\". Use keyboard or gamepad");
	return toFusion(map.inputOf(DarkEdif::TStringToUTF8(action), isGamepad ? Device::Gamepad : Device::Keyboard));
}

const TCHAR* Extension::ButtonLayout() { return toFusion(map.buttonLayout()); }
const TCHAR* Extension::LastDevice() { return toFusion(deviceNames[static_cast<int>(shared->lastDevice)]); }

// ---- Events made with another version of the extension ----

void Extension::UnlinkedAction(int ID)
{
	DarkEdif::MsgBox::Error(_T("Control Map"), _T("This version of Control Map has no action %d. Please install the newest version."), ID);
}

long Extension::UnlinkedCondition(int ID)
{
	DarkEdif::MsgBox::Error(_T("Control Map"), _T("This version of Control Map has no condition %d. Please install the newest version."), ID);
	return 0;
}

long Extension::UnlinkedExpression(int ID)
{
	DarkEdif::MsgBox::Error(_T("Control Map"), _T("This version of Control Map has no expression %d. Please install the newest version."), ID);
	const bool isText = static_cast<std::size_t>(ID) < Edif::SDK->ExpressionInfos.size()
		&& Edif::SDK->ExpressionInfos[ID]->Flags.ef == ExpReturnType::String;
	return isText ? (long)Runtime.CopyString(_T("")) : 0;
}
