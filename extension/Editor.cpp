#include "Editor.hpp"
#include "EditorWindows.hpp"
#include "ObjectData.hpp"

#if EditorBuild

using namespace controlmap;

static bool edit(mv* mV, EDITDATA*& edPtr, bool (*showWindow)(void* parent, Settings& settings))
{
	bool damaged = false;
	Settings settings = readObject(edPtr, damaged);
	if (damaged)
		DarkEdif::MsgBox::Error(_T("Control Map"), _T("The settings of this object are damaged. The window now opens without actions. Click Cancel to keep the object as it is."));
	return showWindow(mV->mvHEditWin, settings) && writeObject(mV, edPtr, settings);
}

bool editActions(mv* mV, EDITDATA*& edPtr) { return edit(mV, edPtr, showActionWindow); }

bool editProperty(mv* mV, EDITDATA*& edPtr, const std::string& title)
{
	if (title == "Inputs")
		return edit(mV, edPtr, showInputWindow);
	if (title == "Actions")
		return editActions(mV, edPtr);
	return false;
}

#endif
