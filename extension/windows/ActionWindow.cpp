// The Actions window: a table with the actions and their inputs.
#ifdef _WIN32
#include "../EditorWindows.hpp"
#include "Window.hpp"
#include <algorithm>

namespace controlmap
{

namespace
{

constexpr int windowWidth = 484, windowHeight = 244;
constexpr int columnCount = 4;                        // in the order of the enum Column
enum { Table = 100, AddButton, RenameButton, RemoveButton, OpenCell };

class ActionWindow : public Window
{
public:
	explicit ActionWindow(Settings& settings) : settings(settings) {}

private:
	// ---- Controls ----

	void makeControls() override
	{
		const HWND table = makeTable(Table, LVS_EDITLABELS | LVS_NOSORTHEADER, { 8, 8, 468, 180 },
			{ { "Action", 90 }, { "Keyboard and mouse", 112 }, { "Gamepad", 102 }, { "Fixed inputs", 150 } });
		makeButton(AddButton, "&Add", { 8, 194, 44, buttonHeight });
		makeButton(RenameButton, "Re&name", { 56, 194, 44, buttonHeight });
		makeButton(RemoveButton, "&Remove", { 104, 194, 44, buttonHeight });
		makeLine({ 8, 219, 356, 20 });
		makeOkAndCancel(476, 222);
		setRowHeight(table, GetSystemMetrics(SM_CYSMICON) * 5 / 4);
		SetWindowSubclass(table, receiveInput, 0, reinterpret_cast<DWORD_PTR>(this));

		for (int i = 0; i < count(); ++i)
			showAction(i);
		if (count() > 0)
			selectRow(table, 0);
		showState();
		focus(Table);
	}

	int count() const { return static_cast<int>(settings.actions.size()); }
	Action* selected()
	{
		const int row = selectedRow(control(Table));
		return row >= 0 && row < count() ? &settings.actions[static_cast<std::size_t>(row)] : nullptr;
	}

	static std::string textOf(const Action& action, Column column)
	{
		switch (column)
		{
		case Column::Name: return action.name;
		case Column::Keyboard: return nameOf(action.keyboard);
		case Column::Gamepad: return nameOf(action.gamepad);
		default:
			std::string names;
			for (const Input input : action.fixed)
				names += (names.empty() ? "" : ", ") + std::string(nameOf(input));
			return names.empty() ? nameOf(noInput) : names;
		}
	}

	void showAction(int row)
	{
		for (int i = 0; i < columnCount; ++i)
			setCell(control(Table), row, i, textOf(settings.actions[static_cast<std::size_t>(row)], static_cast<Column>(i)));
	}

	// The line at the bottom and the buttons
	void showState()
	{
		const Action* const action = selected();
		EnableWindow(control(RenameButton), action != nullptr);
		EnableWindow(control(RemoveButton), action != nullptr);
		fillWidth(control(Table));
		RedrawWindow(control(Table), nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW);     // now: the table waits while a mouse button is down
		if (const auto problem = firstProblem(settings))
			return showLine(problem->text, true);
		if (!action)
			return showLine(count() == 0 ? "Click Add, then type what the player can do, for example jump." : "Click an input to change it.", false);
		switch (column)
		{
		case Column::Name:
			return showLine("Events use this name. Click an input to change it.", false);
		case Column::Fixed:
			return showLine("Fixed inputs always work. The player can't change them.", false);
		default:
			const Device device = column == Column::Keyboard ? Device::Keyboard : Device::Gamepad;
			showLine(action->input(device) == noInput ? "The player can't choose an input here. Click to choose a default."
				: "The default for " + action->name + ". The player can change it.", false);
		}
	}

	// ---- Changes ----

