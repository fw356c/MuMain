#include "stdafx.h"
#include "doctest.h"

#include "Engine/Object/PlayerActionState.h"
#include "Engine/Object/ZzzInterface.h"
#include "GameLogic/Automation/Attack.h"

extern int SelectedCharacter;

namespace
{
constexpr int Monster = 7;

// The auto attack's globals, put back after the test.
struct AutoAttackScope
{
    int previousAttacking = Attacking;
    int previousSelection = SelectedCharacter;

    ~AutoAttackScope()
    {
        Attacking = previousAttacking;
        SelectedCharacter = previousSelection;
    }
};
} // namespace

TEST_CASE("standing or walking on a mount is no swing")
{
    using Engine::Object::IsSwingAction;
    CHECK_FALSE(IsSwingAction(PLAYER_FENRIR_STAND));
    CHECK_FALSE(IsSwingAction(PLAYER_FENRIR_STAND_TWO_SWORD));
    CHECK_FALSE(IsSwingAction(PLAYER_FENRIR_RUN));
    CHECK_FALSE(IsSwingAction(PLAYER_DARKLORD_STAND));
    CHECK_FALSE(IsSwingAction(PLAYER_RUN_RIDE_HORSE));
    CHECK_FALSE(IsSwingAction(PLAYER_STOP_TWO_HAND_SWORD_TWO));
    CHECK_FALSE(IsSwingAction(PLAYER_RAGE_FENRIR_WALK));
    CHECK_FALSE(IsSwingAction(PLAYER_STOP_MALE));
}

TEST_CASE("attacks are swings, on foot and mounted")
{
    using Engine::Object::IsSwingAction;
    CHECK(IsSwingAction(PLAYER_ATTACK_FIST));
    CHECK(IsSwingAction(PLAYER_ATTACK_SWORD_RIGHT1));
    CHECK(IsSwingAction(PLAYER_FENRIR_ATTACK_TWO_SWORD));
}

TEST_CASE("releasing the auto attack forgets its monster")
{
    const AutoAttackScope scope;
    Attacking = 1;
    SelectedCharacter = Monster;
    GameLogic::Automation::ReleaseAutoAttack();
    CHECK(Attacking == -1);
    CHECK(SelectedCharacter == -1);
}

TEST_CASE("without an auto attack the selection stays")
{
    const AutoAttackScope scope;
    Attacking = -1;
    SelectedCharacter = Monster;
    GameLogic::Automation::ReleaseAutoAttack();
    CHECK(SelectedCharacter == Monster);
}

TEST_CASE("pausing the auto attack stops the swings and keeps the monster")
{
    const AutoAttackScope scope;
    Attacking = 1;
    SelectedCharacter = Monster;
    GameLogic::Automation::PauseAutoAttack();
    CHECK(Attacking == 0);
    CHECK(SelectedCharacter == Monster);
}

TEST_CASE("pausing leaves a repeated skill alone")
{
    const AutoAttackScope scope;
    Attacking = 2;
    GameLogic::Automation::PauseAutoAttack();
    CHECK(Attacking == 2);
}
