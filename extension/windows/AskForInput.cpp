// The small windows that open when you click an input in the table: press a key, or take one from the list.
#ifdef _WIN32
#include "Keys.hpp"
#include "Window.hpp"
#include <algorithm>

namespace controlmap
{

namespace
{

constexpr int windowWidth = 180, windowHeight = 178;
constexpr Place textPlace{ 8, 8, 164, 18 }, listPlace{ 8, 28, 164, 122 };
enum { Text = 100, List };

class InputDialog : public Window
{
public:
	explicit InputDialog(const std::vector<Input>& inputs) : inputs(inputs),
		hasKeys(std::any_of(inputs.begin(), inputs.end(), [](Input input) { return keyOf(input) != 0; })) {}

protected:
	virtual void take(int row) = 0;                   // the user has pressed the key of this row

	void makeText(const std::string& text) { make(Text, L"STATIC", usual = text, SS_NOPREFIX, textPlace); }
	void listenToKeys()
	{
		makeOkAndCancel(172, 158);
		if (hasKeys)
			SetWindowSubclass(control(List), receiveKeys, 0, reinterpret_cast<DWORD_PTR>(this));
		focus(List);
	}
	void onCommand(int id) override
	{
		if (id == IDOK || id == IDCANCEL)
			close(id);
	}

	const std::vector<Input> inputs;
	const bool hasKeys;

private:
	void onKey(int key)
	{
		const auto pressed = std::find(inputs.begin(), inputs.end(), inputOf(key));
		std::string text = usual;
		if (pressed != inputs.end() && *pressed != noInput)
			take(static_cast<int>(pressed - inputs.begin()));
		else if (const Input input = inputOf(key); input != noInput)
			text = "\"" + std::string(nameOf(input)) + "\" is not ticked in the Inputs window.";
		else
			text = "This key can't be used. Press another one.";
		SetWindowTextW(control(Text), wide(text).c_str());
	}

	// The list gets every key except Enter and Escape, which close the window. Those two can be chosen in the list
	static LRESULT CALLBACK receiveKeys(HWND list, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR self)
	{
		const bool closes = wParam == VK_RETURN || wParam == VK_ESCAPE;
		switch (message)
		{
		case WM_GETDLGCODE:
			return closes ? 0 : DLGC_WANTALLKEYS;
		case WM_KEYDOWN: case WM_SYSKEYDOWN:
			if (closes || (message == WM_SYSKEYDOWN && wParam == VK_F4))
				break;
			if (!(lParam & 1 << 30))              // not while the key stays down
				reinterpret_cast<InputDialog*>(self)->onKey(static_cast<int>(wParam));
			return 0;
		case WM_CHAR: case WM_SYSCHAR: case WM_KEYUP: case WM_SYSKEYUP:
			return 0;
		case WM_NCDESTROY:
			RemoveWindowSubclass(list, receiveKeys, 0);
			break;
		}
		return DefSubclassProc(list, message, wParam, lParam);
	}

	std::string usual;
};

class OneInput : public InputDialog
{
public:
	OneInput(const std::vector<Input>& inputs, Input& chosen) : InputDialog(inputs), chosen(chosen) {}

private:
	void makeControls() override
	{
		makeText(hasKeys ? "Press a key or choose one." : "Choose an input.");
		const HWND list = makeTable(List, LVS_NOCOLUMNHEADER, listPlace, { { "", 50 } });
		for (std::size_t i = 0; i < inputs.size(); ++i)
			setCell(list, static_cast<int>(i), 0, nameOf(inputs[i]));
		fillWidth(list);
		const auto row = std::find(inputs.begin(), inputs.end(), chosen);
		selectRow(list, row == inputs.end() ? 0 : static_cast<int>(row - inputs.begin()));
		listenToKeys();
	}
	void take(int row) override { selectRow(control(List), row); }
	void onCommand(int id) override
	{
		if (const int row = selectedRow(control(List)); id == IDOK && row >= 0)
			chosen = inputs[static_cast<std::size_t>(row)];
		InputDialog::onCommand(id);
	}
	LRESULT onNotify(NMHDR& message) override
	{
		if (message.idFrom == List && message.code == NM_DBLCLK && selectedRow(control(List)) >= 0)
			onCommand(IDOK);
		return 0;
	}

	Input& chosen;
};

class SeveralInputs : public InputDialog
{
public:
	SeveralInputs(const std::vector<Input>& inputs, std::vector<Input>& chosen) : InputDialog(inputs), chosen(chosen) {}

private:
	void makeControls() override
	{
		makeText("Press a key or tick the inputs.");
		makeTickList(List, listPlace, inputs, [this](Input input) { return std::find(chosen.begin(), chosen.end(), input) != chosen.end(); });
		const auto first = std::find_if(inputs.begin(), inputs.end(), [this](Input input) { return std::find(chosen.begin(), chosen.end(), input) != chosen.end(); });
		if (first != inputs.end())
			ListView_EnsureVisible(control(List), static_cast<int>(first - inputs.begin()), FALSE);
		listenToKeys();
	}
	void take(int row) override
	{
		setTick(List, row, !isTicked(List, row));
		selectRow(control(List), row);
	}
	void onCommand(int id) override
	{
		if (id == IDOK)
		{
			chosen.clear();
			for (std::size_t i = 0; i < inputs.size(); ++i)
				if (isTicked(List, static_cast<int>(i)))
					chosen.push_back(inputs[i]);
		}
		InputDialog::onCommand(id);
	}
	LRESULT onNotify(NMHDR& message) override
	{
		if (message.idFrom == List)
			onTickList(List, message);
		return 0;
	}

	std::vector<Input>& chosen;
};

}

bool askForInput(HWND parent, const std::string& title, const std::vector<Input>& inputs, Input& chosen)
{
	return OneInput(inputs, chosen).open(parent, title, windowWidth, windowHeight);
}

bool askForInputs(HWND parent, const std::string& title, const std::vector<Input>& inputs, std::vector<Input>& chosen)
{
	return SeveralInputs(inputs, chosen).open(parent, title, windowWidth, windowHeight);
}

}
#endif
