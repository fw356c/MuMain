// The mouse pointer as the touch controls drive it (TouchInput.cpp). SDL's own mouse state does not
// see these presses and moves -- the touch controls turn SDL's finger-to-mouse emulation off and
// send the game their own events -- so the readers that poll SDL's mouse ask here as well.
#pragma once

namespace Core::Input::Touch
{
// Whether the last pointer input came from a finger rather than a mouse: the game pointer's position
// is then the one the touch controls moved it to (g_fWindowMouseX/Y), not SDL's mouse position.
[[nodiscard]] bool OwnsPointer();
void SetOwnsPointer(bool owns);

// Whether the touch controls hold a mouse button down: VK_LBUTTON, VK_RBUTTON or VK_MBUTTON.
[[nodiscard]] bool IsButtonHeld(int virtualKey);
void SetButtonHeld(int virtualKey, bool held);
// Lets go of every button, without events (the touch controls were turned off).
void ReleaseAllButtons();
} // namespace Core::Input::Touch
