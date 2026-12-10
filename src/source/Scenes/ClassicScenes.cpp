#include "stdafx.h"

#include "Scenes/ClassicScenes.h"

#include "Core/Content/ContentStore.h"
#include "Core/Utilities/Log/ErrorReport.h"
#include "Data/GameConfig/GameConfig.h"
#include "Render/Terrain/ZzzLodTerrain.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "Render/Textures/ZzzTexture.h"
#include "Render/Text/CUIRenderText.h"
#include "UI/Core/WindowCommon.h"
#include "World/MapInfra/MapManager.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cwchar>
#include <string>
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

// ---- The login scene of world 56, solved by comparing the rendered scene with screenshots of the 1.02c client: the
// cliff's rock at the left edge with the Dark Lord on a ledge before it, the castle's gargoyle tower at the right and the
// whirlpool above it. The camera stands still, as in that client.
constexpr CameraPose LoginCamera = {13043.f, 12326.f, 680.f, -95.5f, -35.f};

// ---- The character scene of world 55, as the 1.02c client shows it: two winged statues, at (120.3, 159.3) and
// (125.8, 159.1), with the glowing cascade at (118.7, 162.0) behind and between them. The characters stand in a row
// in front of the statues, the middle one at (MiddleX, MiddleY), facing the camera.
constexpr float MiddleX = 129.3f * TERRAIN_SCALE;
constexpr float MiddleY = 154.7f * TERRAIN_SCALE;
constexpr float CharacterViewYaw = -53.f;

// The camera, solved from where the original client shows the towers, the statues, the cascade and the torch.
constexpr CameraPose CharacterCamera = {14113.f, 14647.f, 590.f, -84.f, -53.1f};

// The row of the characters: the others stand beside the one in the middle, the outer ones a little closer to the camera.
constexpr float SlotSpacing = 1.6f * TERRAIN_SCALE;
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

// ---- The sky behind the scenes: two halves, the left and the right, each a texture (BITMAP_LOG_IN + 9 and + 10, free
// in both scenes, whose data are released when the scene ends).
struct BackdropFiles
{
    const wchar_t* left;
    const wchar_t* right;
};

constexpr BackdropFiles LoginBackdrops[] = {
    {L"Logo\\Classic\\LoginSky01.jpg", L"Logo\\Classic\\LoginSky02.jpg"},
    {L"Logo\\Login_Back01.jpg", L"Logo\\Login_Back02.jpg"},
};
constexpr BackdropFiles CharacterBackdrops[] = {
    {L"Logo\\Classic\\CharacterSky01.jpg", L"Logo\\Classic\\CharacterSky02.jpg"},
};
constexpr int BackdropLeftTexture = BITMAP_LOG_IN + 9;
constexpr int BackdropRightTexture = BITMAP_LOG_IN + 10;
// As in the original client, where the 640 x 320 picture covered the top 320 of the 430 rows of the world's view: the
// picture covers this share of the window's height, at its own shape (twice as wide as high), cut at the sides when the
// window is wider, stretched to the window's width when it is narrower.
constexpr float BackdropHeightShare = 320.f / 430.f;
constexpr float BackdropWidthPerHeight = 2.f;

int g_backdropWorld = -1;

// ---- The login scene as one picture (BITMAP_LOG_IN + 18 and + 19).
constexpr const wchar_t* LoginPictureLeft = L"Logo\\Classic\\LoginScene01.jpg";
constexpr const wchar_t* LoginPictureRight = L"Logo\\Classic\\LoginScene02.jpg";
constexpr int LoginPictureLeftTexture = BITMAP_LOG_IN + 18;
constexpr int LoginPictureRightTexture = BITMAP_LOG_IN + 19;
// The picture's shape: the 1024 x 688 of the season 2 client's view of the world.
constexpr float LoginPictureWidthPerHeight = 1024.f / 688.f;
// The share of what a wider window cuts of the picture's height that it cuts at the top: half, as the 3D view.
constexpr float LoginPictureTopCutShare = 0.5f;
bool g_loginPicture = false;

