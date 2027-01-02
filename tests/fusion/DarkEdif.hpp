// A stand-in for the DarkEdif SDK, so that the extension's own code can be tested without Windows and Fusion. It has only
// what extension/*.cpp uses. It proves that the extension does the right things, not that Fusion does what it is asked.
#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#define _T(text) text
#define EditorBuild 1
#define NO_DEFAULT_CTORS_OR_DTORS(type)
typedef char TCHAR;
namespace std { using tstring = string; using tstring_view = string_view; }

enum class REFLAG { NONE, ONE_SHOT, DISPLAY };
enum class OEFLAGS { NONE = 0, MANUAL_DISPLAY_EXT = 1, SPRITES = 2, VALUES = 4, BACK_SAVE = 8, NEVER_KILL = 16, NEVER_SLEEP = 32, SCROLLING_INDEPENDENT = 64 };
enum class OEPREFS { NONE = 0, BACK_SAVE = 1, FINE_COLLISIONS = 2, INK_EFFECTS = 4, SCROLLING_INDEPENDENT = 8 };
constexpr OEFLAGS operator|(OEFLAGS a, OEFLAGS b) { return OEFLAGS(int(a) | int(b)); }
constexpr OEPREFS operator|(OEPREFS a, OEPREFS b) { return OEPREFS(int(a) | int(b)); }
enum class ExpReturnType { Integer, Float, String };

class Extension;

// ---- The game ----

struct RunHeader
{
	long loops = 0;                                  // since the start of the frame
};

struct RunObject
{
	RunObject(RunHeader& header, const char* objectName) : game(header), name(objectName) {}
	RunObject* get_rHo() { return this; }
	RunHeader* get_AdRunHeader() const { return &game; }

	RunHeader& game;
	std::string name;
};
typedef RunObject* RunObjectMultiPlatPtr;

// ---- What the editor saves ----

#pragma pack (push, 1)
struct extHeader
{
	std::uint32_t extSize;
	std::uint32_t extVersion;
};
#pragma pack (pop)

namespace DarkEdif
{

struct Properties
{
	bool IsPropChecked(std::string_view name) const { return name == "Send errors to output window" && !unchecked; }
	bool unchecked;
	char stored[39];
};

inline int runningEvent = -1;
inline int GetCurrentFusionEventNum(const Extension*) { return runningEvent; }

inline std::string TStringToUTF8(std::string_view text) { return std::string(text); }
inline std::string UTF8ToTString(std::string_view text) { return std::string(text); }
namespace MsgBox { template <class... Values> void Error(const TCHAR*, const TCHAR*, Values...) {} }

struct FusionDebugger
{
	explicit FusionDebugger(Extension*) {}
	void AddItemToDebugger(std::string_view title, const TCHAR* text, std::nullptr_t, std::nullptr_t, std::size_t, const char* name)
	{
		lines.push_back({ name, std::string(title), text });
	}
	void UpdateItemInDebugger(const char* name, std::string_view text)
	{
		++updates;
		for (Line& line : lines)
			if (std::strcmp(line.name, name) == 0)
				line.text = text;
	}
	template <class... Values> void CF25PlusLog(const TCHAR*, Values... values) { log += (std::string(values) + ...) + "\n"; }

	struct Line { const char* name; std::string title, text; };
	std::vector<Line> lines;
	std::string log;
	int updates = 0;
};

}

struct mv
{
	void* mvHEditWin = nullptr;
};
struct EDITDATA;
struct CreateObjectInfo {};

typedef void* HGLOBAL;
#define GPTR 0
inline HGLOBAL GlobalAlloc(int, std::size_t size) { return std::calloc(1, size); }
inline void* GlobalLock(HGLOBAL memory) { return memory; }
inline void GlobalUnlock(HGLOBAL) {}
inline void GlobalFree(HGLOBAL memory) { std::free(memory); }

// Moves the data, as Fusion does. The tests free it.
EDITDATA* mvReAllocEditData(mv*, EDITDATA* data, std::uint32_t newSize);

// ---- The connection between Fusion and the extension ----

namespace Edif
{

struct Runtime
{
	explicit Runtime(Extension*) {}
	void GenerateEvent(int condition) { if (whenTriggered) whenTriggered(condition); }
	TCHAR* CopyString(const TCHAR* text) { return strings.emplace_back(text).data(); }
	std::function<void(int condition)> whenTriggered;    // the event sheet of a test
	std::deque<std::string> strings;
};

struct ExpressionInfo { struct { ExpReturnType ef; } Flags; };
struct SDKInfo { std::vector<ExpressionInfo*> ExpressionInfos; };
inline SDKInfo* const SDK = new SDKInfo();

}

#define LinkAction(number, function) (void)&Extension::function
#define LinkCondition(number, function) (void)&Extension::function
#define LinkExpression(number, function) (void)&Extension::function
