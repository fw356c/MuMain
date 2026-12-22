// Turns the touch controls on for the game window: what a gesture does to the game's camera and
// which events reach the game (Core/Input/TouchInput.h does the rest).
#pragma once

union SDL_Event;
struct SDL_Window;

namespace App::Platform::Touch
{
// `deliver` routes an event exactly as one from a device (HandleClientEvent).
void Start(SDL_Window* window, void (*deliver)(SDL_Event& event));
void Stop();
} // namespace App::Platform::Touch
