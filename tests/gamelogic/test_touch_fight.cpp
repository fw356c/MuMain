// The touch controls' fight helpers that hold no game state: the Combo button's sequence and the potions that drink by
// themselves.
#include "stdafx.h"
#include "doctest.h"

#include "GameLogic/Automation/AutoPotion.h"
#include "GameLogic/Automation/ComboSequence.h"
#include "GameLogic/Automation/StuckWatch.h"
#include "GameLogic/Skills/SkillRoles.h"

#include <initializer_list>
#include <vector>

using namespace GameLogic::Automation;
using namespace std::chrono_literals;

namespace
{
KnowsSkill Knows(std::vector<ActionSkillType> skills)
{
    return [skills = std::move(skills)](ActionSkillType skill)
    { return std::ranges::count(skills, skill) > 0; };
}

const KnowsSkill KnowsAll = Knows({AT_SKILL_SLASH, AT_SKILL_CYCLONE, AT_SKILL_TWISTING_SLASH, AT_SKILL_RAGEFUL_BLOW,
                                 AT_SKILL_DEATHSTAB, AT_SKILL_STRIKE_OF_DESTRUCTION});
} // namespace

TEST_CASE("An unset combo takes the hero's skills in the server's order [gamelogic][touch-combo]")
{
    const ComboSetup setup = CompleteCombo({}, KnowsAll);
    CHECK(IsComboComplete(setup));
    CHECK(setup.skills[0] == AT_SKILL_SLASH);
    CHECK(setup.skills[1] != setup.skills[2]);
    // Rageful Blow and Strike of Destruction swing slowly whatever the agility.
    CHECK(setup.skills[1] == AT_SKILL_DEATHSTAB);
    CHECK(setup.skills[2] == AT_SKILL_TWISTING_SLASH);
}

TEST_CASE("A combo needs a skill for each step [gamelogic][touch-combo]")
{
    CHECK_FALSE(IsComboComplete(CompleteCombo({}, Knows({AT_SKILL_SLASH, AT_SKILL_TWISTING_SLASH}))));
    CHECK_FALSE(IsComboComplete(CompleteCombo({}, Knows({AT_SKILL_TWISTING_SLASH, AT_SKILL_RAGEFUL_BLOW}))));
    // Strike of Destruction only fits the second step, so the one other skill is left for the third.
    CHECK(IsComboComplete(
        CompleteCombo({}, Knows({AT_SKILL_CYCLONE, AT_SKILL_TWISTING_SLASH, AT_SKILL_STRIKE_OF_DESTRUCTION}))));
}

TEST_CASE("Another weapon's first skill stands in for the chosen one [gamelogic][touch-combo]")
{
    ComboSetup chosen = CompleteCombo({}, KnowsAll);
    chosen = WithComboSkill(chosen, 0, AT_SKILL_SLASH);
    const ComboSetup setup =
        CompleteCombo(chosen, Knows({AT_SKILL_CYCLONE, AT_SKILL_TWISTING_SLASH, AT_SKILL_RAGEFUL_BLOW, AT_SKILL_DEATHSTAB}));
    CHECK(setup.skills[0] == AT_SKILL_CYCLONE);
    CHECK(setup.skills[1] == chosen.skills[1]);
    CHECK(setup.skills[2] == chosen.skills[2]);
}

TEST_CASE("Choosing the other late step's skill swaps the two [gamelogic][touch-combo]")
{
    ComboSetup setup;
    setup.skills = {AT_SKILL_SLASH, AT_SKILL_RAGEFUL_BLOW, AT_SKILL_DEATHSTAB};
    setup = WithComboSkill(setup, 1, AT_SKILL_DEATHSTAB);
    CHECK(setup.skills[1] == AT_SKILL_DEATHSTAB);
    CHECK(setup.skills[2] == AT_SKILL_RAGEFUL_BLOW);

    // Strike of Destruction can't move to the third step, which is filled again instead.
    setup.skills = {AT_SKILL_SLASH, AT_SKILL_STRIKE_OF_DESTRUCTION, AT_SKILL_DEATHSTAB};
    setup = CompleteCombo(WithComboSkill(setup, 1, AT_SKILL_DEATHSTAB), KnowsAll);
    CHECK(IsComboComplete(setup));
    CHECK(setup.skills[1] == AT_SKILL_DEATHSTAB);
    CHECK(setup.skills[2] != AT_SKILL_DEATHSTAB);

    // A skill the step does not take changes nothing.
    CHECK(WithComboSkill(setup, 2, AT_SKILL_STRIKE_OF_DESTRUCTION) == setup);
    CHECK(WithComboSkill(setup, 0, AT_SKILL_DEATHSTAB) == setup);
}

