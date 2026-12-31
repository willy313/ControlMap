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
#endif
