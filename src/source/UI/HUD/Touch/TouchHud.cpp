#include "stdafx.h"
#include "UI/HUD/Touch/TouchHud.h"

#include "Core/Input/TouchPointer.h"
#include "Core/Utilities/StringUtils.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInfomation.h"
#include "I18N/All.h"
#include "MUHelper/MuHelper.h"
#include "UI/Character/NameWindow.h"
#include "UI/Core/WindowSystem.h"
#include "UI/HUD/SkillList.h"
#include "UI/HUD/Touch/TouchActions.h"
#include "UI/RmlBridge/RmlDocumentVisibility.h"
#include "UI/RmlBridge/RmlSyncField.h"

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>

#include <string>

namespace UI::Touch
{
namespace
{
// The attribute each button names its control in, and the prefix of its id.
constexpr const char* ControlAttribute = "data-touch";
constexpr const char* ControlIdPrefix = "touch_";
constexpr const char* PressedClass = "pressed";
// The icon decorator of a hotkey without a skill (CSkillList::GetHotKeyIconDecorator), and the arc
// place of its hidden button.
constexpr const char* NoIcon = "none";
constexpr int NoArc = -1;
// After the client's own extensions, which there are none of yet.
constexpr int ExtensionOrder = 100;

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

void TouchHud::OnContextReleasing(Rml::Context& /*context*/)
{
    ReleaseEverything();
    m_view.Release();
}

void TouchHud::OnWindowSystemCreated()
{
    // Built with the other HUDs; shown once the scene allows (SyncHudVisibility).
    if (Core::Input::Touch::IsEnabled())
        m_view.Ensure();
}

void TouchHud::OnWindowSystemReleased()
{
    ReleaseEverything();
    m_view.Release();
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
            ReleaseEverything();
            // The popover is not left open for the HUD's next showing.
            SetMoreOpen(false);
        }
        return;
    }
    if (!wasShown)
        m_labelsSynced = false;
    Core::Input::Touch::SetControlProvider(this);
    SyncModel();
}

int TouchHud::ControlAt(float x, float y)
{
    Rml::ElementDocument* document = VisibleDocument();
    if (document == nullptr)
        return -1;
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

void TouchHud::ControlReleased(int control, bool /*cancelled*/)
{
    if (control < 0 || control >= static_cast<int>(TouchControl::Count) || m_fingersOn[control] == 0)
        return;
    const auto touched = static_cast<TouchControl>(control);
    if (--m_fingersOn[control] == 0)
    {
        SetPressedLook(touched, false);
        Actions::Release(touched);
    }
}

void TouchHud::Tick()
{
    Actions::Tick();
}

void TouchHud::BindModel(Rml::DataModelConstructor& constructor, Model& model)
{
    constructor.Bind("attack_icon", &model.attackIcon);
    constructor.Bind("attack_cooldown", &model.attackCooldown);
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
    constructor.Bind("helper_active", &model.helperActive);
    constructor.Bind("names_on", &model.namesOn);
    constructor.Bind("more_open", &model.moreOpen);

    constructor.Bind("label_inventory", &model.labelInventory);
    constructor.Bind("label_character", &model.labelCharacter);
    constructor.Bind("label_chat", &model.labelChat);
    constructor.Bind("label_helper", &model.labelHelper);
    constructor.Bind("label_names", &model.labelNames);
    constructor.Bind("label_more", &model.labelMore);
    constructor.Bind("label_map", &model.labelMap);
    constructor.Bind("label_move", &model.labelMove);
    constructor.Bind("label_party", &model.labelParty);
    constructor.Bind("label_guild", &model.labelGuild);
    constructor.Bind("label_friends", &model.labelFriends);
    constructor.Bind("label_quests", &model.labelQuests);
    constructor.Bind("label_helper_config", &model.labelHelperConfig);
    constructor.Bind("label_camera", &model.labelCamera);
    constructor.Bind("label_menu", &model.labelMenu);
    constructor.Bind("label_pick", &model.labelPick);

    // A mouse click on a button (a desktop trying the touch controls); fingers come through ControlAt.
    constructor.BindEventCallback("touch_click",
                                  [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                                  {
                                      if (!arguments.empty())
                                          OnClick(arguments[0].Get<Rml::String>());
                                  });
}

void TouchHud::SyncModel()
{
    if (Hero == nullptr || g_pSkillList == nullptr || g_pNameWindow == nullptr)
        return;
    SyncSkills();
    SyncField(m_view.Binder(), &Model::helperActive, "helper_active", MUHelper::g_MuHelper.IsActive());
    SyncField(m_view.Binder(), &Model::namesOn, "names_on", g_pNameWindow->IsShowingItemNames());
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
}

void TouchHud::SyncLabels()
{
    auto& binder = m_view.Binder();
    SyncField(binder, &Model::labelInventory, "label_inventory", Narrow(I18N::Game::TouchInventory));
    SyncField(binder, &Model::labelCharacter, "label_character", Narrow(I18N::Game::TouchCharacter));
    SyncField(binder, &Model::labelChat, "label_chat", Narrow(I18N::Game::TouchChat));
    SyncField(binder, &Model::labelHelper, "label_helper", Narrow(I18N::Game::TouchHelper));
    SyncField(binder, &Model::labelNames, "label_names", Narrow(I18N::Game::TouchNames));
    SyncField(binder, &Model::labelMore, "label_more", Narrow(I18N::Game::TouchMore));
    SyncField(binder, &Model::labelMap, "label_map", Narrow(I18N::Game::TouchMap));
    SyncField(binder, &Model::labelMove, "label_move", Narrow(I18N::Game::TouchMove));
    SyncField(binder, &Model::labelParty, "label_party", Narrow(I18N::Game::TouchParty));
    SyncField(binder, &Model::labelGuild, "label_guild", Narrow(I18N::Game::TouchGuild));
    SyncField(binder, &Model::labelFriends, "label_friends", Narrow(I18N::Game::TouchFriends));
    SyncField(binder, &Model::labelQuests, "label_quests", Narrow(I18N::Game::TouchQuests));
    SyncField(binder, &Model::labelHelperConfig, "label_helper_config", Narrow(I18N::Game::TouchHelperConfig));
    SyncField(binder, &Model::labelCamera, "label_camera", Narrow(I18N::Game::TouchCamera));
    SyncField(binder, &Model::labelMenu, "label_menu", Narrow(I18N::Game::TouchMenu));
    SyncField(binder, &Model::labelPick, "label_pick", Narrow(I18N::Game::TouchPick));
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

void TouchHud::Act(TouchControl control)
{
    if (control == TouchControl::More)
    {
        SetMoreOpen(!m_view.GetModel().moreOpen);
        return;
    }
    // Any other tap closes the popover, as a menu closes: a row in it, another button, or the
    // screen behind it, which does nothing else.
    SetMoreOpen(false);
    if (control != TouchControl::Dismiss)
        Actions::Press(control);
}

bool TouchHud::ClosePopover()
{
    if (VisibleDocument() == nullptr || !m_view.GetModel().moreOpen)
        return false;
    SetMoreOpen(false);
    return true;
}

bool ClosePopover()
{
    return g_touchHud.ClosePopover();
}

void TouchHud::SetMoreOpen(bool open)
{
    SyncField(m_view.Binder(), &Model::moreOpen, "more_open", open);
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
    Actions::ReleaseAll();
    Core::Input::Touch::SetControlProvider(nullptr);
}

Rml::ElementDocument* TouchHud::VisibleDocument() const
{
    Rml::ElementDocument* document = m_view.Document();
    return document != nullptr && document->IsVisible() ? document : nullptr;
}
} // namespace UI::Touch
