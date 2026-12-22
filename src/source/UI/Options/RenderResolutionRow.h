#pragma once

#include <string>
#include <vector>

// The Display tab's Resolution row on a phone: the image quality the game is drawn at, "Automatic" or a share of the
// screen (Core/Platform/Android/SurfaceResolution.h), applied at once. Desktops keep their own Resolution and Display
// mode rows and never show it.
namespace UI::Options::RenderResolution
{
// Whether this platform offers the row.
bool Offered();

// One label per choice, in the order of the choices.
std::vector<std::string> Labels();

// The entry of the saved choice; 0 (Automatic) where the row isn't offered.
int CurrentIndex();

// Saves the entry's choice and resizes the game's surface to it.
void Choose(int index);
} // namespace UI::Options::RenderResolution
