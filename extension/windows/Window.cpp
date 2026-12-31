#ifdef _WIN32
#include "Window.hpp"
#include <uxtheme.h>
#include <algorithm>
#include <stdexcept>
#include <utility>
#ifdef _MSC_VER
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "uxtheme.lib")
#endif

namespace controlmap
{

// ---- Text: UTF-8 in the settings, UTF-16 in Windows ----

std::wstring wide(std::string_view text)
{
	std::wstring result(text.size(), L'\0');
	result.resize(static_cast<std::size_t>(MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(), static_cast<int>(result.size()))));
	return result;
}

std::string utf8(std::wstring_view text)
{
	std::string result(text.size() * 3, '\0');
	result.resize(static_cast<std::size_t>(WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(), static_cast<int>(result.size()), nullptr, nullptr)));
	return result;
}

// ---- Making the controls ----

HWND Window::make(int id, const wchar_t* type, const std::string& text, DWORD style, Place place)
{
	RECT pixels{ place.x, place.y, place.x + place.width, place.y + place.height };
	MapDialogRect(window, &pixels);
	const std::wstring_view name = type;
	const bool hasFrame = name == L"LISTBOX" || name == WC_LISTVIEWW;
	const HWND made = CreateWindowExW(hasFrame ? WS_EX_CLIENTEDGE : 0, type, wide(text).c_str(), WS_CHILD | WS_VISIBLE | style,
		pixels.left, pixels.top, pixels.right - pixels.left, pixels.bottom - pixels.top, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
		reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(window, GWLP_HINSTANCE)), nullptr);
	SendMessageW(made, WM_SETFONT, static_cast<WPARAM>(SendMessageW(window, WM_GETFONT, 0, 0)), FALSE);
	return made;
}

void Window::makeButton(int id, const std::string& text, Place place) { make(id, L"BUTTON", text, BS_PUSHBUTTON | WS_TABSTOP, place); }

void Window::makeOkAndCancel(int right, int y)
{
	constexpr int width = 50, gap = 4;
	make(IDOK, L"BUTTON", "OK", BS_DEFPUSHBUTTON | WS_TABSTOP, { right - 2 * width - gap, y, width, buttonHeight });
	makeButton(IDCANCEL, "Cancel", { right - width, y, width, buttonHeight });
}

// ---- The line at the bottom ----

enum { LineText = 900, LineSign };

void Window::makeLine(Place place)
{
	line = { place.x, place.y, place.x + place.width, place.y + place.height };
	MapDialogRect(window, &line);
	make(LineText, L"STATIC", "", SS_NOPREFIX, place);
	const HWND sign = make(LineSign, L"STATIC", "", SS_ICON | SS_REALSIZEIMAGE, place);
	const int size = GetSystemMetrics(SM_CXSMICON);
	SendMessageW(sign, STM_SETICON, reinterpret_cast<WPARAM>(LoadImageW(nullptr, MAKEINTRESOURCEW(32515), IMAGE_ICON, size, size, LR_SHARED)), 0);   // the warning sign
}

