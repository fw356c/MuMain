#include "stdafx.h"
#include "App/Platform/TouchPlatform.h"

#include "Camera/CameraManager.h"
#include "Core/Input/TouchInput.h"
#include "Core/Input/TouchTalkLog.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInterface.h"
#include "GameLogic/Automation/QuickAttack.h"
#include "UI/HUD/Touch/PlayerMenu.h"
#include "UI/Inventory/Touch/ItemPopover.h"

extern int MouseUpdateTime;
extern int MouseUpdateTimeMax;

namespace App::Platform::Touch
{
namespace
{
// The monster number of the character at `index`, or -1.
int MonsterNumberAt(int index)
{
    return index >= 0 && index < MAX_CHARACTERS_CLIENT ? static_cast<int>(CharactersClient[index].MonsterIndex) : -1;
}

void Zoom(int steps)
{
    CameraManager::Instance().AddGestureZoom(steps);
}

// The original camera follows the hero at a fixed angle; a twist switches to the orbiting one (F9).
void Orbit(float yawDegrees, float pitchDegrees)
{
    CameraManager& cameras = CameraManager::Instance();
    if (cameras.GetCurrentMode() != CameraMode::Orbital)
        cameras.SetCameraMode(CameraMode::Orbital);
    cameras.AddGestureOrbit(yawDegrees, pitchDegrees);
}

// Back to the original camera at its default distance (F11, then F9 back).
void ResetCamera()
{
    CameraManager& cameras = CameraManager::Instance();
    cameras.SetCameraMode(CameraMode::Default);
    cameras.ResetActiveView();
}

// The picking of this frame found a character under the pointer.
bool PointerOverCharacter()
{
    return SelectedCharacter >= 0;
}

// The player a hold opens the menu of, seen under the pointer while the finger held still: the menu opens for them
// even if they stepped away from under the finger meanwhile.
int g_heldPlayer = -1;

// The character under the pointer is another player whose menu a hold opens (UI/HUD/Touch/PlayerMenu.h).
bool PointerOverPlayer()
{
    if (!UI::Touch::OffersPlayerMenu(SelectedCharacter))
        return false;
    g_heldPlayer = SelectedCharacter;
    return true;
}

void HoldOnPlayer()
{
    UI::Touch::OpenPlayerMenu(g_heldPlayer);
    g_heldPlayer = -1;
}

// A tap on the world picks the player under it as the attack button's target (or picks none), and ends a walk to a
// player for a command.
void WorldPressed()
{
    Core::Input::Touch::LogNpcTalk(
        "World press at ({}, {}): NPC {} (number {}), character {}, item {}, click wait {}/{}", MouseX, MouseY,
        SelectedNpc, MonsterNumberAt(SelectedNpc), SelectedCharacter, SelectedItem, MouseUpdateTime,
        MouseUpdateTimeMax);
    const bool onPlayer = SelectedCharacter >= 0 && SelectedCharacter < MAX_CHARACTERS_CLIENT &&
                          CharactersClient[SelectedCharacter].Object.Kind == KIND_PLAYER &&
                          &CharactersClient[SelectedCharacter] != Hero;
    GameLogic::Automation::SetPickedPlayer(onPlayer ? CharactersClient[SelectedCharacter].Key : -1);
    g_heldPlayer = -1;
    UI::Touch::OnWorldPressed();
}

// Over an item a hold only shows what it is: a tap offers its actions (UI/Inventory/Touch/ItemPopover.h).
bool HoldRightClicks()
{
    return UI::Inventory::Touch::HoldRightClicksAtPointer();
}

// While an item is being placed a resting finger drops it where it lifts (UI/Inventory/Touch/ItemPopover.h).
bool HoldInspects()
{
    return UI::Inventory::Touch::HoldInspectsAtPointer();
}
} // namespace

void Start(SDL_Window* window, void (*deliver)(SDL_Event& event))
{
    Core::Input::Touch::Platform platform;
    platform.deliver = deliver;
    platform.zoom = Zoom;
    platform.orbit = Orbit;
    platform.resetCamera = ResetCamera;
    platform.pointerOverCharacter = PointerOverCharacter;
    platform.holdRightClicks = HoldRightClicks;
    platform.holdInspects = HoldInspects;
    platform.pointerOverPlayer = PointerOverPlayer;
    platform.holdOnPlayer = HoldOnPlayer;
    platform.worldPressed = WorldPressed;
    Core::Input::Touch::Enable(window, platform);
}

void Stop()
{
    Core::Input::Touch::Disable();
}
} // namespace App::Platform::Touch
