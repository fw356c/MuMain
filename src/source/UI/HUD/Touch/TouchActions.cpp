#include "stdafx.h"
#include "UI/HUD/Touch/TouchActions.h"

#include "Audio/DSPlaySound.h"
#include "Camera/CameraManager.h"
#include "Core/Input/TouchInput.h"
#include "Data/GameData/CameraData/PlayerZoom.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInfomation.h"
#include "GameLogic/Automation/Attack.h"
#include "GameLogic/Automation/ComboSequence.h"
#include "GameLogic/Automation/QuickAttack.h"
#include "GameLogic/Items/ItemCategories.h"
#include "I18N/All.h"
#include "MUHelper/MuHelper.h"
#include "UI/Events/RouletteWindow.h"
#include "UI/Inventory/ItemBankWindow.h"
#include "UI/HUD/ChatLogWindow.h"
#include "UI/Character/NameWindow.h"
#include "UI/Core/WindowSystem.h"
#include "UI/HUD/MainFrameWindow.h"
#include "UI/HUD/SkillList.h"
#include "UI/HUD/Touch/TouchCombo.h"
#include "UI/HUD/Touch/TouchFeedback.h"
#include "GameLogic/Skills/SkillRoles.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "World/MapInfra/MapManager.h"

#include <chrono>
#include <optional>

