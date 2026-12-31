// What Control Map needs from a Fusion runtime and that DarkEdif has no function for. windows/Platform.cpp is the version for
// Windows, tests/fusion/test_extension.cpp has the one of the tests. A port adds a file with the same functions.
#pragma once
#include "DarkEdif.hpp"
#include "core/control_map.h"
#include <memory>
#include <string>

namespace platform
{

long loopNumber(RunHeader* game);
std::string nameOf(RunObjectMultiPlatPtr object);                  // the object's name in Fusion
std::shared_ptr<controlmap::Shared> shared(RunHeader* game);       // the same for all objects, until the application ends
std::unique_ptr<controlmap::Keyboard> keyboard(RunHeader* game);

// In Windows, the key Alt opens the menu of a window, which stops the game. This prevents it while `keep` is true
class MenuGuard
{
public:
	virtual ~MenuGuard() = default;
	bool keep = false;
};
std::unique_ptr<MenuGuard> guardMenu(RunHeader* game);

}
