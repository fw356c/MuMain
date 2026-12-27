#include "stdafx.h"
#include "UI/HUD/Touch/TouchActions.h"

#include "Audio/DSPlaySound.h"
#include "Camera/CameraManager.h"
#include "Core/Input/TouchInput.h"
#include "Data/GameData/CameraData/PlayerZoom.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInfomation.h"
#include "GameLogic/Automation/Attack.h"
#include "GameLogic/Automation/QuickAttack.h"
#include "I18N/All.h"
#include "MUHelper/MuHelper.h"
#include "UI/Events/RouletteWindow.h"
#include "UI/Inventory/ItemBankWindow.h"
#include "UI/HUD/ChatLogWindow.h"
#include "UI/Character/NameWindow.h"
#include "UI/Core/WindowSystem.h"
#include "UI/HUD/SkillList.h"
#include "GameLogic/Skills/SkillRoles.h"
#include "Render/Textures/ZzzOpenglUtil.h"

#include <chrono>
#include <optional>

namespace UI::Touch::Actions
{
namespace
{
using Clock = std::chrono::steady_clock;
using GameLogic::Automation::QuickAttackResult;

// How often a held attack takes its next step; the automation itself waits for walks and swings.
constexpr auto RepeatInterval = std::chrono::milliseconds(100);

struct HeldAttack
{
    std::optional<TouchControl> control;
    Clock::time_point nextStep{};
    // A buff or heal is cast once at the hero per press, not repeated.
    bool supportCastDone = false;
};

HeldAttack g_held;

// The main scene's windows exist and the hero is in the world.
bool InWorld()
{
    return SceneFlag == MAIN_SCENE && Hero != nullptr && g_pSkillList != nullptr && g_pNameWindow != nullptr;
}

ActionSkillType CurrentSkill()
{
    if (CharacterAttribute->SkillNumber <= 0)
        return AT_SKILL_UNDEFINED;
    return static_cast<ActionSkillType>(CharacterAttribute->Skill[Hero->CurrentSkill]);
}

bool IsSupportSkill(ActionSkillType skill)
{
    return skill > AT_SKILL_UNDEFINED && !GameLogic::Skills::Roles::IsAttack(skill);
}

void StepHeldAttack()
{
    const ActionSkillType skill = CurrentSkill();
    if (!IsSupportSkill(skill))
    {
        GameLogic::Automation::QuickAttackStep(skill);
        return;
    }
    if (g_held.supportCastDone)
        return;
    const QuickAttackResult result = GameLogic::Automation::CastAtSelf(skill);
    g_held.supportCastDone = result != QuickAttackResult::Working;
}

void StartHeldAttack(TouchControl control)
{
    const int hotKey = SkillHotKeyOf(control);
    if (hotKey > 0 && !g_pSkillList->SelectHotKeySkill(hotKey))
        return;
    g_held = {control, Clock::now(), false};
    StepHeldAttack();
    g_held.nextStep = Clock::now() + RepeatInterval;
}

// The Q/W/E/R keys of the item slots, as CItemHotKey reads them.
constexpr int PotionKeys[PotionControlCount] = {'Q', 'W', 'E', 'R'};

// The key the PC player presses for a control, or 0 for a control that is not a key.
int KeyOf(TouchControl control)
{
    if (const int slot = PotionSlotOf(control); slot >= 0)
        return PotionKeys[slot];
    switch (control)
    {
    case TouchControl::Pick:
        return VK_SPACE;
    case TouchControl::Inventory:
        return 'V';
    case TouchControl::Character:
    case TouchControl::Portrait:
        return 'C';
    case TouchControl::Map:
        return VK_TAB;
    case TouchControl::Move:
        return 'M';
    case TouchControl::Party:
        return 'P';
    case TouchControl::Guild:
        return 'G';
    case TouchControl::Friends:
        return 'F';
    case TouchControl::Quests:
        return 'T';
    case TouchControl::HelperConfig:
        return 'Z';
    case TouchControl::Shop:
        return 'X';
    case TouchControl::Back:
        return VK_ESCAPE;
    case TouchControl::Menu:
        return VK_ESCAPE;
    default:
        return 0;
    }
}

// The Auto button starts or stops the helper as Home does. In a safe zone the helper does not
// start and says nothing (CMuHelper::TriggerStart), so a tap there says why nothing happens.
void ToggleHelper()
{
    if (Hero->SafeZone && !MUHelper::g_MuHelper.IsActive())
    {
        g_pSystemLogBox->AddText(I18N::Game::OfficialMUHelperOnlyRunsInFiled, mu::ui::window::TYPE_ERROR_MESSAGE);
        return;
    }
    // An attack the helper started would go on without it.
    GameLogic::Automation::ReleaseAutoAttack();
    Core::Input::Touch::PressKey(VK_HOME);
}

// The chat button opens the chat line as Enter does, and closes it when it is open.
void ToggleChat()
{
    if (g_pNewUISystem->IsVisible(mu::ui::window::INTERFACE_CHATINPUTBOX))
    {
        g_pNewUISystem->Hide(mu::ui::window::INTERFACE_CHATINPUTBOX);
        return;
    }
    Core::Input::Touch::PressKey(VK_RETURN);
}

// The chat commands window, as the command window's (D) Special commands button opened it: O opens it only once the
// server listed its commands, and says nothing otherwise.
void ToggleChatCommands()
{
    g_pNewUISystem->Toggle(mu::ui::window::INTERFACE_COMMAND_LIST);
    PlayBuffer(SOUND_CLICK01);
}

// Back to the original camera at its default distance.
void ResetCamera()
{
    CameraManager& cameras = CameraManager::Instance();
    cameras.SetCameraMode(CameraMode::Default);
    cameras.ResetActiveView();
}

// The Camera button: back to the starting view when the camera was moved, and from the starting
// view out to the widest one, so that every tap shows.
void ToggleCameraView()
{
    CameraManager& cameras = CameraManager::Instance();
    const bool atStartingView =
        cameras.GetCurrentMode() == CameraMode::Default && g_shCameraLevel == Data::CameraData::DefaultZoomLevel;
    if (!atStartingView)
    {
        ResetCamera();
        return;
    }
    // Zooming out is negative; the ladder stops at its widest rung.
    cameras.AddGestureZoom(-Data::CameraData::ZoomLevelCount);
}
} // namespace

void Press(TouchControl control)
{
    if (!InWorld())
        return;
    if (RepeatsWhileHeld(control))
    {
        StartHeldAttack(control);
        return;
    }
    if (const int key = KeyOf(control); key != 0)
    {
        Core::Input::Touch::PressKey(key);
        return;
    }
    switch (control)
    {
    case TouchControl::Names:
        g_pNameWindow->ToggleItemNames();
        break;
    case TouchControl::Roulette:
        UI::Roulette::RequestOpen();
        break;
    case TouchControl::JewelBank:
        UI::JewelBank::Toggle();
        break;
    case TouchControl::Camera:
        ToggleCameraView();
        break;
    case TouchControl::ChatCommands:
        ToggleChatCommands();
        break;
    case TouchControl::Chat:
        ToggleChat();
        break;
    case TouchControl::Auto:
        ToggleHelper();
        break;
    default:
        break;
    }
}

void Release(TouchControl control)
{
    if (g_held.control == control)
        g_held = {};
}

void Tick()
{
    if (!g_held.control)
        return;
    if (!InWorld())
    {
        g_held = {};
        return;
    }
    const Clock::time_point now = Clock::now();
    if (now < g_held.nextStep)
        return;
    g_held.nextStep = now + RepeatInterval;
    StepHeldAttack();
}

void ReleaseAll()
{
    g_held = {};
}
} // namespace UI::Touch::Actions
