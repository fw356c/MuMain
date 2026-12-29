// The pace of the hero's attacks: how fast their swings play, and what the server's answer to a cast does to them.
#include "stdafx.h"
#include "doctest.h"

#include "GameLogic/Combat/AnimationSpeed.h"
#include "GameLogic/Combat/HeroSwingEcho.h"

#include <memory>

using namespace GameLogic::Combat;

namespace
{
constexpr float SwingFrame = 3.0f;

std::unique_ptr<CHARACTER> HeroIn(int action)
{
    auto hero = std::make_unique<CHARACTER>();
    hero->Object.CurrentAction = static_cast<unsigned short>(action);
    hero->Object.AnimationFrame = SwingFrame;
    hero->AttackTime = 0;
    return hero;
}

// What ReceiveMagic does to a character that casts.
void PlayAnswer(CHARACTER& hero, int skill)
{
    const OwnSwingScope ownSwing(hero);
    hero.Skill = static_cast<WORD>(skill);
    hero.Object.CurrentAction = PLAYER_ATTACK_SKILL_SWORD1;
    hero.Object.AnimationFrame = 0;
    hero.AttackTime = 1;
}
} // namespace

TEST_CASE("More speed never slows a swing down [gamelogic][hero-swing]")
{
    constexpr int HighestSpeed = 3300;
    for (int speed = 1; speed <= HighestSpeed; ++speed)
    {
        REQUIRE(AttackAnimationGain(speed) >= AttackAnimationGain(speed - 1));
        REQUIRE(MagicAnimationGain(speed) >= MagicAnimationGain(speed - 1));
    }
    CHECK(AttackAnimationGain(100) == doctest::Approx(0.4f));
    CHECK(MagicAnimationGain(100) == doctest::Approx(0.2f));
}

TEST_CASE("The answer to the hero's own cast leaves their animation alone [gamelogic][hero-swing]")
{
    const auto hero = HeroIn(PLAYER_ATTACK_SKILL_SWORD2);
    PlayAnswer(*hero, AT_SKILL_CYCLONE);
    CHECK(hero->Object.CurrentAction == PLAYER_ATTACK_SKILL_SWORD2);
    CHECK(hero->Object.AnimationFrame == SwingFrame);
    CHECK(hero->AttackTime == 1);
}

TEST_CASE("An answer after the swing shows its effects at once [gamelogic][hero-swing]")
{
    constexpr float EveryEffectStarted = 15.0f;
    const auto hero = HeroIn(PLAYER_STOP_SWORD);
    PlayAnswer(*hero, AT_SKILL_CYCLONE);
    CHECK(hero->Object.CurrentAction == PLAYER_STOP_SWORD);
    CHECK(hero->AttackTime == EveryEffectStarted);
}

TEST_CASE("Death Stab's effects run through several fast answers [gamelogic][hero-swing]")
{
    constexpr float Running = 6.0f;
    const auto hero = HeroIn(PLAYER_STOP_SWORD);
    PlayAnswer(*hero, AT_SKILL_DEATHSTAB);
    CHECK(hero->AttackTime == 1);
    hero->AttackTime = Running;
    PlayAnswer(*hero, AT_SKILL_DEATHSTAB);
    CHECK(hero->AttackTime == Running);
}

TEST_CASE("Only the skills without a swing of their own start it with the answer [gamelogic][hero-swing]")
{
    CHECK(HeroSwingsOnAnswer(AT_SKILL_ADD_CRITICAL, PLAYER_STOP_SWORD));
    CHECK_FALSE(HeroSwingsOnAnswer(AT_SKILL_DEATHSTAB, PLAYER_STOP_SWORD));
    // A Nova the server ends finds the hero charging; one the hero let go is swinging already.
    CHECK(HeroSwingsOnAnswer(AT_SKILL_NOVA, PLAYER_SKILL_HELL_BEGIN));
    CHECK_FALSE(HeroSwingsOnAnswer(AT_SKILL_NOVA, PLAYER_SKILL_HELL_START));
}
