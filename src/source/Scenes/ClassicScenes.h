#pragma once

// The classic login and character scenes of season 2, chosen by [LOGIN] ClassicLoginScene: the login scene of world 56
// (the castle seen from a cliff) and the character scene of world 55 (ruins in the forest, the characters in an arc in
// front of a column of light).
namespace Scenes::Classic
{
// Whether the classic scenes are shown instead of the ones of season 6.
[[nodiscard]] bool IsEnabled();

// The facing angle of a character at (x, y) which looks at (targetX, targetY): 0 looks to -y, 90 to +x.
[[nodiscard]] float GetFacingAngle(float x, float y, float targetX, float targetY);

// The position and facing of the character of a slot (0 to 4, left to right) in the classic character scene.
// False for another slot.
bool GetCharacterSlot(int slot, float& x, float& y, float& angle);

// Sets the camera of the classic character scene.
void MoveCharacterSceneCamera();
} // namespace Scenes::Classic
