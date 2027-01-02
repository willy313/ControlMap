// Opens an object that Fusion saved with version 1, with the real extension: does it keep its actions, and is the new option on?
//
//   test_upgrade.exe "Control Map.mfx" version1.bin
//
// run.ps1 builds and runs it. When the list of properties changes again, add an object of the version before it.
#include "../../core/settings.h"
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

// What the test needs of Fusion's `mv`. The numbers are counts of 4 bytes, see MMFWindowsMasterHeader.hpp in the SDK
struct Fusion
{
	void* before[84];
	DWORD (CALLBACK* getVersion)();
	LRESULT (CALLBACK* callFunction)(void*, int, LPARAM, LPARAM, LPARAM);
	void* after[20];
};
static DWORD CALLBACK getVersion() { return 0x02050000; }
static LRESULT CALLBACK callFunction(void*, int, LPARAM, LPARAM, LPARAM) { return 0; }

#pragma pack(push, 1)
struct Object { std::uint32_t size, maxSize, version, id, propertiesStart, settingsStart, settingsSize; };   // EDITDATA in Common.hpp
#pragma pack(pop)

static int failures = 0;
static void check(bool isRight, const char* what)
{
	std::printf("%s: %s\n", isRight ? "ok" : "FAILED", what);
	std::fflush(stdout);
	failures += !isRight;
}

// Closes the messages that the extension shows, and prints them
static volatile LONG messages = 0;
static BOOL CALLBACK closeMessage(HWND window, LPARAM)
{
	DWORD process = 0;
	char name[20] = {}, text[2000] = {};
	GetWindowThreadProcessId(window, &process);
	GetClassNameA(window, name, sizeof name);
	if (process != GetCurrentProcessId() || std::strcmp(name, "#32770") != 0 || !IsWindowVisible(window))
		return TRUE;
	GetDlgItemTextA(window, 0xFFFF, text, sizeof text);
	std::printf("--- message: %s\n---\n", text);
	std::fflush(stdout);
	InterlockedIncrement(&messages);
	EndDialog(window, IDOK);
	SendMessageA(window, WM_CLOSE, 0, 0);
	return TRUE;
}
static DWORD WINAPI closeMessages(void*)
{
	for (int i = 0; i < 300; ++i)
	{
		EnumWindows(closeMessage, 0);
		Sleep(100);
	}
	std::puts("FAILED: the test takes too long");
	std::fflush(stdout);
	ExitProcess(1);
}

static std::string settingsOf(const Object* object)
{
	return { reinterpret_cast<const char*>(object) + object->settingsStart, object->settingsSize };
}

int main(int count, char** arguments)
{
	if (count != 3)
		return 1;
	const HMODULE extension = LoadLibraryA(arguments[1]);
	std::printf("LoadLibrary: error %lu\n", extension ? 0 : GetLastError());
	if (!extension)
		return 1;
	const auto initialize = reinterpret_cast<int (WINAPI*)(Fusion*, int)>(reinterpret_cast<void*>(GetProcAddress(extension, "Initialize")));
	const auto update = reinterpret_cast<HGLOBAL (WINAPI*)(Fusion*, void*)>(reinterpret_cast<void*>(GetProcAddress(extension, "UpdateEditStructure")));
	const auto isTicked = reinterpret_cast<BOOL (WINAPI*)(Fusion*, void*, unsigned)>(reinterpret_cast<void*>(GetProcAddress(extension, "GetPropCheck")));
	const auto tick = reinterpret_cast<void (WINAPI*)(Fusion*, void*, unsigned, BOOL)>(reinterpret_cast<void*>(GetProcAddress(extension, "SetPropCheck")));
	check(initialize && update && isTicked && tick, "the functions for Fusion's editor are there");
	if (failures)
		return 1;
	CreateThread(nullptr, 0, closeMessages, nullptr, 0, nullptr);

	static Fusion fusion;
	fusion.getVersion = getVersion;
	fusion.callFunction = callFunction;
	fusion.before[13] = &fusion;                 // the open project. DarkEdif tells once per project that it was upgraded
	check(initialize(&fusion, TRUE) == 0, "the extension starts");

	std::ifstream file(arguments[2], std::ios::binary);
	std::string saved((std::istreambuf_iterator<char>(file)), {});
	auto* const old = reinterpret_cast<Object*>(saved.data());
	check(saved.size() > sizeof(Object) && old->size == saved.size() && (old->version & 0xFF) == 1, "the saved object has version 1");
	const std::string before = saved;
	LONG waited = messages;

	const auto* const object = static_cast<Object*>(GlobalLock(update(&fusion, old)));
	check(object != nullptr, "the object is upgraded");
	if (!object)
		return 1;
	check(saved == before, "the old data is not changed");
	check((object->version & 0xFF) == 2, "it has version 2");
	check(object->id == old->id, "it has the same number in Fusion");
	check(object->settingsStart + object->settingsSize == object->size, "its size includes the settings");
	check(settingsOf(object) == settingsOf(old), "its settings are the same");
	const auto settings = controlmap::read(settingsOf(object));
	check(settings && settings->actions.size() == 4 && settings->find("jump") == 0, "it has the four actions of the example");
	check(messages == waited + 1, "one message about the new option");

	constexpr unsigned option = 0x80000 + 2;          // the third property in menus.py. The number before it is PROPID_EXTITEM_CUSTOM_FIRST
	auto* const data = const_cast<Object*>(object);
	check(isTicked(&fusion, data, option), "the option is on");
	waited = messages;
	tick(&fusion, data, option, FALSE);
	check(!isTicked(&fusion, data, option) && settingsOf(data) == settingsOf(old), "it can be switched off, and the settings stay");
	check(update(&fusion, data) == nullptr, "an object of this version is not changed");
	const auto* const fresh = static_cast<Object*>(GlobalLock(update(&fusion, nullptr)));
	check(fresh && fresh->settingsStart == 0 && fresh->settingsSize == 0 && isTicked(&fusion, const_cast<Object*>(fresh), option), "a new object is empty, with the option on");
	check(messages == waited, "no message after the upgrade");
	std::printf("%d failed\n", failures);
	std::fflush(stdout);
	ExitProcess(failures ? 1 : 0);
}