void Window::showLine(const std::string& text, bool isProblem)
{
	const std::wstring shown = wide(text);
	const int signSize = GetSystemMetrics(SM_CXSMICON), height = line.bottom - line.top;
	RECT needed{ 0, 0, line.right - line.left - (isProblem ? signSize * 3 / 2 : 0), 0 };
	const HDC screen = GetDC(window);
	const HGDIOBJ before = SelectObject(screen, reinterpret_cast<HFONT>(SendMessageW(window, WM_GETFONT, 0, 0)));
	const int textHeight = DrawTextW(screen, shown.c_str(), -1, &needed, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
	SelectObject(screen, before);
	ReleaseDC(window, screen);

	const int left = line.left + (isProblem ? signSize * 3 / 2 : 0);
	SetWindowPos(control(LineSign), nullptr, line.left, line.top + (height - signSize) / 2, signSize, signSize, SWP_NOZORDER);
	ShowWindow(control(LineSign), isProblem ? SW_SHOW : SW_HIDE);
	SetWindowPos(control(LineText), nullptr, left, line.top + (height - textHeight) / 2, line.right - left, textHeight, SWP_NOZORDER);
	SetWindowTextW(control(LineText), shown.c_str());
	InvalidateRect(window, &line, TRUE);
}

// ---- Tables ----

HWND Window::makeTable(int id, DWORD style, Place place, const std::vector<TableColumn>& columns)
{
	const HWND table = make(id, WC_LISTVIEWW, "", style | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_TABSTOP, place);
	ListView_SetExtendedListViewStyle(table, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP);
	SetWindowTheme(table, L"Explorer", nullptr);
	for (std::size_t i = 0; i < columns.size(); ++i)
	{
		RECT pixels{ 0, 0, columns[i].width, 0 };
		MapDialogRect(window, &pixels);
		std::wstring title = wide(columns[i].title);
		LVCOLUMNW column{};
		column.mask = LVCF_TEXT | LVCF_WIDTH;
		column.cx = pixels.right;
		column.pszText = title.data();
		SendMessageW(table, LVM_INSERTCOLUMNW, i, reinterpret_cast<LPARAM>(&column));
	}
	return table;
}

void Window::setCell(HWND table, int row, int column, const std::string& text)
{
	std::wstring shown = wide(text);
	LVITEMW cell{};
	cell.mask = LVIF_TEXT;
	cell.iItem = row;
	cell.iSubItem = column;
	cell.pszText = shown.data();
	SendMessageW(table, column == 0 && row >= ListView_GetItemCount(table) ? LVM_INSERTITEMW : LVM_SETITEMW, 0, reinterpret_cast<LPARAM>(&cell));
}

void Window::selectRow(HWND table, int row)
{
	ListView_SetItemState(table, row, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
	ListView_EnsureVisible(table, row, FALSE);
}

void Window::setRowHeight(HWND table, int pixels)
{
	// A table is as high as its pictures. The table deletes the list of pictures itself
	ImageList_Destroy(ListView_SetImageList(table, ImageList_Create(1, pixels, ILC_COLOR, 0, 0), LVSIL_SMALL));
}

void Window::fillWidth(HWND table)
{
	RECT inside;
	GetClientRect(table, &inside);
	const int last = std::max(Header_GetItemCount(ListView_GetHeader(table)) - 1, 0);
	int width = inside.right;
	for (int i = 0; i < last; ++i)
		width -= ListView_GetColumnWidth(table, i);
	if (width > 0 && width != ListView_GetColumnWidth(table, last))
		ListView_SetColumnWidth(table, last, width);
}

// ---- Lists with ticks ----

void Window::makeTickList(int id, Place place, const std::vector<Input>& inputs, const std::function<bool(Input)>& isTicked)
{
	const HWND list = makeTable(id, LVS_NOCOLUMNHEADER, place, { { "", 50 } });
	ListView_SetExtendedListViewStyleEx(list, LVS_EX_CHECKBOXES, LVS_EX_CHECKBOXES);
	for (std::size_t i = 0; i < inputs.size(); ++i)
	{
		setCell(list, static_cast<int>(i), 0, nameOf(inputs[i]));
		setTick(id, static_cast<int>(i), isTicked(inputs[i]));
	}
	fillWidth(list);
}

void Window::setTick(int id, int row, bool ticked)
{
	const bool wasFilling = std::exchange(filling, true);
	ListView_SetCheckState(control(id), row, ticked);
	filling = wasFilling;
}

bool Window::onTickList(int id, const NMHDR& message)
{
	if (message.code == NM_CLICK || message.code == NM_DBLCLK)
	{
		LVHITTESTINFO hit{};
		hit.pt = reinterpret_cast<const NMITEMACTIVATE&>(message).ptAction;
		ListView_SubItemHitTest(control(id), &hit);
		if (hit.iItem >= 0 && hit.flags != LVHT_ONITEMSTATEICON)
			ListView_SetCheckState(control(id), hit.iItem, !isTicked(id, hit.iItem));
		return false;                    // the change comes as a message of its own
	}
	const auto& change = reinterpret_cast<const NMLISTVIEW&>(message);
	return message.code == LVN_ITEMCHANGED && !filling && (change.uChanged & LVIF_STATE) && ((change.uNewState ^ change.uOldState) & LVIS_STATEIMAGEMASK);
}

// ---- Messages ----

bool Window::onMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case WM_INITDIALOG:
		SetWindowTextW(window, wide(windowTitle).c_str());
		filling = true;                 // Windows reports each new row of a list as a change. Those are not the user's
		makeControls();
		filling = false;
		return false;                   // makeControls() sets the focus
	case WM_COMMAND:
		// Only clicks: the field to rename something in a table has the same number as the OK button, and tells about each letter
		if (HIWORD(wParam) == BN_CLICKED)
			onCommand(LOWORD(wParam));
		return true;
	case WM_NOTIFY:
		SetWindowLongPtrW(window, DWLP_MSGRESULT, onNotify(*reinterpret_cast<NMHDR*>(lParam)));
		return true;
	}
	return false;
}

