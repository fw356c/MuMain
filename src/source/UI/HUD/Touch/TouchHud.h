#pragma once

#include "Core/Input/TouchInput.h"
#include "UI/Core/UiExtension.h"
#include "UI/HUD/Touch/TouchControl.h"
#include "UI/RmlBridge/RmlThemedView.h"

#include <array>

namespace UI::Touch
{
// Closes the More popover if it is open: false when there was none to close (Escape, the phone's
// Back key, then goes on to the windows).
bool ClosePopover();

// The touch controls' on-screen buttons (touch_controls.rml), shown in the world when the touch
// controls are on: the attack button and the skill buttons around it, picking up, and the buttons
// that open the windows. The PC HUD stays as it is, its potion and skill slots taking taps; these
// buttons only add what a keyboard and a right button gave (docs/touch-controls.md).
//
// A UI extension, so the UI asks it at its fixed points (hover hints, HUD visibility) without code
// of its own for touch, and the touch input's control provider: a finger that lands on one of its
// buttons is the button's until lifted, several at once, while another finger walks. A mouse
// clicks the same buttons through the document's click events, for trying them on a desktop.
class TouchHud final : public mu::ui::UiExtension, public Core::Input::Touch::IControlProvider
{
public:
    // UiExtension
    void AdjustPointerCapabilities(mu::ui::PointerCapabilities& capabilities) const override;
    [[nodiscard]] bool ShowsHoverHints() const override;
    void OnContextReleasing(Rml::Context& context) override;
    void OnWindowSystemCreated() override;
    void OnWindowSystemReleased() override;
    void SyncHudVisibility(bool sceneAllowsShow) override;

    // False when the popover was not open.
    bool ClosePopover();

    // IControlProvider
    [[nodiscard]] int ControlAt(float x, float y) override;
    void ControlPressed(int control) override;
    void ControlReleased(int control, bool cancelled) override;
    void Tick() override;

private:
    struct Model
    {
        Rml::String attackIcon = "none";
        float attackCooldown = 0.0f;
        Rml::String skill1Icon = "none", skill2Icon = "none", skill3Icon = "none", skill4Icon = "none",
                    skill5Icon = "none";
        bool skill1Selected = false, skill2Selected = false, skill3Selected = false, skill4Selected = false,
             skill5Selected = false;
        // Each hotkey's place on the arc round the attack button, the ones with a skill closing up;
        // -1 for a hotkey without one (its button hides).
        int skill1Arc = -1, skill2Arc = -1, skill3Arc = -1, skill4Arc = -1, skill5Arc = -1;
        bool helperActive = false;
        bool namesOn = false;
        bool moreOpen = false;

        Rml::String labelInventory, labelCharacter, labelChat, labelHelper, labelNames, labelMore, labelMap, labelMove,
            labelParty, labelGuild, labelFriends, labelQuests, labelHelperConfig, labelCamera, labelMenu, labelPick;
    };

    void BindModel(Rml::DataModelConstructor& constructor, Model& model);
    void SyncModel();
    void SyncSkills();
    void SyncLabels();
    void SetMoreOpen(bool open);
    void OnClick(const Rml::String& controlName);
    void Act(TouchControl control);
    void SetPressedLook(TouchControl control, bool pressed);
    void ReleaseEverything();
    [[nodiscard]] Rml::ElementDocument* VisibleDocument() const;

    UI::RmlBridge::ThemedView<Model> m_view{"touch_controls",
                                            [this](Rml::DataModelConstructor& constructor, Model& model)
                                            { BindModel(constructor, model); },
                                            {{"Data/Interface/RmlUi/touch_controls.rml"}}};
    // Fingers holding each control, so its pressed look lasts until the last one lifts.
    std::array<int, static_cast<std::size_t>(TouchControl::Count)> m_fingersOn{};
    bool m_labelsSynced = false;
};
} // namespace UI::Touch
