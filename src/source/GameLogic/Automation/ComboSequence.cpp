#include "stdafx.h"
#include "GameLogic/Automation/ComboSequence.h"

#include <algorithm>
#include <numeric>
#include <utility>

namespace GameLogic::Automation
{
namespace
{
constexpr std::array FirstSkills = {AT_SKILL_SLASH, AT_SKILL_CYCLONE, AT_SKILL_LUNGE, AT_SKILL_FALLING_SLASH,
                                    AT_SKILL_UPPERCUT};
// The first a hero has fills an empty step, so the two whose swing agility does not speed up come last.
constexpr std::array SecondSkills = {AT_SKILL_TWISTING_SLASH, AT_SKILL_DEATHSTAB, AT_SKILL_RAGEFUL_BLOW,
                                     AT_SKILL_STRIKE_OF_DESTRUCTION};
constexpr std::array ThirdSkills = {AT_SKILL_TWISTING_SLASH, AT_SKILL_DEATHSTAB, AT_SKILL_RAGEFUL_BLOW};

constexpr int SecondStep = 1;
constexpr int ThirdStep = 2;

// After this long the server no longer completes a started combo (three seconds there), so it starts over.
constexpr auto ComboLifetime = std::chrono::milliseconds(2900);

bool TakesSkill(int step, ActionSkillType skill)
{
    return std::ranges::count(ComboSkillsForStep(step), skill) > 0;
}

// The skill at the other of the two late steps, which may not be the same; none for the first step.
ActionSkillType OtherLateSkill(const ComboSetup& setup, int step)
{
    if (step == SecondStep)
        return setup.skills[ThirdStep];
    return step == ThirdStep ? setup.skills[SecondStep] : AT_SKILL_UNDEFINED;
}
} // namespace

std::span<const ActionSkillType> ComboSkillsForStep(int step)
{
    switch (step)
    {
    case 0:
        return FirstSkills;
    case SecondStep:
        return SecondSkills;
    case ThirdStep:
        return ThirdSkills;
    default:
        return {};
    }
}

ComboSetup CompleteCombo(ComboSetup setup, const KnowsSkill& hasSkill)
{
    // What the player chose stays before the gaps are filled, so a filled step never takes a chosen skill.
    for (int step = 0; step < ComboStepCount; ++step)
    {
        if (!TakesSkill(step, setup.skills[step]) || !hasSkill(setup.skills[step]))
            setup.skills[step] = AT_SKILL_UNDEFINED;
    }
    if (setup.skills[SecondStep] == setup.skills[ThirdStep])
        setup.skills[ThirdStep] = AT_SKILL_UNDEFINED;

    // The third step takes fewer skills than the second, so it chooses first.
    for (const int step : {0, ThirdStep, SecondStep})
    {
        if (setup.skills[step] != AT_SKILL_UNDEFINED)
            continue;
        for (const ActionSkillType skill : ComboSkillsForStep(step))
        {
            if (hasSkill(skill) && skill != OtherLateSkill(setup, step))
            {
                setup.skills[step] = skill;
                break;
            }
        }
    }
    return setup;
}

bool IsComboComplete(const ComboSetup& setup)
{
    return std::ranges::count(setup.skills, AT_SKILL_UNDEFINED) == 0;
}

ComboSetup WithComboSkill(ComboSetup setup, int step, ActionSkillType skill)
{
    if (step < 0 || step >= ComboStepCount || !TakesSkill(step, skill))
        return setup;
    if (step != 0 && OtherLateSkill(setup, step) == skill)
    {
        const int otherStep = step == SecondStep ? ThirdStep : SecondStep;
        setup.skills[otherStep] = TakesSkill(otherStep, setup.skills[step]) ? setup.skills[step] : AT_SKILL_UNDEFINED;
    }
    setup.skills[step] = skill;
    return setup;
}

ComboSetup WithComboDelay(ComboSetup setup, int delay, int tenths)
{
    if (delay < 0 || delay >= ComboDelayCount)
        return setup;
    const int others = std::accumulate(setup.delaysMs.begin(), setup.delaysMs.end(), 0) - setup.delaysMs[delay];
    const int maximum = std::max(0, ComboDelaysMaximumMs - others);
    setup.delaysMs[delay] = std::clamp(setup.delaysMs[delay] + tenths * ComboDelayStepMs, 0, maximum);
    return setup;
}

void ComboRunner::Reset()
{
    m_step = 0;
}

int ComboRunner::DueStep(const ComboSetup& setup, Clock::time_point now)
{
    if (m_step == 0)
        return 0;
    if (now - m_startedAt > ComboLifetime)
    {
        m_step = 0;
        return 0;
    }
    const auto wait = std::chrono::milliseconds(setup.delaysMs[m_step - 1]);
    return now - m_lastCastAt >= wait ? m_step : -1;
}

void ComboRunner::OnCast(Clock::time_point now)
{
    if (m_step == 0)
        m_startedAt = now;
    m_lastCastAt = now;
    m_step = (m_step + 1) % ComboStepCount;
}
} // namespace GameLogic::Automation
