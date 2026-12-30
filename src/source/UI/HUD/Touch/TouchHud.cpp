#include "stdafx.h"
#include "UI/HUD/Touch/TouchHud.h"

#include "Core/Input/TouchPointer.h"
#include "Core/Utilities/StringUtils.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInfomation.h"
#include "GameLogic/Automation/QuickAttack.h"
#include "I18N/All.h"
#include "MUHelper/MuHelper.h"
#include "UI/Character/NameWindow.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Events/InvasionStatusWindow.h"
#include "UI/HUD/ChatLogWindow.h"
#include "UI/HUD/MainFrameWindow.h"
#include "UI/HUD/SkillList.h"
#include "UI/HUD/Touch/BackButton.h"
#include "UI/HUD/Touch/PlayerMenu.h"
#include "UI/HUD/Touch/TouchActions.h"
#include "UI/HUD/Touch/TouchCombo.h"
#include "UI/HUD/Touch/TouchFeedback.h"
#include "UI/HUD/Touch/TouchHudStatus.h"
#include "UI/HUD/Touch/TouchQuickCommands.h"
#include "UI/HUD/Touch/TouchTalk.h"
#include "UI/Inventory/Touch/ItemPopover.h"
#include "UI/Placement/WindowPlacement.h"
#include "UI/RmlBridge/RmlDocumentVisibility.h"
#include "UI/RmlBridge/RmlSyncField.h"
#include "UI/RmlBridge/RmlWorkspaceParticipant.h"

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>

#include <chrono>
#include <string>