TEST_CASE("The waits stay within what the server gives a combo [gamelogic][touch-combo]")
{
    ComboSetup setup = WithComboDelay({}, 0, 100);
    CHECK(setup.delaysMs[0] == ComboDelaysMaximumMs);
    CHECK(WithComboDelay(setup, 1, 1).delaysMs[1] == 0);
    setup = WithComboDelay(setup, 0, -100);
    CHECK(setup.delaysMs[0] == 0);
    CHECK(WithComboDelay(setup, 1, 3).delaysMs[1] == 300);
}

TEST_CASE("A held combo casts its steps in order, each after its wait [gamelogic][touch-combo]")
{
    ComboSetup setup = CompleteCombo({}, KnowsAll);
    setup.delaysMs = {500, 0};
    ComboRunner runner;
    const ComboRunner::Clock::time_point start{100s};
    CHECK(runner.DueStep(setup, start) == 0);
    runner.OnCast(start);
    CHECK(runner.DueStep(setup, start + 400ms) == -1);
    CHECK(runner.DueStep(setup, start + 500ms) == 1);
    runner.OnCast(start + 500ms);
    CHECK(runner.DueStep(setup, start + 500ms) == 2);
    runner.OnCast(start + 900ms);
    CHECK(runner.DueStep(setup, start + 900ms) == 0);

    // Too late for the server: from the start again.
    runner.OnCast(start + 1s);
    CHECK(runner.DueStep(setup, start + 5s) == 0);
}

TEST_CASE("Automatic potions take turns, one at a time [gamelogic][auto-potion]")
{
    AutoPotion potions;
    const AutoPotion::Clock::time_point start{100s};
    const AutoPotion::Needs both{true, true, false, false};
    CHECK_FALSE(potions.IsAnyOn());
    CHECK_FALSE(potions.Due(both, start).has_value());

    potions.Toggle(0);
    potions.Toggle(1);
    CHECK(potions.Due(both, start) == 0);
    potions.OnDrunk(0, start);
    CHECK_FALSE(potions.Due(both, start + 400ms).has_value());
    CHECK(potions.Due(both, start + 600ms) == 1);
    potions.OnDrunk(1, start + 600ms);
    CHECK(potions.Due(both, start + 1200ms) == 0);
    // Only the slot that has something to fill drinks.
    CHECK(potions.Due({false, true, false, false}, start + 1200ms) == 1);
    CHECK_FALSE(potions.Due({}, start + 1200ms).has_value());

    potions.Toggle(0);
    CHECK_FALSE(potions.IsOn(0));
    potions.Clear();
    CHECK_FALSE(potions.IsAnyOn());
}

TEST_CASE("A summon is cast without a target, an attack is not [gamelogic][touch-attack]")
{
    using GameLogic::Skills::Roles::NeedsNoTarget;
    CHECK(NeedsNoTarget(AT_SKILL_SUMMON));
    CHECK(NeedsNoTarget(AT_SKILL_SUMMON + 6));
    CHECK(NeedsNoTarget(AT_SKILL_SWELL_LIFE));
    CHECK(NeedsNoTarget(AT_SKILL_RECOVER));
    CHECK(NeedsNoTarget(AT_SKILL_BLOCKING));
    CHECK_FALSE(NeedsNoTarget(AT_SKILL_SUMMON - 1));
    CHECK_FALSE(NeedsNoTarget(AT_SKILL_DEATHSTAB));
    CHECK_FALSE(NeedsNoTarget(AT_SKILL_NOVA));
}

TEST_CASE("A hero the stick does not move is reported, and again while it lasts [gamelogic][touch-stick]")
{
    const StuckWatch::Clock::time_point start{};
    StuckWatch watch;
    CHECK_FALSE(watch.IsReportDue(5250.f, 8350.f, start));
    CHECK_FALSE(watch.IsReportDue(5250.f, 8350.f, start + 1400ms));
    CHECK(watch.IsReportDue(5250.f, 8350.f, start + 1500ms));
    CHECK(watch.StandingFor(start + 1500ms) == 1500ms);
    CHECK_FALSE(watch.IsReportDue(5250.f, 8350.f, start + 1516ms));
    CHECK(watch.IsReportDue(5250.f, 8350.f, start + 6500ms));

    // A step, or a released stick, starts the wait over.
    CHECK_FALSE(watch.IsReportDue(5260.f, 8350.f, start + 6600ms));
    CHECK_FALSE(watch.IsReportDue(5260.f, 8350.f, start + 8000ms));
    watch.Reset();
    CHECK_FALSE(watch.IsReportDue(5260.f, 8350.f, start + 8200ms));
    CHECK_FALSE(watch.IsReportDue(5260.f, 8350.f, start + 9600ms));
}
