#pragma once

class CHARACTER;

// Resolves the current attack target tile from the selection (or the ground
// cursor) and records it on the character. `skill` and `distance` are the skill
// being cast and its range, used to keep a direction skill's aim within range.
// Extracted from ZzzInterface.cpp.
namespace GameLogic::Combat
{
bool CheckTarget(CHARACTER* c, int skill, float distance);

// CheckTarget's ground branch: aims `c` at the ground point `ground` (x, y, z in world units), pulled into range for a
// direction skill, and sets TargetX/TargetY to its tile.
void AimAtGround(CHARACTER* c, int skill, float distance, const float ground[3]);

// While on, CheckTarget aims the hero at its own position, ahead of the selection and the cursor's ground. Automation
// turns it on around a cast with no target of its own (a self buff, a skill centred on the caster): the player's
// cursor, wherever it was left, must neither aim that cast nor make the hero walk to it.
void SetAimAtSelf(bool aimAtSelf);
// The same for a point on the ground, until ClearGroundAim: a cast without a cursor to aim it.
void SetGroundAim(const float ground[3]);
void ClearGroundAim();
} // namespace GameLogic::Combat