// Whether the packed file of a texture path ("Logo\\X.jpg" is Data\\Logo\\X.OZJ) is there.
bool TextureFileExists(const wchar_t* path)
{
    std::wstring packed = L"Data\\";
    packed += path;
    const std::size_t dot = packed.find_last_of(L'.');
    if (dot != std::wstring::npos)
    {
        packed.resize(dot);
    }
    packed += L".OZJ";
    return static_cast<bool>(Content::OpenIO(packed));
}

std::optional<CameraPose> g_loginPose;
std::optional<CameraPose> g_characterPose;

void GetDirection(float yaw, float& x, float& y)
{
    x = sinf(yaw * DegreesToRadians);
    y = cosf(yaw * DegreesToRadians);
}

// A camera "x,y,z,pitch,yaw" from config.ini, else the built-in one.
CameraPose ParsePose(const std::wstring& text, const CameraPose& fallback)
{
    CameraPose pose;
    if (std::swscanf(text.c_str(), L"%f,%f,%f,%f,%f", &pose.x, &pose.y, &pose.z, &pose.pitch, &pose.yaw) == 5)
    {
        return pose;
    }

    return fallback;
}

CameraPose CreateLoginPose()
{
    return ParsePose(GameConfig::GetInstance().GetClassicLoginCamera(), LoginCamera);
}