namespace UI::Touch
{
namespace
{
using mu::ui::window::InvasionStatusRowEntry;
using mu::ui::window::SkillCellEntry;

// The attribute each button names its control in, and the prefix of its id.
constexpr const char* ControlAttribute = "data-touch";
constexpr const char* ControlIdPrefix = "touch_";
constexpr const char* PressedClass = "pressed";
constexpr const char* BackButtonId = "touch_back";
// The icon decorator of a hotkey without a skill (CSkillList::GetHotKeyIconDecorator), and the arc
// place of its hidden button.
constexpr const char* NoIcon = "none";
constexpr int NoArc = -1;
// After the client's own extensions, which there are none of yet.
constexpr int ExtensionOrder = 100;
// The status frame's workspace slot (workspace.rml), and the element the workspace places there.
constexpr const char* StatusSlot = "touch_status";
constexpr const char* StatusRootId = "status_frame";
// The workspace's touch layout (workspace.rcss's body.touch-hud).
constexpr const char* TouchLayoutMode = "touch-hud";
// The system messages as toasts, and the chat's lines (the fewest the chat box keeps).
constexpr int ToastLines = 3;
constexpr auto ToastLifetime = std::chrono::seconds(6);
constexpr int TouchChatLines = 3;

TouchHud g_touchHud;

// Registers the HUD at startup (UiExtension.h); it shows nothing unless the touch controls are on.
struct Registrar
{
    Registrar()
    {
        mu::ui::RegisterUiExtension(&g_touchHud, ExtensionOrder);
    }
};
const Registrar g_registrar;

Rml::String Narrow(const wchar_t* text)
{
    return StringUtils::WideToNarrow(text);
}

bool IsTouchHudShowing(bool sceneAllowsShow)
{
    return sceneAllowsShow && Core::Input::Touch::IsEnabled() && g_pNewUISystem != nullptr;
}

// The item windows take the phone's whole screen: the messages keep off them, except while the player types.
void SyncQuietMessages(bool hudShown)
{
    const bool quiet = hudShown && UI::Placement::AnyContainSlotOpen() &&
                       !g_pNewUISystem->IsVisible(mu::ui::window::INTERFACE_CHATINPUTBOX);
    if (g_pChatListBox != nullptr)
        g_pChatListBox->SetQuiet(quiet);
    if (g_pSystemLogBox != nullptr)
        g_pSystemLogBox->SetQuiet(quiet);
}

// The hotkeys the arc's buttons cast (SkillHotKeyOf): 1 to SkillControlCount.
bool IsSkillShortcut(int hotKey)
{
    return hotKey >= 1 && hotKey <= SkillControlCount;
}

// The PC bar's Q/W/E/R item icons are drawn in the potion strip while it shows.
void ShowItemIconsIn(Rml::ElementDocument* document)
{
    if (g_pNewUISystem == nullptr)
        return;
    if (mu::ui::window::CMainFrameWindow* mainFrame = g_pMainFrame)
        mainFrame->ShowItemHotKeysIn(document);
}
} // namespace

void TouchHud::AdjustPointerCapabilities(mu::ui::PointerCapabilities& capabilities) const
{
    // A finger has no right button; a long press stands in for it.
    if (Core::Input::Touch::IsEnabled())
        capabilities.secondaryButton = false;
}

bool TouchHud::ShowsHoverHints() const
{
    // A finger leaves the pointer where it tapped: a hint would stay up after every tap. Holding
    // still to look at something shows them.
    return !Core::Input::Touch::OwnsPointer() || Core::Input::Touch::IsInspecting();
}

bool TouchHud::ReplacesPcHud() const
{
    return Core::Input::Touch::IsEnabled();
}

void TouchHud::OnContextReleasing(Rml::Context& /*context*/)
{
    Release();
}

void TouchHud::OnWindowSystemCreated()
{
    // The status frame takes its slot at the top left; the map's bar and the chat move under it.
    UI::RmlBridge::RegisterWorkspaceDocument(StatusSlot, [this] { return m_view.Document(); }, StatusRootId);
    // Built with the other HUDs; shown once the scene allows (SyncHudVisibility).
    if (Core::Input::Touch::IsEnabled())
        m_view.Ensure();
}

void TouchHud::OnWindowSystemReleased()
{
    UI::Placement::UnregisterParticipant(StatusSlot);
    Release();
}

void TouchHud::Release()
{
    ReleaseEverything();
    ShowItemIconsIn(nullptr);
    m_view.Release();
}

// The chat and the messages around the HUD: the workspace's touch layout (the chat at the bottom centre, the messages
// under the status frame), the system messages as short toasts, and a short chat.
void TouchHud::ApplyMessageLayout()
{
    UI::Placement::SetWorkspaceMode(TouchLayoutMode, true);
    if (g_pSystemLogBox != nullptr)
        g_pSystemLogBox->ShowAsToasts(ToastLines, ToastLifetime);
    if (g_pChatListBox != nullptr && !m_chatShortened)
    {
        g_pChatListBox->SetNumberOfShowingLines(TouchChatLines);
        m_chatShortened = true;
    }
}

void TouchHud::SyncHudVisibility(bool sceneAllowsShow)
{
    const bool show = IsTouchHudShowing(sceneAllowsShow);
    // Normally built with the window system; this retries a build that found no context then.
    if (show && !m_view.IsBuilt())
        m_view.Ensure();

    Rml::ElementDocument* document = m_view.Document();
    const bool wasShown = document != nullptr && document->IsVisible();
    UI::RmlBridge::SyncDocumentVisibility(document, show);
    if (!show)
    {
        if (wasShown)
        {
            SyncQuietMessages(false);
            ReleaseEverything();
            ShowItemIconsIn(nullptr);
            // The popovers are not left open for the HUD's next showing.
            ClosePopovers();
        }
        return;
    }
    if (!wasShown)
    {
        m_labelsSynced = false;
        ApplyMessageLayout();
    }
    Core::Input::Touch::SetControlProvider(this);
    ShowItemIconsIn(document);
    SyncQuietMessages(true);
    SyncStatusFrameHeight(document);
    SyncModel();
}

void TouchHud::SyncStatusFrameHeight(Rml::ElementDocument* document)
{
    Rml::Element* frame = document->GetElementById(StatusRootId);
    const float height = frame != nullptr ? frame->GetBox().GetSize(Rml::BoxArea::Border).y : 0.f;
    if (height == m_statusFrameHeight)
        return;
    m_statusFrameHeight = height;
    UI::Placement::Invalidate();
}

int TouchHud::ControlAt(float x, float y)
{
    Rml::ElementDocument* document = VisibleDocument();
    if (document == nullptr)
        return -1;
    if (Rml::Element* back = document->GetElementById(BackButtonId);
        back != nullptr && IsPressedThroughBackdrop(*back, {x, y}))
        return static_cast<int>(TouchControl::Back);
    Rml::Element* element = document->GetContext()->GetElementAtPoint({x, y});
    for (; element != nullptr && element != document; element = element->GetParentNode())
    {
        // Another document (a window over the buttons) takes the finger.
        if (element->GetOwnerDocument() != document)
            return -1;
        const Rml::String name = element->GetAttribute<Rml::String>(ControlAttribute, Rml::String());
        if (name.empty())
            continue;
        const std::optional<TouchControl> control = ControlFromName(name);
        // One thumb steers; a second finger there walks or taps the world as anywhere else.
        if (control == TouchControl::Joystick && m_joystick.IsHeld())
            return -1;
        return control ? static_cast<int>(*control) : -1;
    }
    return -1;
}

void TouchHud::ControlPressed(int control)
{
    if (control < 0 || control >= static_cast<int>(TouchControl::Count))
        return;
    const auto touched = static_cast<TouchControl>(control);
    if (m_fingersOn[control]++ == 0)
        SetPressedLook(touched, true);
    Act(touched);
}

void TouchHud::ControlTouched(int control, float x, float y)
{
    if (control == static_cast<int>(TouchControl::Joystick))
        m_joystick.Touch(x, y, VisibleDocument());
}

void TouchHud::ControlReleased(int control, bool /*cancelled*/)
{
    if (control < 0 || control >= static_cast<int>(TouchControl::Count) || m_fingersOn[control] == 0)
        return;
    const auto touched = static_cast<TouchControl>(control);
    if (--m_fingersOn[control] == 0)
    {
        SetPressedLook(touched, false);
        if (touched == TouchControl::Joystick)
            m_joystick.Release();
        Actions::Release(touched);
    }
}

void TouchHud::Tick()
{
    Actions::Tick();
    m_joystick.Tick();
}

void TouchHud::BindModel(Rml::DataModelConstructor& constructor, Model& model)
{
    auto skillCell = constructor.RegisterStruct<SkillCellEntry>();
    skillCell.RegisterMember("skill_index", &SkillCellEntry::skillIndex);
    skillCell.RegisterMember("is_pet", &SkillCellEntry::isPet);
    skillCell.RegisterMember("is_current", &SkillCellEntry::isCurrent);
    skillCell.RegisterMember("cooldown_fraction", &SkillCellEntry::cooldownFraction);
    skillCell.RegisterMember("icon", &SkillCellEntry::icon);
    skillCell.RegisterMember("hotkey", &SkillCellEntry::hotkey);
    constructor.RegisterArray<std::vector<SkillCellEntry>>();

    auto invasionRow = constructor.RegisterStruct<InvasionStatusRowEntry>();
    invasionRow.RegisterMember("name", &InvasionStatusRowEntry::name);
    invasionRow.RegisterMember("count", &InvasionStatusRowEntry::count);
    invasionRow.RegisterMember("header", &InvasionStatusRowEntry::header);
    invasionRow.RegisterMember("expanded", &InvasionStatusRowEntry::expanded);
    invasionRow.RegisterMember("dead", &InvasionStatusRowEntry::dead);
    invasionRow.RegisterMember("group", &InvasionStatusRowEntry::group);
    constructor.RegisterArray<std::vector<InvasionStatusRowEntry>>();

    auto quickRow = constructor.RegisterStruct<QuickCommandRow>();
    quickRow.RegisterMember("id", &QuickCommandRow::id);
    quickRow.RegisterMember("label", &QuickCommandRow::label);
    constructor.RegisterArray<std::vector<QuickCommandRow>>();
    constructor.Bind("quick_open", &model.quickOpen);
    constructor.Bind("quick_rows", &model.quickRows);

    BindCombo(constructor, model);

    constructor.Bind("attack_icon", &model.attackIcon);
    constructor.Bind("attack_cooldown", &model.attackCooldown);
    constructor.Bind("talk_name", &model.talkName);
    constructor.Bind("skill_1_icon", &model.skill1Icon);
    constructor.Bind("skill_2_icon", &model.skill2Icon);
    constructor.Bind("skill_3_icon", &model.skill3Icon);
    constructor.Bind("skill_4_icon", &model.skill4Icon);
    constructor.Bind("skill_5_icon", &model.skill5Icon);
    constructor.Bind("skill_1_selected", &model.skill1Selected);
    constructor.Bind("skill_2_selected", &model.skill2Selected);
    constructor.Bind("skill_3_selected", &model.skill3Selected);
    constructor.Bind("skill_4_selected", &model.skill4Selected);
    constructor.Bind("skill_5_selected", &model.skill5Selected);
    constructor.Bind("skill_1_arc", &model.skill1Arc);
    constructor.Bind("skill_2_arc", &model.skill2Arc);
    constructor.Bind("skill_3_arc", &model.skill3Arc);
    constructor.Bind("skill_4_arc", &model.skill4Arc);
    constructor.Bind("skill_5_arc", &model.skill5Arc);
    constructor.Bind("free_skill_arc", &model.freeSkillArc);
    constructor.Bind("assigning_skill", &model.assigningSkill);
    constructor.Bind("helper_active", &model.helperActive);
    constructor.Bind("names_on", &model.namesOn);
    constructor.Bind("invasion_active", &model.invasionActive);
    constructor.Bind("more_open", &model.moreOpen);
    constructor.Bind("invasions_open", &model.invasionsOpen);
    constructor.Bind("invasion_rows", &model.invasionRows);
    constructor.Bind("character_alert", &model.characterAlert);
    constructor.Bind("friend_alert", &model.friendAlert);
    constructor.Bind("skills_open", &model.skillsOpen);
    constructor.Bind("skill_cells", &model.skillCells);
    constructor.Bind("pet_cells", &model.petCells);

    constructor.Bind("hero_class", &model.heroClass);
    constructor.Bind("hero_name", &model.heroName);
    constructor.Bind("hero_avatar", &model.heroAvatar);
    constructor.Bind("hero_level", &model.heroLevel);
    constructor.Bind("hero_level_number", &model.heroLevelNumber);
    constructor.Bind("hero_place", &model.heroPlace);
    auto pet = constructor.RegisterStruct<PetLifeEntry>();
    pet.RegisterMember("name", &PetLifeEntry::name);
    pet.RegisterMember("fraction", &PetLifeEntry::fraction);
    constructor.RegisterArray<std::vector<PetLifeEntry>>();
    constructor.Bind("pets", &model.pets);
    constructor.Bind("hp_fraction", &model.hpFraction);
    constructor.Bind("mp_fraction", &model.mpFraction);
    constructor.Bind("ag_fraction", &model.agFraction);
    constructor.Bind("sd_fraction", &model.sdFraction);
    constructor.Bind("hp_text", &model.hpText);
    constructor.Bind("mp_text", &model.mpText);
    constructor.Bind("ag_text", &model.agText);
    constructor.Bind("sd_text", &model.sdText);
    constructor.Bind("poisoned", &model.poisoned);
    constructor.Bind("exp_fraction", &model.expFraction);
    constructor.Bind("exp_text", &model.expText);
    constructor.Bind("potion_1_bound", &model.potion1Bound);
    constructor.Bind("potion_2_bound", &model.potion2Bound);
    constructor.Bind("potion_3_bound", &model.potion3Bound);
    constructor.Bind("potion_4_bound", &model.potion4Bound);
    constructor.Bind("potion_1_auto", &model.potion1Auto);
    constructor.Bind("potion_2_auto", &model.potion2Auto);
    constructor.Bind("potion_3_auto", &model.potion3Auto);
    constructor.Bind("potion_4_auto", &model.potion4Auto);
    constructor.Bind("potion_1_count", &model.potion1Count);
    constructor.Bind("potion_2_count", &model.potion2Count);
    constructor.Bind("potion_3_count", &model.potion3Count);
    constructor.Bind("potion_4_count", &model.potion4Count);
    constructor.Bind("stick_held", &model.stickHeld);
    constructor.Bind("stick_base_x", &model.stickBaseX);
    constructor.Bind("stick_base_y", &model.stickBaseY);
    constructor.Bind("stick_knob_x", &model.stickKnobX);
    constructor.Bind("stick_knob_y", &model.stickKnobY);
    BindLabels(constructor, model);

    // A mouse click on a button (a desktop trying the touch controls); fingers come through ControlAt.
    constructor.BindEventCallback("touch_click",
                                  [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                                  {
                                      if (!arguments.empty())
                                          OnClick(arguments[0].Get<Rml::String>());
                                  });
    // A tap on a skill of the list: the list is not a control, so a finger taps it as a mouse would.
    constructor.BindEventCallback("touch_skill_pick",
                                  [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                                  {
                                      if (!arguments.empty())
                                          OnSkillPicked(arguments[0].Get<int>());
                                  });
    // A tap on one of the list's shortcuts, and a long hold (the right button), which empties it.
    constructor.BindEventCallback("touch_skill_assign",
                                  [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                                  {
                                      if (!arguments.empty())
                                          OnShortcutTapped(arguments[0].Get<int>());
                                  });
    constructor.BindEventCallback("touch_skill_clear",
                                  [this](Rml::DataModelHandle, Rml::Event& event, const Rml::VariantList& arguments)
                                  {
                                      constexpr int RightButton = 1;
                                      if (!arguments.empty() && event.GetParameter<int>("button", 0) == RightButton)
                                          OnShortcutCleared(arguments[0].Get<int>());
                                  });
    // A tap on a quick command, as on the skill list.
    constructor.BindEventCallback("touch_quick_pick",
                                  [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                                  {
                                      if (!arguments.empty())
                                          OnQuickPicked(arguments[0].Get<Rml::String>());
                                  });
    // A tap on a row of the Invasions popover, as on the skill list.
    constructor.BindEventCallback("touch_invasion_pick",
                                  [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                                  {
                                      if (arguments.size() >= 2)
                                          OnInvasionPicked(arguments[0].Get<int>(), arguments[1].Get<bool>());
                                  });
}

void TouchHud::BindCombo(Rml::DataModelConstructor& constructor, Model& model)
{
    auto choice = constructor.RegisterStruct<ComboChoice>();
    choice.RegisterMember("skill", &ComboChoice::skill);
    choice.RegisterMember("icon", &ComboChoice::icon);
    choice.RegisterMember("chosen", &ComboChoice::chosen);
    constructor.RegisterArray<std::vector<ComboChoice>>();
    constructor.Bind("pvp_on", &model.pvpOn);
    constructor.Bind("combo_available", &model.comboAvailable);
    constructor.Bind("combo_open", &model.comboOpen);
    constructor.Bind("combo_step_1", &model.comboStep1);
    constructor.Bind("combo_step_2", &model.comboStep2);
    constructor.Bind("combo_step_3", &model.comboStep3);
    constructor.Bind("combo_delay_1", &model.comboDelay1);
    constructor.Bind("combo_delay_2", &model.comboDelay2);
    constructor.Bind("label_combo_step_1", &model.labelComboStep1);
    constructor.Bind("label_combo_step_2", &model.labelComboStep2);
    constructor.Bind("label_combo_step_3", &model.labelComboStep3);
    constructor.Bind("label_combo_delay_1", &model.labelComboDelay1);
    constructor.Bind("label_combo_delay_2", &model.labelComboDelay2);

    // Taps in the combo popover, as on the skill list.
    constructor.BindEventCallback("touch_combo_pick",
                                  [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                                  {
                                      if (arguments.size() >= 2)
                                          OnComboPicked(arguments[0].Get<int>(), arguments[1].Get<int>());
                                  });
    constructor.BindEventCallback("touch_combo_delay",
                                  [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                                  {
                                      if (arguments.size() >= 2)
                                          OnComboDelay(arguments[0].Get<int>(), arguments[1].Get<int>());
                                  });
}

void TouchHud::BindLabels(Rml::DataModelConstructor& constructor, Model& model)
{
    constructor.Bind("label_inventory", &model.labelInventory);
    constructor.Bind("label_character", &model.labelCharacter);
    constructor.Bind("label_chat", &model.labelChat);
    constructor.Bind("label_helper", &model.labelHelper);
    constructor.Bind("label_auto", &model.labelAuto);
    constructor.Bind("label_names", &model.labelNames);
    constructor.Bind("label_more", &model.labelMore);
    constructor.Bind("label_map", &model.labelMap);
    constructor.Bind("label_move", &model.labelMove);
    constructor.Bind("label_party", &model.labelParty);
    constructor.Bind("label_guild", &model.labelGuild);
    constructor.Bind("label_friends", &model.labelFriends);
    constructor.Bind("label_quests", &model.labelQuests);
    constructor.Bind("label_helper_config", &model.labelHelperConfig);
    constructor.Bind("label_chat_commands", &model.labelChatCommands);
    constructor.Bind("label_roulette", &model.labelRoulette);
    constructor.Bind("label_jewel_bank", &model.labelJewelBank);
    constructor.Bind("label_shop", &model.labelShop);
    constructor.Bind("label_invasions", &model.labelInvasions);
    constructor.Bind("label_invasions_title", &model.labelInvasionsTitle);
    constructor.Bind("label_invasions_none", &model.labelInvasionsNone);
    constructor.Bind("label_camera", &model.labelCamera);
    constructor.Bind("label_menu", &model.labelMenu);
    constructor.Bind("label_pick", &model.labelPick);
    constructor.Bind("label_skills", &model.labelSkills);
    constructor.Bind("label_back", &model.labelBack);
    constructor.Bind("label_quick", &model.labelQuick);
    constructor.Bind("label_quick_none", &model.labelQuickNone);
    constructor.Bind("label_talk", &model.labelTalk);
    constructor.Bind("label_pvp", &model.labelPvp);
    constructor.Bind("label_combo", &model.labelCombo);
    constructor.Bind("label_combo_config", &model.labelComboConfig);
    constructor.Bind("label_combo_title", &model.labelComboTitle);
    constructor.Bind("label_assign_skill", &model.labelAssignSkill);
    constructor.Bind("label_group_world", &model.labelGroupWorld);
    constructor.Bind("label_group_social", &model.labelGroupSocial);
    constructor.Bind("label_group_account", &model.labelGroupAccount);
    constructor.Bind("label_group_settings", &model.labelGroupSettings);
}

void TouchHud::SyncModel()
{
    if (Hero == nullptr || g_pSkillList == nullptr || g_pNameWindow == nullptr)
        return;
    auto& binder = m_view.Binder();
    SyncSkills();
    SyncSkillList();
    SyncInvasions();
    Status::Sync(binder);
    m_joystick.Sync(binder);
    SyncField(binder, &Model::helperActive, "helper_active", MUHelper::g_MuHelper.IsActive());
    SyncField(binder, &Model::pvpOn, "pvp_on", GameLogic::Automation::IsPlayerAttackMode());
    SyncField(binder, &Model::comboAvailable, "combo_available", Combo::IsAvailable());
    SyncField(binder, &Model::namesOn, "names_on", g_pNameWindow->IsShowingItemNames());
    SyncField(binder, &Model::invasionActive, "invasion_active", UI::InvasionStatus::IsInvasionRunning());
    if (!m_labelsSynced)
    {
        SyncLabels();
        m_labelsSynced = true;
    }
}

void TouchHud::SyncSkills()
{
    auto& binder = m_view.Binder();
    SyncField(binder, &Model::attackIcon, "attack_icon", g_pSkillList->GetCurrentSkillIconDecorator());
    SyncField(binder, &Model::attackCooldown, "attack_cooldown", g_pSkillList->GetCurrentSkillCooldownFraction());
    SyncField(binder, &Model::talkName, "talk_name", Rml::String(Talk::OfferedName()));

    struct SkillFields
    {
        Rml::String Model::*icon;
        const char* iconName;
        bool Model::*selected;
        const char* selectedName;
        int Model::*arc;
        const char* arcName;
    };
    static constexpr SkillFields Fields[SkillControlCount] = {
        {&Model::skill1Icon, "skill_1_icon", &Model::skill1Selected, "skill_1_selected", &Model::skill1Arc,
         "skill_1_arc"},
        {&Model::skill2Icon, "skill_2_icon", &Model::skill2Selected, "skill_2_selected", &Model::skill2Arc,
         "skill_2_arc"},
        {&Model::skill3Icon, "skill_3_icon", &Model::skill3Selected, "skill_3_selected", &Model::skill3Arc,
         "skill_3_arc"},
        {&Model::skill4Icon, "skill_4_icon", &Model::skill4Selected, "skill_4_selected", &Model::skill4Arc,
         "skill_4_arc"},
        {&Model::skill5Icon, "skill_5_icon", &Model::skill5Selected, "skill_5_selected", &Model::skill5Arc,
         "skill_5_arc"},
    };
    int nextArc = 0;
    for (int slot = 0; slot < SkillControlCount; ++slot)
    {
        const int hotKey = slot + 1;
        Rml::String icon = g_pSkillList->GetHotKeyIconDecorator(hotKey);
        const bool assigned = icon != NoIcon;
        const bool selected = assigned && Hero->CurrentSkill == g_pSkillList->GetHotKey(hotKey);
        SyncField(binder, Fields[slot].icon, Fields[slot].iconName, std::move(icon));
        SyncField(binder, Fields[slot].selected, Fields[slot].selectedName, selected);
        SyncField(binder, Fields[slot].arc, Fields[slot].arcName, assigned ? nextArc++ : NoArc);
    }
    const bool hasFreePlace = nextArc < SkillControlCount && CharacterAttribute->SkillNumber > 0;
    SyncField(binder, &Model::freeSkillArc, "free_skill_arc", hasFreePlace ? nextArc : NoArc);
}

// The skill list follows the PC bar's skill grid (CSkillList), which the Skills button opens.
void TouchHud::SyncSkillList()
{
    auto& binder = m_view.Binder();
    const bool open = g_pSkillList->IsSkillGridOpen();
    SyncField(binder, &Model::skillsOpen, "skills_open", open);
    if (!open)
    {
        SetAssignedSkill(std::nullopt);
        return;
    }
    // Cooldowns change every frame while it is open, so the lists are copied whole.
    Model& model = m_view.GetModel();
    model.skillCells = g_pSkillList->GetGridSnapshot();
    model.petCells = g_pSkillList->GetPetSnapshot();
    m_view.MarkDirty("skill_cells");
    m_view.MarkDirty("pet_cells");
}

// The Invasions popover lists the invasions panel's rows (CInvasionStatusWindow), which the server
// refreshes often while it is open.
void TouchHud::SyncInvasions()
{
    if (!m_view.GetModel().invasionsOpen)
        return;
    std::vector<InvasionStatusRowEntry> rows = UI::InvasionStatus::Rows();
    Model& model = m_view.GetModel();
    if (model.invasionRows == rows)
        return;
    model.invasionRows = std::move(rows);
    m_view.MarkDirty("invasion_rows");
}

void TouchHud::SyncLabels()
{
    auto& binder = m_view.Binder();
    SyncField(binder, &Model::labelInventory, "label_inventory", Narrow(I18N::Game::TouchInventory));
    SyncField(binder, &Model::labelCharacter, "label_character", Narrow(I18N::Game::TouchCharacter));
    SyncField(binder, &Model::labelChat, "label_chat", Narrow(I18N::Game::TouchChat));
    SyncField(binder, &Model::labelHelper, "label_helper", Narrow(I18N::Game::TouchHelper));
    SyncField(binder, &Model::labelAuto, "label_auto", Narrow(I18N::Game::TouchAuto));
    SyncField(binder, &Model::labelNames, "label_names", Narrow(I18N::Game::TouchNames));
    SyncField(binder, &Model::labelMore, "label_more", Narrow(I18N::Game::TouchMore));
    SyncField(binder, &Model::labelMap, "label_map", Narrow(I18N::Game::TouchMap));
    SyncField(binder, &Model::labelMove, "label_move", Narrow(I18N::Game::TouchMove));
    SyncField(binder, &Model::labelParty, "label_party", Narrow(I18N::Game::TouchParty));
    SyncField(binder, &Model::labelGuild, "label_guild", Narrow(I18N::Game::TouchGuild));
    SyncField(binder, &Model::labelFriends, "label_friends", Narrow(I18N::Game::TouchFriends));
    SyncField(binder, &Model::labelQuests, "label_quests", Narrow(I18N::Game::TouchQuests));
    SyncField(binder, &Model::labelHelperConfig, "label_helper_config", Narrow(I18N::Game::TouchHelperConfig));
    SyncField(binder, &Model::labelChatCommands, "label_chat_commands", Narrow(I18N::Game::TouchChatCommands));
    SyncField(binder, &Model::labelRoulette, "label_roulette", Narrow(I18N::Game::Roulette));
    SyncField(binder, &Model::labelJewelBank, "label_jewel_bank", Narrow(I18N::Game::JewelBank));
    SyncField(binder, &Model::labelShop, "label_shop", Narrow(I18N::Game::TouchShop));
    SyncField(binder, &Model::labelInvasions, "label_invasions", Narrow(I18N::Game::InvasionStatusButton));
    SyncField(binder, &Model::labelInvasionsTitle, "label_invasions_title", Narrow(I18N::Game::InvasionStatusTitle));
    SyncField(binder, &Model::labelInvasionsNone, "label_invasions_none", Narrow(I18N::Game::InvasionStatusNone));
    SyncField(binder, &Model::labelCamera, "label_camera", Narrow(I18N::Game::TouchCamera));
    SyncField(binder, &Model::labelMenu, "label_menu", Narrow(I18N::Game::TouchMenu));
    SyncField(binder, &Model::labelPick, "label_pick", Narrow(I18N::Game::TouchPick));
    SyncField(binder, &Model::labelSkills, "label_skills", Narrow(I18N::Game::TouchSkills));
    SyncField(binder, &Model::labelBack, "label_back", Narrow(I18N::Game::TouchBack));
    SyncField(binder, &Model::labelQuick, "label_quick", Narrow(I18N::Game::TouchQuick));
    SyncField(binder, &Model::labelQuickNone, "label_quick_none", Narrow(I18N::Game::TouchQuickNone));
    SyncField(binder, &Model::labelTalk, "label_talk", Narrow(I18N::Game::TouchTalk));
    SyncField(binder, &Model::labelPvp, "label_pvp", Narrow(I18N::Game::TouchPvp));
    SyncField(binder, &Model::labelCombo, "label_combo", Narrow(I18N::Game::TouchCombo));
    SyncField(binder, &Model::labelComboConfig, "label_combo_config", Narrow(I18N::Game::TouchComboConfig));
    SyncField(binder, &Model::labelComboTitle, "label_combo_title", Narrow(I18N::Game::TouchComboTitle));
    SyncField(binder, &Model::labelAssignSkill, "label_assign_skill", Narrow(I18N::Game::TouchAssignSkill));
    SyncField(binder, &Model::labelGroupWorld, "label_group_world", Narrow(I18N::Game::TouchGroupWorld));
    SyncField(binder, &Model::labelGroupSocial, "label_group_social", Narrow(I18N::Game::TouchGroupSocial));
    SyncField(binder, &Model::labelGroupAccount, "label_group_account", Narrow(I18N::Game::TouchGroupAccount));
    SyncField(binder, &Model::labelGroupSettings, "label_group_settings", Narrow(I18N::Game::TouchGroupSettings));
    SyncField(binder, &Model::labelComboStep1, "label_combo_step_1", Combo::StepLabel(0));
    SyncField(binder, &Model::labelComboStep2, "label_combo_step_2", Combo::StepLabel(1));
    SyncField(binder, &Model::labelComboStep3, "label_combo_step_3", Combo::StepLabel(2));
    SyncField(binder, &Model::labelComboDelay1, "label_combo_delay_1", Combo::DelayLabel(0));
    SyncField(binder, &Model::labelComboDelay2, "label_combo_delay_2", Combo::DelayLabel(1));
}

void TouchHud::OnClick(const Rml::String& controlName)
{
    const std::optional<TouchControl> control = ControlFromName(controlName);
    // A finger on the button already acted through ControlPressed.
    if (!control || Core::Input::Touch::OwnsPointer())
        return;
    Act(*control);
    Actions::Release(*control);
}

// The list stays open, unlike the PC's grid, so the skill can go on a shortcut and the next one after it.
void TouchHud::OnSkillPicked(int skillIndex)
{
    if (g_pSkillList == nullptr || !g_pSkillList->IsSkillGridOpen())
        return;
    g_pSkillList->SelectSkill(skillIndex);
    SetAssignedSkill(skillIndex);
}

void TouchHud::OnShortcutTapped(int hotKey)
{
    if (!m_assignedSkill || !IsSkillShortcut(hotKey))
        return;
    g_pSkillList->AssignHotKey(hotKey, *m_assignedSkill);
    TapFeedback();
}

void TouchHud::OnShortcutCleared(int hotKey)
{
    if (g_pSkillList == nullptr || !g_pSkillList->IsSkillGridOpen() || !IsSkillShortcut(hotKey))
        return;
    g_pSkillList->ClearHotKey(hotKey);
    TapFeedback();
}

void TouchHud::SetAssignedSkill(std::optional<int> skillIndex)
{
    m_assignedSkill = skillIndex;
    SyncField(m_view.Binder(), &Model::assigningSkill, "assigning_skill", skillIndex.has_value());
}

void TouchHud::OnInvasionPicked(int group, bool header)
{
    if (!m_view.GetModel().invasionsOpen)
        return;
    // An invasion's row opens or closes its monsters, as in the invasions panel; a monster's row is
    // the choice, which closes the popover.
    if (!header)
    {
        SetInvasionsOpen(false);
        return;
    }
    UI::InvasionStatus::ToggleGroup(group);
    SyncInvasions();
}

void TouchHud::Act(TouchControl control)
{
    const Model& model = m_view.GetModel();
    const bool skillsWereOpen = model.skillsOpen;
    const bool moreWasOpen = model.moreOpen;
    const bool invasionsWereOpen = model.invasionsOpen;
    const bool quickWasOpen = model.quickOpen;
    const bool comboWasOpen = model.comboOpen;
    // Back closes an open popover and nothing more, as Escape does.
    if (control == TouchControl::Back && (ClosePopover() || ClosePlayerMenu() || UI::Inventory::Touch::ClosePopover()))
        return;
    // Any other tap closes the popovers, as a menu closes: a row in one, another button, or the
    // screen behind them, which does nothing else. The buttons that open one toggle it.
    ClosePopovers();
    ClosePlayerMenu();
    // Near an NPC in a safe zone the attack button talks instead (docs/touch-controls.md).
    if (control == TouchControl::Attack && Talk::Press())
        return;
    switch (control)
    {
    case TouchControl::More:
        SetMoreOpen(!moreWasOpen);
        return;
    case TouchControl::Invasions:
        SetInvasionsOpen(!invasionsWereOpen);
        return;
    case TouchControl::Skills:
        SetSkillsOpen(!skillsWereOpen);
        return;
    case TouchControl::Quick:
        SetQuickOpen(!quickWasOpen);
        return;
    case TouchControl::ComboConfig:
        SetComboOpen(!comboWasOpen);
        return;
    case TouchControl::Dismiss:
    case TouchControl::Joystick:
        return;
    default:
        Actions::Press(control);
        return;
    }
}

bool TouchHud::ClosePopover()
{
    if (!IsPopoverOpen())
        return false;
    ClosePopovers();
    return true;
}

bool TouchHud::IsPopoverOpen() const
{
    if (VisibleDocument() == nullptr)
        return false;
    const Model& model = m_view.GetModel();
    return model.moreOpen || model.invasionsOpen || model.skillsOpen || model.quickOpen || model.comboOpen;
}

void TouchHud::ClosePopovers()
{
    SetMoreOpen(false);
    SetInvasionsOpen(false);
    SetSkillsOpen(false);
    SetQuickOpen(false);
    SetComboOpen(false);
}

bool ClosePopover()
{
    // The HUD's popovers, the player menu, then the item popover (or the item being moved, or the inventory being
    // sorted).
    return g_touchHud.ClosePopover() || ClosePlayerMenu() || UI::Inventory::Touch::ClosePopover();
}

bool IsPopoverOpen()
{
    return g_touchHud.IsPopoverOpen();
}

void TouchHud::SetMoreOpen(bool open)
{
    SyncField(m_view.Binder(), &Model::moreOpen, "more_open", open);
}

// While the popover is open the client asks the server for the invasions often, and once on opening.
void TouchHud::SetInvasionsOpen(bool open)
{
    if (m_view.GetModel().invasionsOpen == open)
        return;
    UI::InvasionStatus::SetListedElsewhere(open);
    SyncField(m_view.Binder(), &Model::invasionsOpen, "invasions_open", open);
    SyncInvasions();
}

// The PC bar's skill grid opens and closes with the list, so the two never disagree.
void TouchHud::SetSkillsOpen(bool open)
{
    if (g_pSkillList != nullptr && g_pSkillList->IsSkillGridOpen() != open)
        g_pSkillList->OnCurrentSkillClick();
    SyncField(m_view.Binder(), &Model::skillsOpen, "skills_open", open);
}

// The quick commands the server offers, read as the popover opens (the server sends its list once a session).
void TouchHud::SetQuickOpen(bool open)
{
    if (open)
    {
        Model& model = m_view.GetModel();
        std::vector<QuickCommandRow> rows = QuickCommands::Available();
        if (model.quickRows != rows)
        {
            model.quickRows = std::move(rows);
            m_view.MarkDirty("quick_rows");
        }
    }
    SyncField(m_view.Binder(), &Model::quickOpen, "quick_open", open);
}

void TouchHud::SetComboOpen(bool open)
{
    if (open)
        SyncCombo();
    SyncField(m_view.Binder(), &Model::comboOpen, "combo_open", open);
}

// What the combo popover shows, read as it opens and after each change.
void TouchHud::SyncCombo()
{
    auto& binder = m_view.Binder();
    SyncField(binder, &Model::comboStep1, "combo_step_1", Combo::Choices(0));
    SyncField(binder, &Model::comboStep2, "combo_step_2", Combo::Choices(1));
    SyncField(binder, &Model::comboStep3, "combo_step_3", Combo::Choices(2));
    SyncField(binder, &Model::comboDelay1, "combo_delay_1", Combo::DelayText(0));
    SyncField(binder, &Model::comboDelay2, "combo_delay_2", Combo::DelayText(1));
}

void TouchHud::OnComboPicked(int step, int skill)
{
    if (!m_view.GetModel().comboOpen)
        return;
    Combo::ChooseSkill(step, skill);
    SyncCombo();
}

void TouchHud::OnComboDelay(int delay, int tenths)
{
    if (!m_view.GetModel().comboOpen || delay < 0 || delay >= GameLogic::Automation::ComboDelayCount)
        return;
    Combo::ChangeDelay(delay, tenths);
    SyncCombo();
}

void TouchHud::OnQuickPicked(const Rml::String& id)
{
    if (!m_view.GetModel().quickOpen)
        return;
    SetQuickOpen(false);
    QuickCommands::Run(id);
}

void TouchHud::SetPressedLook(TouchControl control, bool pressed)
{
    Rml::ElementDocument* document = m_view.Document();
    if (document == nullptr)
        return;
    const std::string id = std::string(ControlIdPrefix) + std::string(ControlName(control));
    if (Rml::Element* button = document->GetElementById(id))
        button->SetClass(PressedClass, pressed);
}

void TouchHud::ReleaseEverything()
{
    if (m_view.Document() != nullptr)
    {
        for (int control = 0; control < static_cast<int>(TouchControl::Count); ++control)
        {
            if (m_fingersOn[control] > 0)
                SetPressedLook(static_cast<TouchControl>(control), false);
        }
    }
    m_fingersOn.fill(0);
    m_joystick.Release();
    Actions::ReleaseAll();
    Talk::Reset();
    Core::Input::Touch::SetControlProvider(nullptr);
}

Rml::ElementDocument* TouchHud::VisibleDocument() const
{
    Rml::ElementDocument* document = m_view.Document();
    return document != nullptr && document->IsVisible() ? document : nullptr;
}
} // namespace UI::Touch
