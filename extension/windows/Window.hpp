// What the windows of the editor have in common: making controls, tables and lists with ticks, and passing on messages.
// They know nothing of Fusion, so tools/windows.cpp can open them without it.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "core/inputs.h"
#include <windows.h>
#include <commctrl.h>
#include <functional>
#include <string>
#include <vector>

namespace controlmap
{

std::wstring wide(std::string_view text);
std::string utf8(std::wstring_view text);

// A place in the window, in dialog units: a quarter of a letter's width, and an eighth of its height
struct Place { int x, y, width, height; };

constexpr int buttonHeight = 14;

class Window
{
public:
	Window() = default;
	Window(const Window&) = delete;
	virtual ~Window() = default;

	// Waits until the user closes the window. True after OK
	bool open(HWND parent, const std::string& title, int width, int height);

protected:
	virtual void makeControls() = 0;
	virtual void onCommand(int id) = 0;                         // a button
	virtual LRESULT onNotify(NMHDR&) { return 0; }              // from a table or list

	HWND make(int id, const wchar_t* type, const std::string& text, DWORD style, Place place);
	void makeButton(int id, const std::string& text, Place place);
	void makeOkAndCancel(int right, int y);
	HWND control(int id) const { return GetDlgItem(window, id); }
	HWND handle() const { return window; }
	void close(int result) { EndDialog(window, result); }
	void focus(int id) const { SetFocus(control(id)); }

	// ---- The line at the bottom: help, or a problem with a warning sign ----
	void makeLine(Place place);
	void showLine(const std::string& text, bool isProblem);     // a long text gets two lines

	// ---- Tables ----
	struct TableColumn { const char* title; int width; };            // dialog units
	HWND makeTable(int id, DWORD style, Place place, const std::vector<TableColumn>& columns);
	static void setCell(HWND table, int row, int column, const std::string& text);   // a new row starts with column 0
	static int selectedRow(HWND table) { return ListView_GetNextItem(table, -1, LVNI_SELECTED); }
	static void selectRow(HWND table, int row);
	static void setRowHeight(HWND table, int pixels);
	static void fillWidth(HWND table);                          // the last column gets the rest of the table

	// ---- Lists of inputs with a tick for each ----
	void makeTickList(int id, Place place, const std::vector<Input>& inputs, const std::function<bool(Input)>& isTicked);
	void setTick(int id, int row, bool ticked);
	bool isTicked(int id, int row) const { return ListView_GetCheckState(control(id), row) != 0; }
	// True if the user has set or removed a tick. Clicks on the name count too
	bool onTickList(int id, const NMHDR& message);

	bool filling = false;                                       // the window writes in its controls, not the user

private:
	static INT_PTR CALLBACK receive(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
	bool onMessage(UINT message, WPARAM wParam, LPARAM lParam);

	HWND window = nullptr;
	std::string windowTitle;
	RECT line{};
};

// Another window asks for one input, or for several. They start with `chosen`, and return true after OK
bool askForInput(HWND parent, const std::string& title, const std::vector<Input>& inputs, Input& chosen);
bool askForInputs(HWND parent, const std::string& title, const std::vector<Input>& inputs, std::vector<Input>& chosen);

}
