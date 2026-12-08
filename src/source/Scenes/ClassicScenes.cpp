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
// The character in the middle of the character scene (world 55): in front of the ruins and statues, which stand
// north of it. Terrain tiles of the scene's object file (encterrain55.obj). The column of light above the selected
// character is an effect, not part of the scene.
constexpr float MiddleX = 125.5f * TERRAIN_SCALE;
constexpr float MiddleY = 150.f * TERRAIN_SCALE;

// The direction the camera looks in, from the open south side: a yaw of 0 looks along +y, positive yaws turn
// counter-clockwise (towards -x).
constexpr float ViewYaw = 0.f;

// The arc of the characters: the others stand beside the one in the middle and a little closer to the camera.
constexpr float SlotSpacing = 2.4f * TERRAIN_SCALE;
constexpr float ArcDepthPerStep[] = {0.f, 0.6f * TERRAIN_SCALE, 1.5f * TERRAIN_SCALE};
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
