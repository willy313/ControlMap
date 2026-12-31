// Opens a window of the editor without Fusion, to work on it: make windows, then start in Windows or Wine
//   build/windows.exe actions|inputs [file with saved settings]
// After OK, the new settings are written to the file.
#include "../extension/EditorWindows.hpp"
#include <windows.h>
#include <fstream>
#include <iterator>

using namespace controlmap;

int wmain(int count, wchar_t** arguments)
{
	Settings settings;
	const std::wstring file = count > 2 ? arguments[2] : L"";
	if (std::ifstream in(std::string(file.begin(), file.end()), std::ios::binary); in)
		if (const auto saved = read(std::string(std::istreambuf_iterator<char>(in), {})))
			settings = *saved;
	const bool showInputs = count > 1 && std::wstring(arguments[1]) == L"inputs";
	const bool changed = showInputs ? showInputWindow(nullptr, settings) : showActionWindow(nullptr, settings);
	if (changed && !file.empty())
		std::ofstream(std::string(file.begin(), file.end()), std::ios::binary) << save(settings);
	return changed ? 0 : 1;
}
