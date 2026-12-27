#include "stdafx.h"
#include "doctest.h"

#include "Engine/Object/ZzzCharacter.h"

namespace
{
constexpr int Row = 100;
constexpr int FirstTile = 50;
constexpr int PathTiles = 5;

// Another player on the way from FirstTile to the right, leaving tile `current` of the path.
void WalkRight(CHARACTER& c, int current)
{
    for (int tile = 0; tile < PathTiles; ++tile)
    {
        c.Path.PathX[tile] = static_cast<BYTE>(FirstTile + tile);
        c.Path.PathY[tile] = Row;
    }
    c.Path.PathNum = PathTiles;
    c.Path.CurrentPath = current;
    c.Path.CurrentPathFloat = 2;
    c.PositionX = FirstTile + current + 1;
    c.PositionY = Row;
    c.TargetY = Row;
    c.Movement = true;
    c.JumpTime = 1;
}
} // namespace

TEST_CASE("an observed walk cut short at the tile being stepped onto finishes that step")
{
    CHARACTER c;
    WalkRight(c, 1);
    c.TargetX = c.PositionX;

    CHECK(StartObservedWalk(&c));
    CHECK(c.Movement);
    CHECK(c.JumpTime == 0);
    CHECK(c.Path.PathNum == 3);
    CHECK(c.Path.CurrentPath == 1);
    CHECK(c.Path.CurrentPathFloat == 2);
}

TEST_CASE("an observed walk cut short further ahead keeps its pace on the same path")
{
    CHARACTER c;
    WalkRight(c, 0);
    c.TargetX = FirstTile + 3;

    CHECK(StartObservedWalk(&c));
    CHECK(c.Path.PathNum == 4);
    CHECK(c.Path.CurrentPath == 0);
    CHECK(c.Path.CurrentPathFloat == 2);
}
