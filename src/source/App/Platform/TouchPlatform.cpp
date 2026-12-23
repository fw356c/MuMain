#include "stdafx.h"
#include "App/Platform/TouchPlatform.h"

#include "Camera/CameraManager.h"
#include "Core/Input/TouchInput.h"
#include "Engine/Object/ZzzInterface.h"
#include "UI/Inventory/Touch/ItemPopover.h"

namespace App::Platform::Touch
{
namespace
{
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

// Over an item a hold only shows what it is: a tap offers its actions (UI/Inventory/Touch/ItemPopover.h).
bool HoldRightClicks()
{
    return UI::Inventory::Touch::HoldRightClicksAtPointer();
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
    Core::Input::Touch::Enable(window, platform);
}

void Stop()
{
    Core::Input::Touch::Disable();
}
} // namespace App::Platform::Touch
