#pragma once

#include <optional>

// The classic login and character scenes of season 2, chosen by [LOGIN] ClassicLoginScene: the login scene remade for
// the season 6 login (Data\World96 and Data\Object96, see LoginScene.cpp and MapManager::GetFilesFolder) and the
// character scene of world 55 (ruins in the forest, the characters in a row in front of two winged statues and a glowing
// cascade, under a starry sky).
//
// [LOGIN] ClassicSceneCameraDebug=1 lets the camera of the character scene be moved with the keyboard, showing its
// values on the screen: W/S forward and back, A/D to the sides, R/F up and down, Q/E turn, Z/X look up and down, Shift
// faster, P writes the values to the log.
namespace Scenes::Classic
{
// Whether the classic scenes are shown instead of the ones of season 6.
[[nodiscard]] bool IsEnabled();

// Forgets the camera of the classic scenes, so that the next scene starts with its default camera.
void ResetCameras();

// The facing angle of a character at (x, y) which looks at (targetX, targetY): 0 looks to -y, 90 to +x.
[[nodiscard]] float GetFacingAngle(float x, float y, float targetX, float targetY);

// The position and facing of the character of a slot (0 to 4) in the classic character scene.
// False for another slot.
bool GetCharacterSlot(int slot, float& x, float& y, float& angle);

// The size of a character of a base class (CLASS_TYPE, CLASS_WIZARD to CLASS_RAGEFIGHTER) in the classic character
// scene; none outside that scene.
[[nodiscard]] std::optional<float> GetCharacterScale(int baseClass);

// The vertical field of view of the classic character scene: the season 2 client's 35 degrees over its 640 x 430 view
// of the world. A narrower window keeps that view's horizontal field of view and shows more above and below; a wider one
// keeps the vertical one.
[[nodiscard]] float GetFieldOfView();
// A vertical field of view given over the original client's 640 x 430 view of the world, for a window that shows that
// view whole across its narrower side: its sides cut on a narrower window, its top and bottom on a wider one.
[[nodiscard]] float GetCoverFieldOfView(float fieldOfView);

// The camera of the classic character scene: the position and the angles (pitch, 0, yaw; a yaw of 0 looks along +y,
// positive yaws turn towards +x).
void GetCharacterSceneCamera(float position[3], float angle[3]);

// The starry sky behind the classic character scene, a picture in two halves (Data\Logo\Classic\CharacterSky01/02)
// drawn across the top of the window before the world, which the terrain and the objects then cover. LoadBackdrop loads
// it for the current scene, RenderBackdrop draws it.
void LoadBackdrop();
void RenderBackdrop();

// With [LOGIN] ClassicSceneCameraDebug=1: moves the camera of the current classic scene by the keyboard, and draws its
// values on the screen.
void UpdateDebugCamera();
void RenderDebugCameraText();
} // namespace Scenes::Classic
