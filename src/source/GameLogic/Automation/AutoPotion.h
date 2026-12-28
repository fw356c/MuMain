// Which potion hotkeys drink by themselves, and whose turn it is. The server takes one potion at a time and then
// waits half a second for the next of any kind, so the hotkeys that need to drink take turns: a mana potion is not
// left waiting behind the life potions of a long fight. Free of game state so it can be unit-tested.
#pragma once

#include <array>
#include <chrono>
#include <optional>

namespace GameLogic::Automation
{
inline constexpr int PotionHotKeyCount = 4;

class AutoPotion
{
public:
    using Clock = std::chrono::steady_clock;
    using Needs = std::array<bool, PotionHotKeyCount>;

    void Toggle(int hotKey);
    void Clear();
    [[nodiscard]] bool IsOn(int hotKey) const;
    [[nodiscard]] bool IsAnyOn() const;

    // The hotkey to drink from now, given which have a potion that would do something; none while the last one's
    // wait lasts.
    [[nodiscard]] std::optional<int> Due(const Needs& needs, Clock::time_point now) const;
    void OnDrunk(int hotKey, Clock::time_point now);

private:
    std::array<bool, PotionHotKeyCount> m_on{};
    int m_last = PotionHotKeyCount - 1;
    std::optional<Clock::time_point> m_drunkAt;
};
} // namespace GameLogic::Automation
