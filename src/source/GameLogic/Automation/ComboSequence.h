// The Blade Knight's combo as a sequence of three skills with a wait between them, for the touch controls' Combo
// button (docs/touch-controls.md). The server decides whether a combo lands; these are its rules (OpenMU,
// SkillsInitializer.CreateSkillCombos and ComboStateMachine): which skills each step takes, that the second and third
// skill differ, and that all three come within three seconds. Free of game state so it can be unit-tested.
#pragma once

#include <array>
#include <chrono>
#include <functional>
#include <span>

#include "Core/Globals/_enum.h"

namespace GameLogic::Automation
{
inline constexpr int ComboStepCount = 3;
inline constexpr int ComboDelayCount = ComboStepCount - 1;

// The waits are set in tenths of a second. Together they stay well below the server's three seconds, as each skill
// also takes the way to the server.
inline constexpr int ComboDelayStepMs = 100;
inline constexpr int ComboDelaysMaximumMs = 2400;

struct ComboSetup
{
    std::array<ActionSkillType, ComboStepCount> skills{AT_SKILL_UNDEFINED, AT_SKILL_UNDEFINED, AT_SKILL_UNDEFINED};
    // From the first skill to the second, and from the second to the third. 0: as soon as the swing ends.
    std::array<int, ComboDelayCount> delaysMs{};

    bool operator==(const ComboSetup&) const = default;
};

// The skills the server takes at a step (0-2).
[[nodiscard]] std::span<const ActionSkillType> ComboSkillsForStep(int step);

using KnowsSkill = std::function<bool(ActionSkillType)>;

// The setup with every step that is not set, or whose skill the hero does not have (another weapon), filled with the
// first skill of the hero that fits. A step nothing fits stays AT_SKILL_UNDEFINED.
[[nodiscard]] ComboSetup CompleteCombo(ComboSetup setup, const KnowsSkill& hasSkill);
[[nodiscard]] bool IsComboComplete(const ComboSetup& setup);

// Puts a skill at a step. The skill of the other late step makes room when it is the same one: the two swap.
// Nothing changes when the step does not take the skill.
[[nodiscard]] ComboSetup WithComboSkill(ComboSetup setup, int step, ActionSkillType skill);
// Lengthens (or shortens) a wait by some tenths of a second, within what both may take together.
[[nodiscard]] ComboSetup WithComboDelay(ComboSetup setup, int delay, int tenths);

// Which skill comes next while the button is held.
class ComboRunner
{
public:
    using Clock = std::chrono::steady_clock;

    void Reset();
    // The step (0-2) to cast now, or -1 while its wait lasts. A combo that took too long starts over.
    [[nodiscard]] int DueStep(const ComboSetup& setup, Clock::time_point now);
    // The due step's skill was cast.
    void OnCast(Clock::time_point now);

private:
    int m_step = 0;
    Clock::time_point m_startedAt{};
    Clock::time_point m_lastCastAt{};
};
} // namespace GameLogic::Automation
