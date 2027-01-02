#include "ObjectData.hpp"
#include <cstring>

// Empty: a new object, or damaged data
static std::string_view savedBlock(const EDITDATA* edPtr)
{
	const std::uint32_t size = edPtr->eHeader.extSize;
	if (edPtr->settingsSize == 0 || edPtr->settingsStart > size || edPtr->settingsSize > size - edPtr->settingsStart)
		return {};
	return { reinterpret_cast<const char*>(edPtr) + edPtr->settingsStart, edPtr->settingsSize };
}

controlmap::Settings readObject(const EDITDATA* edPtr, bool& damaged)
{
	auto settings = controlmap::read(savedBlock(edPtr));
	damaged = !settings && edPtr->settingsSize != 0;
	return settings ? std::move(*settings) : controlmap::Settings();
}

#if EditorBuild
bool writeObject(mv* mV, EDITDATA*& edPtr, const controlmap::Settings& settings)
{
	const std::string block = controlmap::save(settings);
	const std::uint32_t start = savedBlock(edPtr).empty() ? edPtr->eHeader.extSize : edPtr->settingsStart;
	const std::uint32_t size = static_cast<std::uint32_t>(block.size());
	EDITDATA* const moved = static_cast<EDITDATA*>(mvReAllocEditData(mV, edPtr, start + size));
	if (!moved)
		return false;
	edPtr = moved;
	std::memcpy(reinterpret_cast<char*>(edPtr) + start, block.data(), size);
	edPtr->settingsStart = start;
	edPtr->settingsSize = size;
	return true;
}

HGLOBAL keepSettings(const EDITDATA* old, HGLOBAL made)
{
	const std::string_view block = old ? savedBlock(old) : std::string_view();
	if (!made || block.empty())
		return made;
	const auto* const properties = static_cast<const EDITDATA*>(GlobalLock(made));
	const std::uint32_t start = properties->eHeader.extSize, size = start + static_cast<std::uint32_t>(block.size());
	const HGLOBAL result = GlobalAlloc(GPTR, size);
	if (result)
	{
		auto* const upgraded = static_cast<EDITDATA*>(GlobalLock(result));
		std::memcpy(static_cast<void*>(upgraded), properties, start);
		std::memcpy(reinterpret_cast<char*>(upgraded) + start, block.data(), block.size());
		upgraded->eHeader.extSize = size;
		upgraded->settingsStart = start;
		upgraded->settingsSize = static_cast<std::uint32_t>(block.size());
		GlobalUnlock(result);
	}
	else
		DarkEdif::MsgBox::Error(_T("Control Map"), _T("There is not enough memory to open a Control Map object of an older version. Please don't save the project."));
	GlobalUnlock(made);
	GlobalFree(made);
	return result;
}
#endif
