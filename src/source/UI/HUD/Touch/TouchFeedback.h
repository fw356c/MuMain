// What a finger feels: a short tick of the phone, for a tap that changed something the player should notice.
#pragma once

namespace UI::Touch
{
// The phone's own touch feedback, so the phone's setting for it turns it off; nothing on other platforms.
void TapFeedback();
} // namespace UI::Touch
