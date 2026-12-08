#include "stdafx.h"

#include "Scenes/ClassicScenes.h"

#include "Core/Utilities/Log/ErrorReport.h"
#include "Data/GameConfig/GameConfig.h"
#include "Render/Terrain/ZzzLodTerrain.h"
#include "Render/Text/CUIRenderText.h"
#include "UI/Core/WindowCommon.h"
#include "World/MapInfra/MapManager.h"

#include <cmath>
#include <cstdio>
#include <optional>

namespace Scenes::Classic
{
namespace
{
constexpr float DegreesToRadians = 3.14159265358979f / 180.f;

// The camera of a scene: its position and its angles.
struct CameraPose
{
    float x = 0.f;
    float y = 0.f;
    float z = 0.f;
    float pitch = 0.f;
    float yaw = 0.f;
};

// ---- The login scene of world 56, as the 1.02c client shows it: the camera at the battlefield with the lances in
// front looks north-west to the castle, the Dark Lord stands on the cliff at the left. Terrain tiles of the scene's
// object file (encterrain56.obj).
constexpr float LoginCameraX = 116.f * TERRAIN_SCALE;
constexpr float LoginCameraY = 139.f * TERRAIN_SCALE;
constexpr float LoginCameraHeight = 300.f;
constexpr float LoginCameraPitch = -82.f;
constexpr float LoginCastleX = 87.f * TERRAIN_SCALE;
constexpr float LoginCastleY = 205.f * TERRAIN_SCALE;

// ---- The character scene of world 55, as the 1.02c client shows it: two winged statues, at (120.3, 159.3) and
// (125.8, 159.1), with the glowing cascade at (118.7, 162.0) behind and between them. The camera looks along the line
// from the middle of the statues to the cascade, and the character in the middle stands on that line in front of them.
constexpr float MiddleX = 125.15f * TERRAIN_SCALE;
constexpr float MiddleY = 157.85f * TERRAIN_SCALE;
constexpr float CharacterViewYaw = -57.f;
constexpr float CharacterCameraDistance = 800.f;
constexpr float CharacterCameraHeight = 260.f;
constexpr float CharacterCameraPitch = -84.f;

// The row of the characters: the others stand beside the one in the middle, the outer ones a little closer to the camera.
constexpr float SlotSpacing = 1.7f * TERRAIN_SCALE;
constexpr float ArcDepthPerStep[] = {0.f, 0.2f * TERRAIN_SCALE, 0.6f * TERRAIN_SCALE};
constexpr int SlotCount = 5;
constexpr int MiddleSlot = SlotCount / 2;

// The steps of the debug camera per frame; Shift multiplies them.
constexpr float DebugMoveStep = 10.f;
constexpr float DebugTurnStep = 0.5f;
constexpr float DebugFastFactor = 5.f;

std::optional<CameraPose> g_loginPose;
std::optional<CameraPose> g_characterPose;

void GetDirection(float yaw, float& x, float& y)
{
    x = sinf(yaw * DegreesToRadians);
    y = cosf(yaw * DegreesToRadians);
}

CameraPose CreateLoginPose()
{
    CameraPose pose;
    pose.x = LoginCameraX;
    pose.y = LoginCameraY;
    pose.z = RequestTerrainHeight(LoginCameraX, LoginCameraY) + LoginCameraHeight;
    pose.pitch = LoginCameraPitch;
    pose.yaw = atan2f(LoginCastleX - LoginCameraX, LoginCastleY - LoginCameraY) / DegreesToRadians;
    return pose;
}

CameraPose CreateCharacterPose()
{
    float viewX = 0.f;
    float viewY = 0.f;
    GetDirection(CharacterViewYaw, viewX, viewY);
    CameraPose pose;
    pose.x = MiddleX - viewX * CharacterCameraDistance;
    pose.y = MiddleY - viewY * CharacterCameraDistance;
    pose.z = RequestTerrainHeight(MiddleX, MiddleY) + CharacterCameraHeight;
    pose.pitch = CharacterCameraPitch;
    pose.yaw = CharacterViewYaw;
    return pose;
}

void ToArrays(const CameraPose& pose, float position[3], float angle[3])
{
    position[0] = pose.x;
    position[1] = pose.y;
    position[2] = pose.z;
    angle[0] = pose.pitch;
    angle[1] = 0.f;
    angle[2] = pose.yaw;
}

CameraPose* GetCurrentPose()
{
    if (gMapManager.WorldActive == WD_55LOGINSCENE)
    {
        return g_loginPose ? &*g_loginPose : nullptr;
    }

    if (gMapManager.WorldActive == WD_54CHARACTERSCENE)
    {
        return g_characterPose ? &*g_characterPose : nullptr;
    }

    return nullptr;
}

bool IsDebugEnabled()
{
    return GameConfig::GetInstance().GetClassicSceneCameraDebug();
}

float Held(int key, float step)
{
    return mu::ui::window::IsRepeat(key) || mu::ui::window::IsPress(key) ? step : 0.f;
}
} // namespace

bool IsEnabled()
{
    return GameConfig::GetInstance().GetClassicLoginScene();
}

void ResetCameras()
{
    g_loginPose.reset();
    g_characterPose.reset();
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
    GetDirection(CharacterViewYaw, viewX, viewY);
    const float rightX = viewY;
    const float rightY = -viewX;

    const int step = slot - MiddleSlot;
    const float depth = ArcDepthPerStep[step < 0 ? -step : step];
    x = MiddleX + rightX * step * SlotSpacing - viewX * depth;
    y = MiddleY + rightY * step * SlotSpacing - viewY * depth;

    const float cameraX = MiddleX - viewX * CharacterCameraDistance;
    const float cameraY = MiddleY - viewY * CharacterCameraDistance;
    angle = GetFacingAngle(x, y, cameraX, cameraY);
    return true;
}

void GetLoginCamera(float position[3], float angle[3])
{
    if (!g_loginPose)
    {
        g_loginPose = CreateLoginPose();
    }

    ToArrays(*g_loginPose, position, angle);
}

void GetCharacterSceneCamera(float position[3], float angle[3])
{
    if (!g_characterPose)
    {
        g_characterPose = CreateCharacterPose();
    }

    ToArrays(*g_characterPose, position, angle);
}

void UpdateDebugCamera()
{
    CameraPose* pose = GetCurrentPose();
    if (!IsDebugEnabled() || pose == nullptr)
    {
        return;
    }

    const float factor = mu::ui::window::IsRepeat(VK_SHIFT) ? DebugFastFactor : 1.f;
    const float move = DebugMoveStep * factor;
    const float turn = DebugTurnStep * factor;

    pose->yaw += Held('E', turn) - Held('Q', turn);
    pose->pitch += Held('X', turn) - Held('Z', turn);

    float forwardX = 0.f;
    float forwardY = 0.f;
    GetDirection(pose->yaw, forwardX, forwardY);
    const float forward = Held('W', move) - Held('S', move);
    const float right = Held('D', move) - Held('A', move);
    pose->x += forwardX * forward + forwardY * right;
    pose->y += forwardY * forward - forwardX * right;
    pose->z += Held('R', move) - Held('F', move);

    if (mu::ui::window::IsPress('P'))
    {
        g_ErrorReport.Write(L"> Classic scene camera (world %d): x=%.1f y=%.1f z=%.1f pitch=%.1f yaw=%.1f\r\n",
                            gMapManager.WorldActive, pose->x, pose->y, pose->z, pose->pitch, pose->yaw);
    }
}

void RenderDebugCameraText()
{
    const CameraPose* pose = GetCurrentPose();
    if (!IsDebugEnabled() || pose == nullptr)
    {
        return;
    }

    wchar_t text[160];
    mu_swprintf_s(text, std::size(text), L"Camera x=%.0f y=%.0f z=%.0f pitch=%.1f yaw=%.1f  (tile %.1f, %.1f)", pose->x,
             pose->y, pose->z, pose->pitch, pose->yaw, pose->x / TERRAIN_SCALE, pose->y / TERRAIN_SCALE);
    g_pRenderText->RenderText(10, 10, text);
    g_pRenderText->RenderText(10, 22, L"W/S A/D R/F move, Q/E turn, Z/X look, Shift fast, P log");
}
} // namespace Scenes::Classic
