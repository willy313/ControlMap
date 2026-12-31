// The Windows version of Platform.hpp: Fusion's runtime structures, and the keyboard and mouse.
#ifdef _WIN32
#include "Common.hpp"
#include "Keys.hpp"
#include <array>
#include <commctrl.h>
#pragma comment(lib, "comctl32.lib")

#ifndef FUSION_INTERNAL_ACCESS
#error Define FUSION_INTERNAL_ACCESS for the whole project (ci/assemble.ps1 does)
#endif

using namespace controlmap;

extern HINSTANCE hInstLib;                          // this extension

namespace platform
{

long loopNumber(RunHeader* game) { return game->rhLoopCount; }

std::string nameOf(RunObjectMultiPlatPtr object)
{
	objInfoList* const info = object->get_rHo()->get_OiList();
	return info ? DarkEdif::TStringToUTF8(info->get_name()) : std::string();
}

static HWND gameWindow(RunHeader* game) { return GetAncestor(game->rhHMainWin, GA_ROOT); }

// ---- What the objects share. Fusion keeps one pointer for each extension and application ----

std::shared_ptr<Shared> shared(RunHeader* game)
{
	mv* const fusion = game->rh4.rh4Mv;
	auto* kept = static_cast<std::shared_ptr<Shared>*>(fusion->mvGetExtUserData(game->rhApp, hInstLib));
	if (!kept)
	{
		kept = new std::shared_ptr<Shared>(std::make_shared<Shared>());
		fusion->mvSetExtUserData(game->rhApp, hInstLib, kept);
	}
	return *kept;
}

// ---- Keyboard and mouse ----
//
// Not a keylogger: this asks Windows about single keys, and only when the rules in core/control_map.cpp ask for them. There
// is no keyboard hook, no key is read while another window is active, and nothing is kept or saved.

class WindowsKeyboard : public Keyboard
{
public:
	explicit WindowsKeyboard(RunHeader* game) : game(game)
	{
		for (Input input = 0; input < inputCount(); ++input)
			if (const int key = keyOf(input))
				isKnown[static_cast<std::size_t>(key)] = true;
		for (const int key : { VK_LSHIFT, VK_RSHIFT, VK_LCONTROL, VK_RCONTROL, VK_LMENU, VK_RMENU })
			isKnown[static_cast<std::size_t>(key)] = true;                // the two keys of shift, ctrl and alt
	}

	bool isActive() override
	{
		const HWND active = GetForegroundWindow();
		return active && GetAncestor(active, GA_ROOT) == gameWindow(game);
	}

	bool isDown(Input input) override
	{
		int key = keyOf(input);
		if (key == 0 || !isActive())
			return false;
		if (key == VK_CONTROL)          // many keyboards have AltGr, for which Windows also reports the left ctrl key
			return isKeyDown(VK_RCONTROL) || (isKeyDown(VK_LCONTROL) && !isKeyDown(VK_RMENU));
		if ((key == VK_LBUTTON || key == VK_RBUTTON) && GetSystemMetrics(SM_SWAPBUTTON))
			key = key == VK_LBUTTON ? VK_RBUTTON : VK_LBUTTON;
		return isKeyDown(key);
	}

	bool isOtherKeyDown() override
	{
		if (!isActive())
			return false;
		constexpr int firstKey = VK_BACK, lastKey = 0xFE;      // the numbers before are the mouse
		for (int key = firstKey; key <= lastKey; ++key)
			if (!isKnown[static_cast<std::size_t>(key)] && isKeyDown(key))
				return true;
		return false;
	}

private:
	static bool isKeyDown(int key) { return (GetAsyncKeyState(key) & 0x8000) != 0; }

	RunHeader* const game;
	std::array<bool, 256> isKnown{};
};

std::unique_ptr<Keyboard> keyboard(RunHeader* game) { return std::make_unique<WindowsKeyboard>(game); }

// ---- The menu of the game window ----

class WindowsMenuGuard : public MenuGuard
{
public:
	explicit WindowsMenuGuard(HWND window) : window(window) { SetWindowSubclass(window, receive, id(), 0); }
	~WindowsMenuGuard() override { RemoveWindowSubclass(window, receive, id()); }

private:
	UINT_PTR id() const { return reinterpret_cast<UINT_PTR>(this); }

	static LRESULT CALLBACK receive(HWND window, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
	{
		// A key opens the menu. The space bar is Windows' own: Alt and space move or close the window
		if (message == WM_SYSCOMMAND && (wParam & 0xFFF0) == SC_KEYMENU && lParam != ' ' && reinterpret_cast<const WindowsMenuGuard*>(id)->keep)
			return 0;
		if (message == WM_NCDESTROY)
			RemoveWindowSubclass(window, receive, id);
		return DefSubclassProc(window, message, wParam, lParam);
	}

	const HWND window;
};

std::unique_ptr<MenuGuard> guardMenu(RunHeader* game) { return std::make_unique<WindowsMenuGuard>(gameWindow(game)); }

}

// Fusion calls it when the application ends or starts again. The choices of the player are gone then: the game saves them
void FusionAPI EndApp(mv* mV, CRunApp* pApp)
{
#pragma DllExportHint
	delete static_cast<std::shared_ptr<Shared>*>(mV->mvGetExtUserData(pApp, hInstLib));
	mV->mvSetExtUserData(pApp, hInstLib, nullptr);
}
#endif
