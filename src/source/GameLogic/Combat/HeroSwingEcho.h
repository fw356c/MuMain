#pragma once

#include "Core/Globals/_enum.h"
#include "Engine/Object/PlayerActionState.h"
#include "Engine/Object/w_CharacterInfo.h"

namespace GameLogic::Combat
{
// True when the hero's own swing of a targeted skill starts with the server's answer. Every other skill swings when it
// is cast, and the answer comes a ping later.
inline bool HeroSwingsOnAnswer(int skill, int currentAction)
{
    switch (skill)
    {
    case AT_SKILL_ADD_CRITICAL:
    case AT_SKILL_PARTY_TELEPORT:
    case AT_SKILL_BRAND_OF_SKILL:
    case AT_SKILL_EXPANSION_OF_WIZARDRY:
    case AT_SKILL_EXPANSION_OF_WIZARDRY_STR:
    case AT_SKILL_EXPANSION_OF_WIZARDRY_MASTERY:
    case AT_SKILL_ALICE_SLEEP:
    case AT_SKILL_ALICE_SLEEP_STR:
    case AT_SKILL_ALICE_BLIND:
    case AT_SKILL_ALICE_THORNS:
        return true;
    case AT_SKILL_NOVA:
        // A Nova the server ends by itself finds the hero still charging it.
        return currentAction == PLAYER_SKILL_HELL_BEGIN;
    default:
        return false;
    }
}

// Whether the effects of the skill run along the swing by the clock, or wait for a frame of it.
inline bool EffectsFollowTheClock(int skill)
{
    return skill == AT_SKILL_DEATHSTAB || skill == AT_SKILL_DEATHSTAB_STR || skill == AT_SKILL_IMPALE;
}

// Keeps the hero's animation as it is while the answer to the hero's own cast is handled. The answer would otherwise
// play a swing that is over once more, and the next attack would wait for it. When the swing is over, the effects which
// wait for one of its frames come at once.
class OwnSwingScope
{
public:
    explicit OwnSwingScope(CHARACTER& hero)
        : m_hero(hero), m_currentAction(hero.Object.CurrentAction), m_priorAction(hero.Object.PriorAction),
          m_animationFrame(hero.Object.AnimationFrame), m_priorAnimationFrame(hero.Object.PriorAnimationFrame),
          m_attackTime(hero.AttackTime)
    {
        hero.AttackTime = 0;
    }
    ~OwnSwingScope()
    {
        OBJECT& object = m_hero.Object;
        object.CurrentAction = m_currentAction;
        object.PriorAction = m_priorAction;
        object.AnimationFrame = m_animationFrame;
        object.PriorAnimationFrame = m_priorAnimationFrame;

        const bool effectsStart = m_hero.AttackTime > 0;
        const bool byTheClock = EffectsFollowTheClock(m_hero.Skill);
        // A fast hero gets the next answer before the effects of the last one are through: they go on instead of
        // starting over and over.
        if (!effectsStart || (byTheClock && m_attackTime > 0))
            m_hero.AttackTime = m_attackTime;
        else if (!byTheClock && !Engine::Object::IsSwingAction(m_currentAction))
            m_hero.AttackTime = EffectsNow;
    }
    OwnSwingScope(const OwnSwingScope&) = delete;
    OwnSwingScope& operator=(const OwnSwingScope&) = delete;

private:
    // The attack time at which every effect of an attack has started.
    static constexpr float EffectsNow = 15.f;

    CHARACTER& m_hero;
    unsigned short m_currentAction;
    unsigned short m_priorAction;
    float m_animationFrame;
    float m_priorAnimationFrame;
    float m_attackTime;
};
} // namespace GameLogic::Combat
