// Included first by every file of the extension: what Fusion saves for a Control Map object, and the class that runs it.
#pragma once

// Do not move this define after #include of DarkEdif.hpp
#define MMFEXT		// Fusion 2.x, Fusion 2.x Dev

#include "DarkEdif.hpp"
#include <type_traits>

#pragma pack (push, 1)
struct EDITDATA final
{
	NO_DEFAULT_CTORS_OR_DTORS(EDITDATA);
	extHeader eHeader;                          // required, must be the first

	// Where the actions and inputs are: a block of data after the properties (ObjectData.hpp). 0, 0: a new object.
	// These two must stay here, before the properties: objects of every older version have them in this place.
	std::uint32_t settingsStart, settingsSize;

	DarkEdif::Properties Props;                 // must be the last, its size varies

	// DarkEdif calls it when it makes the data of an older object anew. It copies what stands before the properties.
	// keepSettings() in ObjectData.hpp then adds the block itself, which DarkEdif does not know
	static bool MigrateMiddle(mv*, const EDITDATA* const from, EDITDATA* const to)
	{
		to->settingsStart = from->settingsStart;
		to->settingsSize = from->settingsSize;
		return true;
	}
};
#pragma pack (pop)

// DarkEdif only looks for the function by itself, and older projects could not be opened if it did not find it
static_assert(std::is_invocable_r<bool, decltype(EDITDATA::MigrateMiddle), mv*, const EDITDATA* const, EDITDATA* const>::value);

#include "Extension.hpp"
