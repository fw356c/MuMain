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
#include <iterator>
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

// ---- The login scene of world 56: the camera as framed in the game with [LOGIN] ClassicSceneCameraDebug=1 to match
// the 1.02c client.
constexpr CameraPose LoginCamera = {12368.f, 12326.f, 969.f, -93.f, -23.7f};

// ---- The character scene of world 55, as the 1.02c client shows it: two winged statues, at (120.3, 159.3) and
// (125.8, 159.1), with the glowing cascade at (118.7, 162.0) behind and between them. The characters stand in a row
// in front of the statues, the middle one at (MiddleX, MiddleY), facing the camera.
constexpr float MiddleX = 125.15f * TERRAIN_SCALE;
constexpr float MiddleY = 157.85f * TERRAIN_SCALE;
constexpr float CharacterViewYaw = -57.f;

// The camera, as framed in the game with [LOGIN] ClassicSceneCameraDebug=1 to match the 1.02c client.
constexpr CameraPose CharacterCamera = {14823.f, 14245.f, 905.f, -79.5f, -57.5f};

// The row of the characters: the others stand beside the one in the middle, the outer ones a little closer to the camera.
constexpr float SlotSpacing = 1.7f * TERRAIN_SCALE;
constexpr float ArcDepthPerStep[] = {0.f, 0.2f * TERRAIN_SCALE, 0.6f * TERRAIN_SCALE};
constexpr int SlotCount = 5;

// The size of each class in season 2, by the base class: wizard, knight, elf, magic gladiator, dark lord, summoner,
// rage fighter (the season 2 preset of a custom main's CustomSwitchCharacter.txt).
constexpr float CharacterScales[] = {0.93f, 0.93f, 0.86f, 0.94f, 0.92f, 0.89f, 1.03f};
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
    return LoginCamera;
}

CameraPose CreateCharacterPose()
{
    return CharacterCamera;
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

    angle = GetFacingAngle(x, y, CharacterCamera.x, CharacterCamera.y);
    return true;
}

std::optional<float> GetCharacterScale(int baseClass)
{
    if (gMapManager.WorldActive != WD_54CHARACTERSCENE || baseClass < 0
        || baseClass >= static_cast<int>(std::size(CharacterScales)))
    {
        return std::nullopt;
    }

    return CharacterScales[baseClass];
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