namespace UI::Touch::Actions
{
namespace
{
using Clock = std::chrono::steady_clock;
using GameLogic::Automation::QuickAttackResult;

// How often a held attack looks for its next step. The end of a swing is not held to it, so attacks follow each
// other as fast as with the mouse.
constexpr auto RepeatInterval = std::chrono::milliseconds(100);

struct HeldAttack
{
    std::optional<TouchControl> control;
    Clock::time_point nextStep{};
    // The hero was swinging at the last frame.
    bool swinging = false;
    // A skill that aims at nobody is cast once per press, not repeated.
    bool castOnTheSpotDone = false;
    // The held button charges a Nova, which its lift releases.
    bool chargesNova = false;
    // The skill slot selected before a held combo, whose casts select their own.
    std::optional<BYTE> slotBeforeCombo;
};

HeldAttack g_held;

// Ends the held attack; a combo gives the hero back the skill they had selected.
void EndHeldAttack()
{
    if (g_held.chargesNova)
        GameLogic::Automation::ReleaseNova();
    if (g_held.slotBeforeCombo && Hero != nullptr)
        Hero->CurrentSkill = *g_held.slotBeforeCombo;
    g_held = {};
}
// The held combo's place in its three skills.
GameLogic::Automation::ComboRunner g_combo;
// The map the PvP button was turned on in: it goes off on the next one.
int g_pvpMap = -1;

// How long a finger rests on a potion before the potion drinks by itself (or stops).
constexpr auto PotionHoldTime = std::chrono::seconds(1);

struct HeldPotion
{
    std::optional<TouchControl> control;
    Clock::time_point pressedAt{};
    // The press drank one already.
    bool drunk = false;
};

HeldPotion g_heldPotion;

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

bool IsCastOnTheSpot(ActionSkillType skill)
{
    return skill > AT_SKILL_UNDEFINED && GameLogic::Skills::Roles::NeedsNoTarget(skill);
}

// One step of the combo: its next skill once the wait before it is over. Until the first skill can be cast (no mana,
// cooling down) the hero attacks plainly, as with the attack button.
void StepHeldCombo()
{
    const GameLogic::Automation::ComboSetup setup = Combo::Setup();
    const Clock::time_point now = Clock::now();
    const int step = g_combo.DueStep(setup, now);
    if (step < 0)
        return;
    const QuickAttackResult result = GameLogic::Automation::QuickSkillStep(setup.skills[step]);
    if (result == QuickAttackResult::Acted)
        g_combo.OnCast(now);
    else if (result == QuickAttackResult::Refused && step == 0)
        GameLogic::Automation::QuickAttackStep(AT_SKILL_UNDEFINED);
}

// The hold charges, the lift releases. A charge the server released at its fullest starts over.
void StepHeldNova()
{
    if (GameLogic::Automation::IsChargingNova())
        return;
    GameLogic::Automation::StartNova();
    g_held.chargesNova = GameLogic::Automation::IsChargingNova();
}

void StepHeldAttack()
{
    if (g_held.control == TouchControl::Combo)
    {
        StepHeldCombo();
        return;
    }
    const ActionSkillType skill = CurrentSkill();
    if (skill == AT_SKILL_NOVA)
    {
        StepHeldNova();
        return;
    }
    const bool teleports = skill == AT_SKILL_TELEPORT;
    if (!teleports && !IsCastOnTheSpot(skill))
    {
        GameLogic::Automation::QuickAttackStep(skill);
        return;
    }
    if (g_held.castOnTheSpotDone)
        return;
    // Not every skill reports its cast, but each one starts a swing.
    const bool wasSwinging = GameLogic::Automation::IsSwingInProgress();
    const QuickAttackResult result =
        teleports ? GameLogic::Automation::TeleportAhead() : GameLogic::Automation::CastAtSelf(skill);
    const bool swingStarted = !wasSwinging && GameLogic::Automation::IsSwingInProgress();
    g_held.castOnTheSpotDone = result != QuickAttackResult::Working || swingStarted;
}

void StartHeldAttack(TouchControl control)
{
    EndHeldAttack();
    const int hotKey = SkillHotKeyOf(control);
    if (hotKey > 0 && !g_pSkillList->SelectHotKeySkill(hotKey))
        return;
    if (control == TouchControl::Combo)
    {
        if (!GameLogic::Automation::IsComboComplete(Combo::Setup()))
        {
            g_pSystemLogBox->AddText(I18N::Game::TouchComboMissing, mu::ui::window::TYPE_ERROR_MESSAGE);
            return;
        }
        if (GameLogic::Items::IsRideableMountModel(Hero->Helper.Type))
        {
            g_pSystemLogBox->AddText(I18N::Game::TouchComboMounted, mu::ui::window::TYPE_ERROR_MESSAGE);
            return;
        }
        g_combo.Reset();
    }
    g_held = {control, Clock::now()};
    if (control == TouchControl::Combo)
        g_held.slotBeforeCombo = Hero->CurrentSkill;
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

void SetPvp(bool on)
{
    if (GameLogic::Automation::IsPlayerAttackMode() == on)
        return;
    GameLogic::Automation::SetPlayerAttackMode(on);
    g_pvpMap = gMapManager.WorldActive;
    if (g_pSystemLogBox != nullptr)
        g_pSystemLogBox->AddText(on ? I18N::Game::TouchPvpOn : I18N::Game::TouchPvpOff,
                                 mu::ui::window::TYPE_SYSTEM_MESSAGE);
}

// A tap on a potion drinks one; a hold makes it drink by itself, or stops it. A potion that helps now is drunk with the
// press, so a tap in a fight waits for nothing. Otherwise, and with the automatic on, it is drunk with a short tap's
// lift: the hold may only be to turn the automatic on or off, which is no wish to drink.
void PressPotion(TouchControl control)
{
    const int slot = PotionSlotOf(control);
    const bool drinks = !g_pMainFrame->IsItemHotKeyAutoUseOn(slot) && g_pMainFrame->WouldItemHotKeyPotionHelp(slot);
    g_heldPotion = {control, Clock::now(), drinks};
    if (drinks)
        Core::Input::Touch::PressKey(KeyOf(control));
}

void ReleasePotion(TouchControl control)
{
    if (g_heldPotion.control != control)
        return;
    const bool drinks = !g_heldPotion.drunk;
    g_heldPotion = {};
    if (drinks && InWorld())
        Core::Input::Touch::PressKey(KeyOf(control));
}

void TickPotionHold()
{
    if (!g_heldPotion.control || Clock::now() - g_heldPotion.pressedAt < PotionHoldTime)
        return;
    g_pMainFrame->ToggleItemHotKeyAutoUse(PotionSlotOf(*g_heldPotion.control));
    TapFeedback();
    // The finger's lift does nothing more.
    g_heldPotion = {};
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
    if (PotionSlotOf(control) >= 0)
    {
        PressPotion(control);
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
    case TouchControl::Pvp:
        SetPvp(!GameLogic::Automation::IsPlayerAttackMode());
        PlayBuffer(SOUND_CLICK01);
        TapFeedback();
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
        EndHeldAttack();
    ReleasePotion(control);
}

void Tick()
{
    if (InWorld())
    {
        // The PvP button never follows the hero to another map, so nobody turns murderer by forgetting it.
        if (gMapManager.WorldActive != g_pvpMap)
            SetPvp(false);
        TickPotionHold();
    }
    if (!g_held.control)
        return;
    if (!InWorld())
    {
        g_held = {};
        return;
    }
    const Clock::time_point now = Clock::now();
    const bool swinging = GameLogic::Automation::IsSwingInProgress();
    const bool swingEnded = g_held.swinging && !swinging;
    g_held.swinging = swinging;
    if (now < g_held.nextStep && !swingEnded)
        return;
    g_held.nextStep = now + RepeatInterval;
    StepHeldAttack();
    g_held.swinging = GameLogic::Automation::IsSwingInProgress();
}

void ReleaseAll()
{
    EndHeldAttack();
    g_heldPotion = {};
    SetPvp(false);
}
} // namespace UI::Touch::Actions
