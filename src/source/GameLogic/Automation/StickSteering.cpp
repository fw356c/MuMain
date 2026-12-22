#include "GameLogic/Automation/StickSteering.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace GameLogic::Automation
{
namespace
{
// Below this the view's determinant counts as zero: the ground seen edge-on.
constexpr float EdgeOnDeterminant = 1e-6f;
constexpr float ZeroLength = 1e-6f;
// The stick turned less than about 20 degrees: the walk keeps its tile (cos 20 degrees).
constexpr float SameDirectionCosine = 0.94f;

float LengthOf(PlaneVector vector)
{
    return std::hypot(vector.x, vector.y);
}
} // namespace

std::optional<PlaneVector> GroundDirectionFor(PlaneVector screenDirection, PlaneVector screenPerGroundX,
                                              PlaneVector screenPerGroundY)
{
    if (LengthOf(screenDirection) < ZeroLength)
        return std::nullopt;
    // screen = groundX * screenPerGroundX + groundY * screenPerGroundY: solve the 2x2 system.
    const float determinant = screenPerGroundX.x * screenPerGroundY.y - screenPerGroundY.x * screenPerGroundX.y;
    if (std::abs(determinant) < EdgeOnDeterminant)
        return std::nullopt;
    const PlaneVector ground{
        (screenDirection.x * screenPerGroundY.y - screenPerGroundY.x * screenDirection.y) / determinant,
        (screenPerGroundX.x * screenDirection.y - screenDirection.x * screenPerGroundX.y) / determinant,
    };
    const float length = LengthOf(ground);
    if (length < ZeroLength)
        return std::nullopt;
    return PlaneVector{ground.x / length, ground.y / length};
}

TileStep TilesAhead(PlaneVector groundDirection, float tiles)
{
    TileStep step{static_cast<int>(std::lround(groundDirection.x * tiles)),
                  static_cast<int>(std::lround(groundDirection.y * tiles))};
    if (step.dx != 0 || step.dy != 0)
        return step;
    // Too short to reach a neighbour: one tile along the main axis.
    if (std::abs(groundDirection.x) >= std::abs(groundDirection.y))
        step.dx = groundDirection.x > 0.f ? 1 : (groundDirection.x < 0.f ? -1 : 0);
    else
        step.dy = groundDirection.y > 0.f ? 1 : -1;
    return step;
}

bool KeepsStickTarget(PlaneVector chosenDirection, PlaneVector groundDirection, TileStep stepsLeft)
{
    const float cosine = chosenDirection.x * groundDirection.x + chosenDirection.y * groundDirection.y;
    if (cosine < SameDirectionCosine)
        return false;
    const int tilesLeft = std::max(std::abs(stepsLeft.dx), std::abs(stepsLeft.dy));
    return tilesLeft > StickRefreshTiles;
}
} // namespace GameLogic::Automation
