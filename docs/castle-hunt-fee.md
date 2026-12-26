# Castle hunting zone fee and castle chest

A custom extension of the OpenMU server (packets `F4`): the castle owner's guild master decides what a player who is
not of the guild pays to enter the castle's hunting zone (Land of Trials), and what they pay goes into the castle
chest at the Senior NPC. A server without the extension never answers, and the guard shows its usual Zen-only pages.

## At the gate (the guard NPC)

When the guard's window opens, the client asks the server for the fee. With the extension:

- **The guild master of the castle owner** sees who may enter now, the box **Open to non-members**, a field for each
  coin the server's administrator allows (Zen, WCoin (C), WCoin (P), Goblin Points), each with its maximum, and up
  to four item rows. The arrows of a row pick one of the items the server allows (or none), the - and + set how many,
  up to the server's maximum for that item. **Confirm** sends the whole fee and the box; the line above the buttons
  says whether the server took it (saved, an amount over its limit, an item not allowed, the feature turned off).
  **Enter** takes him in.
- **A member of the owner guild** is asked whether to enter, and enters for free.
- **Anyone else** sees the whole fee in one line, e.g. "Entrance fee: 100,000 Zen + 50 WCoin (C) + 2x Jewel of
  Bless", and the fee's version. **Enter** asks to enter for exactly that fee: if the guild master changed it in the
  meantime, the server refuses, the client says so and shows the new fee. Without enough Zen, coins or items, or
  while the zone is closed to non-members, a message says what is missing. An item of the fee counts as many items
  as the stack holds.

## The castle chest (Senior NPC)

The Senior NPC's window shows **Castle chest** to a guild master. It opens a window beside it with the chest's coins
(WCoin (C), WCoin (P), Goblin Points) and its items. A coin's row opens its page: an amount (all of it to start with,
**All** sets it again) and **Withdraw**, which moves it to the guild master's account. An item's row opens its page
with **Take out**, which moves it into his inventory as it was paid (options and stack kept). The line at the bottom
says how it went (done, inventory full, no longer in the chest); after a take the list shows the chest's new
contents. With the touch controls on, the rows, the amount field and the buttons are finger-sized.
