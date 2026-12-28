#pragma once

#include "Core/Input/TouchInput.h"
#include "UI/Core/UiExtension.h"
#include "UI/HUD/Touch/TouchControl.h"
#include "UI/HUD/Touch/TouchHudModel.h"
#include "UI/HUD/Touch/TouchJoystick.h"
#include "UI/RmlBridge/RmlThemedView.h"

#include <array>
#include <optional>

namespace UI::Touch
{
// Closes the More popover, the Invasions popover, the skill list or the player menu if one is open: false when there
// was none to close (Escape, the phone's Back key or the back button, then go on to the windows).
bool ClosePopover();
// Whether one of the touch HUD's own popovers (More, Invasions, the skill list...) is open.
[[nodiscard]] bool IsPopoverOpen();

// The touch controls' HUD (touch_controls.rml), shown in the world when the touch controls are on.
// It replaces the PC bar (main_frame.rml), which hides: the hero's status frame top left (class
// emblem, name, level, life, mana, AG, SD), the experience bar along the bottom edge, the joystick
// bottom left, the back button on the left edge, the attack button with the skills round it, the
// Auto (MU Helper) button, the potion strip and pick-up bottom right, and the menu buttons top right
// (docs/touch-controls.md).
//
// A UI extension, so the UI asks it at its fixed points (hover hints, HUD visibility, the main HUD)
// without code of its own for touch, and the touch input's control provider: a finger that lands on
// one of its buttons is the button's until lifted, several at once, while another finger walks. A
// mouse clicks the same buttons through the document's click events, for trying them on a desktop.
class TouchHud final : public mu::ui::UiExtension, public Core::Input::Touch::IControlProvider
{
public:
    // UiExtension
    void AdjustPointerCapabilities(mu::ui::PointerCapabilities& capabilities) const override;
    [[nodiscard]] bool ShowsHoverHints() const override;
    [[nodiscard]] bool ReplacesPcHud() const override;
    void OnContextReleasing(Rml::Context& context) override;
    void OnWindowSystemCreated() override;
    void OnWindowSystemReleased() override;
    void SyncHudVisibility(bool sceneAllowsShow) override;

    // False when none of the popovers nor the skill list was open.
    bool ClosePopover();
    [[nodiscard]] bool IsPopoverOpen() const;

    // IControlProvider
    [[nodiscard]] int ControlAt(float x, float y) override;
    void ControlPressed(int control) override;
    void ControlTouched(int control, float x, float y) override;
    void ControlReleased(int control, bool cancelled) override;
    void Tick() override;

private:
    using Model = TouchHudModel;

    void BindModel(Rml::DataModelConstructor& constructor, Model& model);
    void BindLabels(Rml::DataModelConstructor& constructor, Model& model);
    // The frame grows a line with pets; what the workspace stands under it then moves along.
    void SyncStatusFrameHeight(Rml::ElementDocument* document);
    void SyncModel();
    void SyncSkills();
    void SyncSkillList();
    void SyncInvasions();
    void SyncLabels();
    void ApplyMessageLayout();
    void SetMoreOpen(bool open);
    void SetInvasionsOpen(bool open);
    void SetSkillsOpen(bool open);
    void SetQuickOpen(bool open);
    void SetComboOpen(bool open);
    void SyncCombo();
    void OnComboPicked(int step, int skill);
    void OnComboDelay(int delay, int tenths);
    void BindCombo(Rml::DataModelConstructor& constructor, Model& model);
    void OnQuickPicked(const Rml::String& id);
    void ClosePopovers();
    void OnClick(const Rml::String& controlName);
    void OnSkillPicked(int skillIndex);
    void OnShortcutTapped(int hotKey);
    void OnShortcutCleared(int hotKey);
    void SetAssignedSkill(std::optional<int> skillIndex);
    void OnInvasionPicked(int group, bool header);
    void Act(TouchControl control);
    void SetPressedLook(TouchControl control, bool pressed);
    void ReleaseEverything();
    void Release();
    [[nodiscard]] Rml::ElementDocument* VisibleDocument() const;

    UI::RmlBridge::ThemedView<Model> m_view{"touch_controls",
                                            [this](Rml::DataModelConstructor& constructor, Model& model)
                                            { BindModel(constructor, model); },
                                            {{"Data/Interface/RmlUi/touch_controls.rml"}}};
    // Fingers holding each control, so its pressed look lasts until the last one lifts.
    std::array<int, static_cast<std::size_t>(TouchControl::Count)> m_fingersOn{};
    TouchJoystick m_joystick;
    // The skill tapped in the open list, to go on the next shortcut tapped.
    std::optional<int> m_assignedSkill;
    bool m_labelsSynced = false;
    // The status frame's laid out height, in px: a line more with pets.
    float m_statusFrameHeight = 0.f;
    // The chat was set to the touch layout's few lines once; the player's own setting wins after that.
    bool m_chatShortened = false;
};
} // namespace UI::Touch
