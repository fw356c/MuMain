#include "stdafx.h"
#include "Core/Input/TouchPointer.h"

#include <bitset>

namespace Core::Input::Touch
{
namespace
{
bool g_ownsPointer = false;
// Indexed by virtual-key code; only the mouse buttons are set.
std::bitset<8> g_heldButtons;
} // namespace

bool OwnsPointer()
{
    return g_ownsPointer;
}

void SetOwnsPointer(bool owns)
{
    g_ownsPointer = owns;
}

bool IsButtonHeld(int virtualKey)
{
    return virtualKey >= 0 && virtualKey < static_cast<int>(g_heldButtons.size()) && g_heldButtons[virtualKey];
}

void SetButtonHeld(int virtualKey, bool held)
{
    if (virtualKey >= 0 && virtualKey < static_cast<int>(g_heldButtons.size()))
        g_heldButtons.set(virtualKey, held);
}

void ReleaseAllButtons()
{
    g_heldButtons.reset();
}
} // namespace Core::Input::Touch
