// The two windows of the editor. They return true if the user changed something and clicked OK.
#pragma once
#include "core/settings.h"

namespace controlmap
{

bool showInputWindow(void* parent, Settings& settings);
bool showActionWindow(void* parent, Settings& settings);

}
