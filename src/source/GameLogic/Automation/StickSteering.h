// The math of walking with an on-screen stick: which way on the ground a direction on the screen
// points, and the tile a few steps ahead that way. Free of game state so it can be unit-tested;
// StickWalk.h feeds it the camera and walks.
#pragma once

#include <optional>

namespace GameLogic::Automation
{
// A 2D vector: on the screen in window units (x right, y down), or on the ground in world units
// (the terrain's x and y).
struct PlaneVector
{
    float x = 0.f;
    float y = 0.f;
};

// The ground direction, of unit length, that shows on the screen as `screenDirection`, given where
// one world unit along the ground's x and along its y move on the screen (`screenPerGroundX`,
// `screenPerGroundY`: the camera's view of the ground round the hero). It inverts that view, so
// "up" on the screen is away from the camera whatever its yaw and pitch, and a mirrored view stays
// right. Nothing for a zero screen direction or a ground seen edge-on.
[[nodiscard]] std::optional<PlaneVector> GroundDirectionFor(PlaneVector screenDirection, PlaneVector screenPerGroundX,
                                                            PlaneVector screenPerGroundY);

struct TileStep
{
    int dx = 0;
    int dy = 0;

    friend bool operator==(const TileStep&, const TileStep&) = default;
};

// The tile offset `tiles` ahead along a unit ground direction, to the nearest tile on each axis;
// never zero for a non-zero direction, so a walk always has somewhere to go.
[[nodiscard]] TileStep TilesAhead(PlaneVector groundDirection, float tiles);

// How far ahead, in tiles, a stick walk aims, and how close the character comes to that tile before
// it aims further: a few tiles keep the walk smooth and its packets few, and a released stick stops
// within one.
inline constexpr float StickLookAheadTiles = 4.f;
inline constexpr int StickRefreshTiles = 2;

// Whether a stick walk keeps the tile it aims at: the stick points about the same way as when the
// tile was chosen (`chosenDirection`, `groundDirection`, unit ground directions) and the character
// is still more than StickRefreshTiles from it (`stepsLeft`, from the character to the tile).
[[nodiscard]] bool KeepsStickTarget(PlaneVector chosenDirection, PlaneVector groundDirection, TileStep stepsLeft);
} // namespace GameLogic::Automation