	void onCommand(int id) override
	{
		const HWND table = control(Table);
		if (ListView_GetEditControl(table) && (id == IDOK || id == IDCANCEL))
		{
			// Enter and Escape end the renaming, and not the window
			if (id == IDCANCEL)
				ListView_CancelEditLabel(table);
			else
				SetFocus(table);
			return;
		}
		switch (id)
		{
		case AddButton:
			settings.actions.emplace_back().name = freeName(settings);
			showAction(count() - 1);
			selectRow(table, count() - 1);
			rename();
			break;
		case RenameButton:
			rename();
			break;
		case RemoveButton:
			remove();
			break;
		case OpenCell:
			change();
			break;
		case IDOK:
			if (const auto problem = firstProblem(settings))
			{
				MessageBeep(MB_ICONWARNING);
				column = problem->column;
				selectRow(table, problem->action);
				showState();
				SetFocus(table);
			}
			else
				close(IDOK);
			break;
		case IDCANCEL:
			close(IDCANCEL);
			break;
		}
	}

	void rename()
	{
		column = Column::Name;
		showState();
		focus(Table);
		if (const int row = selectedRow(control(Table)); row >= 0)
			ListView_EditLabel(control(Table), row);
	}

	void remove()
	{
		const HWND table = control(Table);
		const int row = selectedRow(table);
		if (row < 0)
			return;
		settings.actions.erase(settings.actions.begin() + row);
		ListView_DeleteItem(table, row);
		if (count() > 0)
			selectRow(table, std::min(row, count() - 1));
		showState();
		SetFocus(table);
	}

	// The small window for the selected input
	void change()
	{
		Action* const action = selected();
		if (!action)
			return;
		if (column == Column::Name)
			return rename();
		showState();

		std::vector<Input> inputs;
		bool changed;
		if (column == Column::Fixed)
		{
			for (Input input = 0; input < inputCount(); ++input)
				inputs.push_back(input);
			changed = askForInputs(handle(), action->name + ": fixed inputs", inputs, action->fixed);
		}
		else
		{
			const Device device = column == Column::Keyboard ? Device::Keyboard : Device::Gamepad;
			inputs.push_back(noInput);
			for (Input input = 0; input < inputCount(); ++input)
				if (deviceOf(input) == device && settings.allowed[static_cast<std::size_t>(input)])
					inputs.push_back(input);
			changed = askForInput(handle(), action->name + (device == Device::Keyboard ? ": keyboard and mouse" : ": gamepad"), inputs, action->input(device));
		}
		if (changed)
			showAction(selectedRow(control(Table)));
		showState();
	}

	// ---- The table ----

	LRESULT onNotify(NMHDR& message) override
	{
		if (message.idFrom != Table)
			return 0;
		switch (message.code)
		{
		case NM_CLICK:
			if (reinterpret_cast<const NMITEMACTIVATE&>(message).iItem >= 0 && column != Column::Name)
				PostMessageW(handle(), WM_COMMAND, MAKEWPARAM(OpenCell, BN_CLICKED), 0);      // after the table is done with the click
			break;
		case NM_DBLCLK:
			if (column == Column::Name)
				rename();
			break;
		case LVN_ITEMCHANGED:
			if (reinterpret_cast<const NMLISTVIEW&>(message).uNewState & LVIS_SELECTED)
				showState();
			break;
		case LVN_BEGINLABELEDITW:
			column = Column::Name;
			SendMessageW(ListView_GetEditControl(control(Table)), EM_LIMITTEXT, 100, 0);
			showLine("Type a new name. Press Enter to keep it.", false);
			return FALSE;
		case LVN_ENDLABELEDITW:
			return endRename(reinterpret_cast<const NMLVDISPINFOW&>(message).item);
		case NM_CUSTOMDRAW:
			return draw(reinterpret_cast<const NMLVCUSTOMDRAW&>(message));
		}
		return 0;
	}

	LRESULT endRename(const LVITEMW& typed)
	{
		std::string name = typed.pszText ? utf8(typed.pszText) : "";        // null after Escape
		name.erase(0, std::min(name.find_first_not_of(' '), name.size()));
		name.erase(name.find_last_not_of(' ') + 1);
		if (!name.empty() && typed.iItem >= 0 && typed.iItem < count())
		{
			settings.actions[static_cast<std::size_t>(typed.iItem)].name = name;
			setCell(control(Table), typed.iItem, 0, name);
		}
		showState();
		return FALSE;                    // the table has the name already, without spaces around it
	}

