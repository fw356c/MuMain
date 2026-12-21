#pragma once

namespace GameLogic::Items
{
// The numbers of the chaos machine's mixes of the wings, as mix.bmd and the server number them.
inline constexpr int FirstWingsMix = 11;
inline constexpr int SecondWingsMix = 7;
inline constexpr int ThirdWingsMix = 39;

// The talismans of the wings of the Season 2 server (item group 13): put into a mix of the wings, the talisman makes
// the mix give its wing. mix.bmd does not know them, so the chaos machine takes each into the mix of its wings only.
// Returns the number of the mix which takes the helper item of the number, or 0 if it is no talisman of the wings.
[[nodiscard]] int WingTalismanMix(int helperNumber);
} // namespace GameLogic::Items