CameraPose CreateCharacterPose()
{
    return ParsePose(GameConfig::GetInstance().GetClassicCharacterCamera(), CharacterCamera);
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

float GetFieldOfView(bool keepHorizontal)
{
    constexpr float FieldOfView = 35.f;
    constexpr float ReferenceAspect = 640.f / 430.f;
    const float aspect = OpenglWindowHeight > 0 ? static_cast<float>(OpenglWindowWidth) / OpenglWindowHeight
                                                : ReferenceAspect;
    if (aspect >= ReferenceAspect && !keepHorizontal)
    {
        return FieldOfView;
    }

    const float halfHorizontal = atanf(tanf(FieldOfView * 0.5f * DegreesToRadians) * ReferenceAspect);
    return 2.f * atanf(tanf(halfHorizontal) / aspect) / DegreesToRadians;
}

float GetCoverFieldOfView(float fieldOfView)
{
    constexpr float ReferenceAspect = 640.f / 430.f;
    const float aspect = OpenglWindowHeight > 0 ? static_cast<float>(OpenglWindowWidth) / OpenglWindowHeight
                                                : ReferenceAspect;
    if (aspect <= ReferenceAspect)
    {
        return fieldOfView;
    }

    const float halfHorizontal = atanf(tanf(fieldOfView * 0.5f * DegreesToRadians) * ReferenceAspect);
    return 2.f * atanf(tanf(halfHorizontal) / aspect) / DegreesToRadians;
}

void LoadBackdrop()
{
    g_backdropWorld = -1;
    g_loginPicture = false;
    if (gMapManager.WorldActive == WD_55LOGINSCENE && TextureFileExists(LoginPictureLeft)
        && TextureFileExists(LoginPictureRight)
        && LoadBitmap(LoginPictureLeft, LoginPictureLeftTexture, GL_LINEAR, GL_CLAMP_TO_EDGE, false)
        && LoadBitmap(LoginPictureRight, LoginPictureRightTexture, GL_LINEAR, GL_CLAMP_TO_EDGE, false))
    {
        g_loginPicture = true;
        g_ErrorReport.Write(L"> Classic login scene picture: %ls, %ls\r\n", LoginPictureLeft, LoginPictureRight);
    }

    const int world = gMapManager.WorldActive;
    const BackdropFiles* first = nullptr;
    const BackdropFiles* last = nullptr;
    if (world == WD_55LOGINSCENE)
    {
        first = std::begin(LoginBackdrops);
        last = std::end(LoginBackdrops);
    }
    else if (world == WD_54CHARACTERSCENE)
    {
        first = std::begin(CharacterBackdrops);
        last = std::end(CharacterBackdrops);
    }

    for (const BackdropFiles* files = first; files != last; ++files)
    {
        if (!TextureFileExists(files->left) || !TextureFileExists(files->right))
        {
            continue;
        }

        if (LoadBitmap(files->left, BackdropLeftTexture, GL_LINEAR, GL_CLAMP_TO_EDGE, false)
            && LoadBitmap(files->right, BackdropRightTexture, GL_LINEAR, GL_CLAMP_TO_EDGE, false))
        {
            g_backdropWorld = world;
            g_ErrorReport.Write(L"> Classic scene sky: %ls, %ls\r\n", files->left, files->right);
        }
        return;
    }
}

void RenderBackdrop()
{
    if (g_backdropWorld < 0 || g_backdropWorld != gMapManager.WorldActive || WindowWidth == 0)
    {
        return;
    }

    const float windowWidth = static_cast<float>(WindowWidth);
    const float height = static_cast<float>(WindowHeight) * BackdropHeightShare;
    const float pictureWidth = std::max(height * BackdropWidthPerHeight, windowWidth);
    // The picture's left edge, left of the window when the picture is wider: its middle stays in the window's middle.
    const float left = (windowWidth - pictureWidth) * 0.5f;
    const float halfWidth = pictureWidth * 0.5f;
    BeginBitmap();
    RenderBitmap(BackdropLeftTexture, left, 0.f, halfWidth, height, 0.f, 0.f, 1.f, 1.f, false, false);
    RenderBitmap(BackdropRightTexture, left + halfWidth, 0.f, halfWidth, height, 0.f, 0.f, 1.f, 1.f, false, false);
    EndBitmap();
}

bool HasLoginPicture()
{
    return g_loginPicture && gMapManager.WorldActive == WD_55LOGINSCENE;
}

void RenderLoginPicture()
{
    if (!HasLoginPicture() || WindowWidth == 0 || WindowHeight == 0)
    {
        return;
    }

    // The picture covers the whole window at its own shape, cut at the sides of a narrower window and at the top and
    // bottom of a wider one, its middle in the window's middle, as the 3D world drawn over it (GetLoginPictureFieldOfView).
    const float windowWidth = static_cast<float>(WindowWidth);
    const float windowHeight = static_cast<float>(WindowHeight);
    float width = windowWidth;
    float height = width / LoginPictureWidthPerHeight;
    if (height < windowHeight)
    {
        height = windowHeight;
        width = height * LoginPictureWidthPerHeight;
    }
    const float left = (windowWidth - width) * 0.5f;
    const float top = (windowHeight - height) * LoginPictureTopCutShare;
    const float halfWidth = width * 0.5f;
    BeginBitmap();
    RenderBitmap(LoginPictureLeftTexture, left, top, halfWidth, height, 0.f, 0.f, 1.f, 1.f, false, false);
    RenderBitmap(LoginPictureRightTexture, left + halfWidth, top, halfWidth, height, 0.f, 0.f, 1.f, 1.f, false, false);
    EndBitmap();
}

bool IsDrawnOverLoginPicture(int type)
{
    // The scene's whirlpools (90, 86) and meteor fall (89), and the dragon its load adds.
    return type == 90 || type == 86 || type == 89 || type == MODEL_DRAGON;
}

float GetLoginPictureFieldOfView()
{
    // The picture shows the 1024 x 688 view of the world over a 35 degree vertical field of view; as the window covers
    // it (RenderLoginPicture), the window's height shows this share of the picture's height.
    if (WindowWidth == 0 || WindowHeight == 0)
    {
        return 35.f;
    }
    const float windowWidth = static_cast<float>(WindowWidth);
    const float windowHeight = static_cast<float>(WindowHeight);
    const float pictureHeight = std::max(windowWidth / LoginPictureWidthPerHeight, windowHeight);
    const float halfVertical = atanf(tanf(17.5f * DegreesToRadians) * windowHeight / pictureHeight);
    return 2.f * halfVertical / DegreesToRadians;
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
