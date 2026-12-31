// Included first by every file of the extension: what Fusion saves for a Control Map object, and the class that runs it.
#pragma once

// Do not move this define after #include of DarkEdif.hpp
#define MMFEXT		// Fusion 2.x, Fusion 2.x Dev

#include "DarkEdif.hpp"

#pragma pack (push, 1)
struct EDITDATA final
{
	NO_DEFAULT_CTORS_OR_DTORS(EDITDATA);
	extHeader eHeader;                          // required, must be the first

	// Where the actions and inputs are: a block of data after the properties (ObjectData.hpp). 0, 0: a new object.
	std::uint32_t settingsStart, settingsSize;

	DarkEdif::Properties Props;                 // must be the last, its size varies
};
#pragma pack (pop)

#include "Extension.hpp"
