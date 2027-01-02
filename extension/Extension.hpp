// A Control Map object in a running game. It passes events to the rules in core/.
#pragma once
#include "DarkEdif.hpp"
#include "MenuIds.hpp"
#include "Platform.hpp"

class Extension final
{
public:
	// ---- What DarkEdif needs (do not reorder) ----
	RunHeader* rhPtr;
	RunObjectMultiPlatPtr rdPtr;
	Edif::Runtime Runtime;

	static const int MinimumBuild = 254;
	static const int Version = 2;   // one more when the list of properties in menus.py changes, see ObjectData.hpp

	static constexpr OEFLAGS OEFLAGS = OEFLAGS::NEVER_KILL | OEFLAGS::NEVER_SLEEP;
	static constexpr OEPREFS OEPREFS = OEPREFS::NONE;

	Extension(RunObject* const rdPtr, const EDITDATA* const edPtr, const CreateObjectInfo* const cobPtr);
	~Extension();

	DarkEdif::FusionDebugger FusionDebugger;

	// ---- Actions ----
	void WaitForInput(const TCHAR* action);
	void CancelWaiting();
	void ResetInputs();
	void LoadButtonLayout(const TCHAR* text);
	void SetButtons(int buttons);
	void SetSticks(int leftX, int leftY, int rightX, int rightY, int leftTrigger, int rightTrigger);

	// ---- Conditions ----
	bool WasPressed(const TCHAR* action);
	bool IsHeld(const TCHAR* action);
	bool WasReleased(const TCHAR* action);
	bool OnChanged();
	bool OnRefused();
	bool IsWaiting(const TCHAR* action);
	bool OnDevice();

	// ---- Expressions ----
	const TCHAR* InputOf(const TCHAR* action, const TCHAR* device);
	const TCHAR* ButtonLayout();
	const TCHAR* LastDevice();

	// ---- What Fusion calls ----
	REFLAG Handle();                             // once per loop, before the events
	void UnlinkedAction(int ID);
	long UnlinkedCondition(int ID);
	long UnlinkedExpression(int ID);

private:
	bool damaged = false;                        // the settings of the object could not be read
	std::shared_ptr<controlmap::Shared> shared;
	std::unique_ptr<controlmap::Keyboard> keyboard;
	std::unique_ptr<platform::MenuGuard> menuGuard;
	controlmap::ControlMap map;
	int gamepadLoops = 0;                        // since an event has passed the state of the gamepad

	const TCHAR* toFusion(const std::string& text);

	// ---- Debugger.cpp ----
	int currentEvent();                          // the number of the event that Fusion runs now. 0: none
	bool sendsErrors = false;                    // the option "Send errors to output window"
	bool listedInDebugger = false;
	std::string shownInDebugger[4];
	void updateDebugger();
};
