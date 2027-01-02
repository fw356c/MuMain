#include "stdafx.h"
#include "GameLogic/Automation/StickWalk.h"

#include "Camera/CameraProjection.h"
#include "Camera/CameraState.h"
#include "Core/Input/TouchTalkLog.h"
#include "Engine/Object/ZzzCharacter.h"
#include "GameLogic/Automation/Attack.h"
#include "GameLogic/Automation/Movement.h"
#include "GameLogic/Automation/StickSteering.h"
#include "GameLogic/Automation/StuckWatch.h"

#include <chrono>
#include <optional>

extern int LoadingWorld;

namespace GameLogic::Automation
{
namespace
{
using Clock = std::chrono::steady_clock;

// The least time between two path plans, so a stick that wobbles doesn't flood the server.
constexpr auto PlanInterval = std::chrono::milliseconds(120);
// The largest tile index of the 256x256 terrain.
constexpr int LastTile = 255;

struct StickWalk
{
    bool active = false;
    PlaneVector direction;
    int targetX = 0;
    int targetY = 0;
    Clock::time_point nextPlan{};
};

StickWalk g_walk;
StuckWatch g_stuckWatch;

// Writes what could hold the hero when the stick does not move it: everything CanStartWalk (Movement.cpp) and MoveHero
// (ZzzInterface.cpp) wait for.
void LogWhenStuck(Clock::time_point now)
{
    OBJECT& object = Hero->Object;
    if (!g_stuckWatch.IsReportDue(object.Position[0], object.Position[1], now))
        return;
    const BMD& model = Models[object.Type];
    const bool knownAction = object.CurrentAction < model.NumActions;
    Core::Input::Touch::LogNpcTalk(
        "Stick held, hero does not move for {} ms: at ({}, {}), action {} frame {:.2f} speed {:.3f} keys {}, skill {}, "
        "swing {}, stun {}, sleep {}, frozen {}, dead {}, live {}, teleport {}, slide {:.1f}, walking {} step {}/{}, "
        "loading {}",
        g_stuckWatch.StandingFor(now).count(), Hero->PositionX, Hero->PositionY, object.CurrentAction,
        object.AnimationFrame, knownAction ? model.Actions[object.CurrentAction].PlaySpeed : -1.f,
        knownAction ? static_cast<int>(model.Actions[object.CurrentAction].NumAnimationKeys) : -1,
        static_cast<int>(Hero->Skill), IsSwingInProgress(),
        static_cast<bool>(g_isCharacterBuff((&object), eDeBuff_Stun)),
        static_cast<bool>(g_isCharacterBuff((&object), eDeBuff_Sleep)),
        static_cast<bool>(g_isCharacterBuff((&object), eDeBuff_Harden)), static_cast<float>(Hero->Dead),
        static_cast<bool>(object.Live), static_cast<int>(object.Teleport), Hero->JumpTime,
        static_cast<bool>(Hero->Movement), static_cast<int>(Hero->Path.CurrentPath),
        static_cast<int>(Hero->Path.PathNum), LoadingWorld);
}

// Where one world unit along the ground's x and y moves on the screen round the hero, in window
// pixels: the camera's view of the ground there.
bool GroundViewAtHero(PlaneVector& perGroundX, PlaneVector& perGroundY)
{
    const vec3_t& at = Hero->Object.Position;
    vec3_t alongX = {at[0] + TERRAIN_SCALE, at[1], at[2]};
    vec3_t alongY = {at[0], at[1] + TERRAIN_SCALE, at[2]};
    float heroX = 0.f, heroY = 0.f, xX = 0.f, xY = 0.f, yX = 0.f, yY = 0.f;
    if (!CameraProjection::WorldToWindowPixel(g_Camera, at, &heroX, &heroY) ||
        !CameraProjection::WorldToWindowPixel(g_Camera, alongX, &xX, &xY) ||
        !CameraProjection::WorldToWindowPixel(g_Camera, alongY, &yX, &yY))
        return false;
    perGroundX = {(xX - heroX) / TERRAIN_SCALE, (xY - heroY) / TERRAIN_SCALE};
    perGroundY = {(yX - heroX) / TERRAIN_SCALE, (yY - heroY) / TERRAIN_SCALE};
    return true;
}

int ClampedTile(int tile)
{
    return std::clamp(tile, 0, LastTile);
}

// The tile StickLookAheadTiles ahead, or the nearest one short of it the path finder can reach
// (a wall ahead), as the target of the walk.
bool ChooseTarget(PlaneVector groundDirection)
{
    for (float tiles = StickLookAheadTiles; tiles >= 1.f; tiles -= 1.f)
    {
        const TileStep step = TilesAhead(groundDirection, tiles);
        const int tileX = ClampedTile(Hero->PositionX + step.dx);
        const int tileY = ClampedTile(Hero->PositionY + step.dy);
        if (SteerTowards(tileX, tileY) != MoveResult::NoPath)
        {
            g_walk.targetX = tileX;
            g_walk.targetY = tileY;
            return true;
        }
    }
    return false;
}
} // namespace

void SteerAlongScreen(float screenX, float screenY)
{
    if (Hero == nullptr)
        return;
    // The player walks away: a repeated attack would start its next swing before the first step.
    ReleaseAutoAttack();
    const Clock::time_point now = Clock::now();
    LogWhenStuck(now);
    if (g_walk.active && now < g_walk.nextPlan)
        return;

    PlaneVector perGroundX, perGroundY;
    if (!GroundViewAtHero(perGroundX, perGroundY))
        return;
    const std::optional<PlaneVector> ground = GroundDirectionFor({screenX, screenY}, perGroundX, perGroundY);
    if (!ground)
        return;

    const TileStep stepsLeft{g_walk.targetX - Hero->PositionX, g_walk.targetY - Hero->PositionY};
    if (g_walk.active && KeepsStickTarget(g_walk.direction, *ground, stepsLeft))
    {
        SteerTowards(g_walk.targetX, g_walk.targetY);
        return;
    }
    g_walk.active = true;
    g_walk.direction = *ground;
    g_walk.nextPlan = now + PlanInterval;
    ChooseTarget(*ground);
}

void StopSteering()
{
    g_stuckWatch.Reset();
    if (!g_walk.active)
        return;
    g_walk = {};
    StopWalking();
}
} // namespace GameLogic::Automation
