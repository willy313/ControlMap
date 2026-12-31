// Reads and writes the settings of a Control Map object in the data that Fusion saves for it.
//
// They are not DarkEdif properties, because those cannot hold a list of actions. Two things must therefore stay as they are,
// or DarkEdif rebuilds the data of existing objects and loses the settings: Extension::Version, and the list of properties
// in menus.py. Anything new goes into the settings themselves, which have a version of their own (core/settings.cpp).
#pragma once
#include "Common.hpp"
#include "core/settings.h"

// `damaged` is true if there are settings that cannot be read. The result is then a new object
controlmap::Settings readObject(const EDITDATA* edPtr, bool& damaged);

#if EditorBuild
// Fusion moves the data when its size changes, so edPtr is another one afterwards. False: there was not enough memory
bool writeObject(mv* mV, EDITDATA*& edPtr, const controlmap::Settings& settings);
#endif