	LRESULT draw(const NMLVCUSTOMDRAW& draw)
	{
		if (draw.nmcd.dwDrawStage == CDDS_PREPAINT)
			return CDRF_NOTIFYITEMDRAW;
		if (draw.nmcd.dwDrawStage != CDDS_ITEMPREPAINT || draw.nmcd.dwItemSpec >= settings.actions.size())
			return CDRF_DODEFAULT;
		drawRow(draw.nmcd.hdc, static_cast<int>(draw.nmcd.dwItemSpec));
		return CDRF_SKIPDEFAULT;
	}

	// "none" is gray, and the chosen cell has a frame
	void drawRow(HDC target, int row)
	{
		const HWND table = control(Table);
		const Action& action = settings.actions[static_cast<std::size_t>(row)];
		SetBkMode(target, TRANSPARENT);
		for (int i = 0; i < columnCount; ++i)
		{
			RECT cell, next;
			ListView_GetSubItemRect(table, row, i, LVIR_BOUNDS, &cell);
			if (i == 0)                              // Windows gives the whole row for the first cell
			{
				ListView_GetSubItemRect(table, row, 1, LVIR_BOUNDS, &next);
				cell.right = next.left;
			}
			FillRect(target, &cell, GetSysColorBrush(COLOR_WINDOW));
			if (row == selectedRow(table) && static_cast<Column>(i) == column)
			{
				RECT frame = cell;
				FrameRect(target, &frame, GetSysColorBrush(COLOR_HIGHLIGHT));
				InflateRect(&frame, -1, -1);
				FrameRect(target, &frame, GetSysColorBrush(COLOR_HIGHLIGHT));
			}
			const std::string text = textOf(action, static_cast<Column>(i));
			const bool isNone = i != 0 && text == nameOf(noInput);
			SetTextColor(target, GetSysColor(isNone ? COLOR_GRAYTEXT : COLOR_WINDOWTEXT));
			InflateRect(&cell, -6, 0);
			DrawTextW(target, wide(text).c_str(), -1, &cell, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
		}
	}

	// The table itself knows only rows, and tells about a click when the mouse button goes up. The frame must not wait for that
	void press(POINTS point)
	{
		LVHITTESTINFO hit{};
		hit.pt = { point.x, point.y };
		if (ListView_SubItemHitTest(control(Table), &hit) < 0)
			return;
		column = static_cast<Column>(hit.iSubItem);
		if (column != Column::Name)              // a click on the name of a selected row renames it, so there the table selects the row
			selectRow(control(Table), hit.iItem);
		if (hit.iItem == selectedRow(control(Table)))
			showState();
	}

	// Left and right move between the columns, the space bar and F2 open the chosen cell
	static LRESULT CALLBACK receiveInput(HWND table, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR data)
	{
		auto* const self = reinterpret_cast<ActionWindow*>(data);
		if (message == WM_LBUTTONDOWN)
			self->press(MAKEPOINTS(lParam));
		if (message == WM_KEYDOWN && (wParam == VK_LEFT || wParam == VK_RIGHT))
		{
			self->column = static_cast<Column>(std::clamp(static_cast<int>(self->column) + (wParam == VK_LEFT ? -1 : 1), 0, columnCount - 1));
			self->showState();
			return 0;
		}
		if (message == WM_KEYDOWN && (wParam == VK_SPACE || wParam == VK_F2))
		{
			PostMessageW(self->handle(), WM_COMMAND, MAKEWPARAM(OpenCell, BN_CLICKED), 0);
			return 0;
		}
		if (message == WM_KEYDOWN && wParam == VK_DELETE)
		{
			self->remove();
			return 0;
		}
		if (message == WM_CHAR && wParam == ' ')
			return 0;
		if (message == WM_NCDESTROY)
			RemoveWindowSubclass(table, receiveInput, 0);
		return DefSubclassProc(table, message, wParam, lParam);
	}

	Settings& settings;
	Column column = Column::Name;                                  // of the chosen cell. The row is the selected one
};

}

bool showActionWindow(void* parent, Settings& settings)
{
	Settings changed = settings;
	if (!ActionWindow(changed).open(static_cast<HWND>(parent), "Control Map: Actions", windowWidth, windowHeight) || changed == settings)
		return false;
	settings = std::move(changed);
	return true;
}

}
#endif
