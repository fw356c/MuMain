// Walking the hero with an on-screen stick (the touch controls' joystick): the stick's direction
// on the screen becomes a tile a few steps ahead on the ground, which the hero walks to through the
// path finder as a held click does (Movement.h), and a released stick stops the walk.
#pragma once

namespace GameLogic::Automation
{
// Walks the hero the way the stick points: `screenX`, `screenY` in window units (x right, y down),
// any length. Up on the screen is away from the camera, whatever its yaw. Call it every frame while
// the stick is held; it plans new paths only as often as the walk needs them.
void SteerAlongScreen(float screenX, float screenY);

// The stick was released: the hero stops at the tile it is stepping onto.
void StopSteering();
} // namespace GameLogic::Automation
