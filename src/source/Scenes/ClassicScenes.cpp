#include "stdafx.h"

#include "Scenes/ClassicScenes.h"

#include "Data/GameConfig/GameConfig.h"
#include "Render/Terrain/ZzzLodTerrain.h"
#include "Scenes/LoginScene.h"

#include <cmath>

extern double WorldTime;

namespace Scenes::Classic
{
namespace
{
// The character scene of world 55, as the 1.02c client shows it: two winged statues, at (120.3, 159.3) and
// (125.8, 159.1) in terrain tiles of the scene's object file (encterrain55.obj), with the glowing cascade at
// (118.7, 162.0) behind and between them. The camera looks along the line from the middle of the statues to the
// cascade, so that the cascade shows between them, and the character in the middle stands on that line in front of
// the statues.
constexpr float MiddleX = 125.15f * TERRAIN_SCALE;
constexpr float MiddleY = 157.85f * TERRAIN_SCALE;

// The direction the camera looks in: a yaw of 0 looks along +y, positive yaws turn counter-clockwise (towards -x).
constexpr float ViewYaw = 57.f;

// The row of the characters: the others stand beside the one in the middle, the outer ones a little closer to the
// camera.
constexpr float SlotSpacing = 1.7f * TERRAIN_SCALE;
constexpr float ArcDepthPerStep[] = {0.f, 0.2f * TERRAIN_SCALE, 0.6f * TERRAIN_SCALE};
constexpr int SlotCount = 5;
constexpr int MiddleSlot = SlotCount / 2;

constexpr float CameraDistance = 800.f;
constexpr float CameraHeight = 260.f;
constexpr float CameraPitch = -84.f;
constexpr float CameraFieldOfView = 45.f;

constexpr float DegreesToRadians = 3.14159265358979f / 180.f;

void GetViewDirection(float& x, float& y)
{
    x = -sinf(ViewYaw * DegreesToRadians);
    y = cosf(ViewYaw * DegreesToRadians);
}

void GetMiddle(float& x, float& y)
{
    x = MiddleX;
    y = MiddleY;
}
} // namespace

bool IsEnabled()
{
    return GameConfig::GetInstance().GetClassicLoginScene();
}

float GetFacingAngle(float x, float y, float targetX, float targetY)
{
    return atan2f(targetX - x, -(targetY - y)) / DegreesToRadians;
}

bool GetCharacterSlot(int slot, float& x, float& y, float& angle)
{
    if (slot < 0 || slot >= SlotCount)
    {
        return false;
    }

    float viewX = 0.f;
    float viewY = 0.f;
    GetViewDirection(viewX, viewY);
    const float rightX = viewY;
    const float rightY = -viewX;

    float middleX = 0.f;
    float middleY = 0.f;
    GetMiddle(middleX, middleY);

    const int step = slot - MiddleSlot;
    const float depth = ArcDepthPerStep[step < 0 ? -step : step];
    x = middleX + rightX * step * SlotSpacing - viewX * depth;
    y = middleY + rightY * step * SlotSpacing - viewY * depth;

    const float cameraX = middleX - viewX * CameraDistance;
    const float cameraY = middleY - viewY * CameraDistance;
    angle = GetFacingAngle(x, y, cameraX, cameraY);
    return true;
}

void MoveCharacterSceneCamera()
{
    float middleX = 0.f;
    float middleY = 0.f;
    GetMiddle(middleX, middleY);

    vec3_t origin = {middleX, middleY, RequestTerrainHeight(middleX, middleY)};
    vec3_t position = {0.f, -CameraDistance, CameraHeight};
    vec3_t angle = {CameraPitch, 0.f, ViewYaw};
    g_Camera.FOV = CameraFieldOfView;
    MoveCharacterCamera(origin, position, angle);
}
} // namespace Scenes::Classic
