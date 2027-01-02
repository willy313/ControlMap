// Reads and writes the settings of a Control Map object in the data that Fusion saves for it.
//
// They are not DarkEdif properties, because those cannot hold a list of actions. When Extension::Version is higher than that of
// an object in an older project, DarkEdif makes the data of this object anew, with room for the properties only. keepSettings()
// puts the settings back. tests/upgrade/ tests it with an object that Fusion saved.
#pragma once
#include "Common.hpp"
#include "core/settings.h"

// `damaged` is true if there are settings that cannot be read. The result is then a new object
controlmap::Settings readObject(const EDITDATA* edPtr, bool& damaged);

#if EditorBuild
// Fusion moves the data when its size changes, so edPtr is another one afterwards. False: there was not enough memory
bool writeObject(mv* mV, EDITDATA*& edPtr, const controlmap::Settings& settings);

// `made` is what DarkEdif made from `old`. The result is the same, with the settings of `old`. Null: nothing has to change,
// or it did not work, and the old object stays as it is. ci/assemble.ps1 puts the call into the SDK
HGLOBAL keepSettings(const EDITDATA* old, HGLOBAL made);
#endif
