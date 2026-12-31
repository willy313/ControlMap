// Which key or mouse button of Windows belongs to which input. Windows gives letters and digits the number of what is
// written on the key, whatever the layout of the keyboard: on a French keyboard, "a" is the key with the A. Cyrillic, Greek and
// similar keyboards use the Latin letter of the key.
#pragma once
#include "core/inputs.h"
#include <windows.h>

namespace controlmap
{

int keyOf(Input input);                  // 0: not on the keyboard or mouse
Input inputOf(int key);                  // noInput: Control Map does not know the key

}
