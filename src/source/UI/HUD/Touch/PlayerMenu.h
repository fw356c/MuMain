// The touch controls' player menu (docs/touch-controls.md, The player menu). The PC's command window (D) arms a
// command and then wants a click on a player, which a finger cannot do; with the touch controls on, a finger held
// still on another player opens a small framed menu beside them instead, titled with their name and guild, with a
// button for each of the window's commands that makes sense for them (PlayerCommands.h). Each button runs the command
// window's own code (the same requests to the server, the same refusals in the system messages). A command the window
// gives only within its reach walks the hero to the player first. A tap outside, Back or a command closes it.
//
// A UI extension that shows nothing without the touch controls.
#pragma once

#include "UI/Core/UiExtension.h"
#include "UI/HUD/Touch/PlayerCommands.h"
#include "UI/HUD/Touch/PlayerMenuModel.h"
#include "UI/RmlBridge/RmlThemedView.h"

#include <chrono>
#include <optional>

namespace UI::Touch
{
// Whether a hold on the character opens the player menu: another player the command window acts on, outside the
// battle zones, where the window does not open, and while the PvP button is off, so a finger that rests on an enemy
// opens nothing over the fight (a hold there casts the skill, as on a monster).
[[nodiscard]] bool OffersPlayerMenu(int characterIndex);
// Opens the menu for the character, if it offers one.
void OpenPlayerMenu(int characterIndex);
// A finger pressed on the world: the walk to a player for a command ends.
void OnWorldPressed();
// Closes the menu; false when it was not open (Escape and the phone's Back key then go on).
bool ClosePlayerMenu();

class PlayerMenu final : public mu::ui::UiExtension
{
public:
    // UiExtension
    [[nodiscard]] std::span<const UI::RmlBridge::DocumentPlacement> DocumentPlacements() const override;
    void OnContextReleasing(Rml::Context& context) override;
    void OnWindowSystemReleased() override;
    [[nodiscard]] bool TakesWindowMouseInput() override;

    void Open(int characterIndex);
    bool Close();
    void CancelWalk();

private:
    using Model = PlayerMenuModel;
    using Clock = std::chrono::steady_clock;

    // A command waiting for the hero to reach the player.
    struct Approach
    {
        PlayerCommand command = PlayerCommand::Count;
        int playerKey = -1;
        Clock::time_point giveUpAt{};
        Clock::time_point nextWalkAt{};
    };

    void BindModel(Rml::DataModelConstructor& constructor, Model& model);
    void Show(int characterIndex);
    void Hide();
    void Sync();
    void SyncContent(int characterIndex);
    void Place(int characterIndex);
    void Choose(PlayerCommand command);
    void StepApproach();
    void Release();

    UI::RmlBridge::ThemedView<Model> m_view{"touch_player_menu",
                                            [this](Rml::DataModelConstructor& constructor, Model& model)
                                            { BindModel(constructor, model); },
                                            {{"Data/Interface/RmlUi/touch_player_menu.rml"}}};
    // The player the menu is open for; -1 while closed.
    int m_playerKey = -1;
    // A button tapped, done in the next frame's input (RmlUi reports it while it handles the event).
    std::optional<PlayerCommand> m_pendingCommand;
    bool m_pendingClose = false;
    // The player a hold asked the menu for, opened in the next frame's UI work; -1 for none.
    int m_pendingOpenKey = -1;
    std::optional<Approach> m_approach;
};
} // namespace UI::Touch
