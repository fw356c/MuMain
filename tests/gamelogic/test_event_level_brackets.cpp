#include "GameLogic/Events/EventLevelBrackets.h"

#include "doctest.h"

using GameLogic::Events::FindLevelBracket;
using GameLogic::Events::LevelBrackets;
using GameLogic::Events::LevelEvent;

TEST_CASE("Blood Castle: a level 103 character enters Blood Castle 2, the special classes too")
{
    CHECK(FindLevelBracket(LevelEvent::BloodCastle, false, 103) == 1);
    CHECK(FindLevelBracket(LevelEvent::BloodCastle, true, 103) == 1);
    CHECK(FindLevelBracket(LevelEvent::BloodCastle, true, 111) == 2);
}

TEST_CASE("Blood Castle: the bracket follows the level up to Blood Castle 7, there is no Blood Castle 8")
{
    CHECK(LevelBrackets(LevelEvent::BloodCastle, false).size() == 7);
    CHECK(LevelBrackets(LevelEvent::BloodCastle, true).size() == 7);
    CHECK(FindLevelBracket(LevelEvent::BloodCastle, false, 14) == -1);
    CHECK(FindLevelBracket(LevelEvent::BloodCastle, false, 15) == 0);
    CHECK(FindLevelBracket(LevelEvent::BloodCastle, false, 80) == 0);
    CHECK(FindLevelBracket(LevelEvent::BloodCastle, false, 81) == 1);
    CHECK(FindLevelBracket(LevelEvent::BloodCastle, false, 330) == 5);
    CHECK(FindLevelBracket(LevelEvent::BloodCastle, false, 331) == 6);
    CHECK(FindLevelBracket(LevelEvent::BloodCastle, false, 400) == 6);
    CHECK(FindLevelBracket(LevelEvent::BloodCastle, true, 10) == 0);
    CHECK(FindLevelBracket(LevelEvent::BloodCastle, true, 311) == 6);
}

TEST_CASE("Devil Square: six brackets by level, no Devil Square 7")
{
    CHECK(LevelBrackets(LevelEvent::DevilSquare, false).size() == 6);
    CHECK(FindLevelBracket(LevelEvent::DevilSquare, false, 103) == 0);
    CHECK(FindLevelBracket(LevelEvent::DevilSquare, false, 131) == 1);
    CHECK(FindLevelBracket(LevelEvent::DevilSquare, false, 350) == 5);
    CHECK(FindLevelBracket(LevelEvent::DevilSquare, true, 111) == 1);
    CHECK(FindLevelBracket(LevelEvent::DevilSquare, true, 311) == 5);
}

TEST_CASE("Chaos Castle: six brackets by level, no Chaos Castle 7")
{
    CHECK(LevelBrackets(LevelEvent::ChaosCastle, false).size() == 6);
    CHECK(FindLevelBracket(LevelEvent::ChaosCastle, false, 103) == 1);
    CHECK(FindLevelBracket(LevelEvent::ChaosCastle, false, 300) == 5);
    CHECK(FindLevelBracket(LevelEvent::ChaosCastle, true, 103) == 2);
    CHECK(FindLevelBracket(LevelEvent::ChaosCastle, true, 280) == 5);
}