INT_PTR CALLBACK Window::receive(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	if (message == WM_INITDIALOG)
	{
		SetWindowLongPtrW(window, DWLP_USER, lParam);
		reinterpret_cast<Window*>(lParam)->window = window;
	}
	auto* const self = reinterpret_cast<Window*>(GetWindowLongPtrW(window, DWLP_USER));
	try
	{
		return self && self->onMessage(message, wParam, lParam);
	}
	catch (const std::exception& error)     // never into Fusion: that could close it, with the user's unsaved work
	{
		EndDialog(window, IDCANCEL);
		MessageBoxA(window, error.what(), "Control Map: the window had to be closed", MB_OK | MB_ICONERROR);
		return false;
	}
}

// ---- Opening ----

namespace
{

// Buttons and lists in the look of today's Windows, also when Fusion does not ask for it. The Windows file shell32.dll has
// a description of that look (resource 124) that others may use.
class ModernLook
{
public:
	ModernLook()
	{
		wchar_t folder[MAX_PATH] = {};
		GetSystemDirectoryW(folder, MAX_PATH);
		ACTCTXW look{};
		look.cbSize = sizeof(look);
		look.dwFlags = ACTCTX_FLAG_RESOURCE_NAME_VALID | ACTCTX_FLAG_ASSEMBLY_DIRECTORY_VALID;
		look.lpSource = L"shell32.dll";
		look.lpAssemblyDirectory = folder;
		look.lpResourceName = MAKEINTRESOURCEW(124);
		context = CreateActCtxW(&look);
		active = context != INVALID_HANDLE_VALUE && ActivateActCtx(context, &cookie);
		const INITCOMMONCONTROLSEX controls{ sizeof(controls), ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES };
		InitCommonControlsEx(&controls);
	}
	~ModernLook()
	{
		if (active)
			DeactivateActCtx(0, cookie);
		if (context != INVALID_HANDLE_VALUE)
			ReleaseActCtx(context);
	}
	ModernLook(const ModernLook&) = delete;

private:
	HANDLE context;
	ULONG_PTR cookie = 0;
	bool active;
};

}

bool Window::open(HWND parent, const std::string& title, int width, int height)
{
	const ModernLook look;

	// An empty window with the font Segoe UI 9; makeControls() fills it
	struct
	{
		DLGTEMPLATE dialog{ DS_SETFONT | DS_MODALFRAME | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU, 0, 0, 0, 0, 0, 0 };
		WORD menu = 0, type = 0, noTitle = 0;
		WORD fontSize = 9;
		wchar_t font[9] = L"Segoe UI";
	} description;
	description.dialog.cx = static_cast<short>(width);
	description.dialog.cy = static_cast<short>(height);
	windowTitle = title;
	HINSTANCE module = nullptr;
	GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&receive), &module);
	return DialogBoxIndirectParamW(module, &description.dialog, parent, &receive, reinterpret_cast<LPARAM>(this)) == IDOK;
}

}
#endif
