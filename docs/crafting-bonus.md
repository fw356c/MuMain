# Crafting bonus in the Chaos Machine window

The Chaos Machine window (and the other mix windows that show a success rate: the Trainer, Osbourne, Elpis and the
seed mixes) calculates the success rate itself, from the items put in. The server adds a crafting bonus to that rate
(OpenMU's `Stats.CraftingBonusPercentage`), which the client couldn't see before:

- **CS** - the bonus of the alliance that owns the castle (OpenMU plugin "Castle siege owner benefits",
  *Crafting Bonus Percentage*);
- **Crywolf** - the bonus of the Crywolf fortress while it is in peace, or its penalty (negative) while it is
  occupied (OpenMU's Crywolf plugin, *Chaos Rate Benefit* and *Chaos Rate Penalty*).

The server sends both and their total (packet C1 F4 20) when a mix window opens and whenever one of them changes.
The window then shows them under the success rate, a bonus in green and a penalty in red, followed by the rate the
server really uses:

    Chance de sucesso: 60%
    +5% CS  -10% Crywolf  = 55%

Without a bonus only the success rate is shown, as before. The total follows the server's rule: a success rate of 0 or
100 percent is kept (such mixes can't succeed or can't fail), any other rate plus the bonus stays between 1 and 100
percent. When the event tickets get the Crywolf benefit the old way (the `+ 5%` after the rate), the bonus applies to
the rate with it.

The original client has no such line; it showed the Crywolf benefit of the tickets only.
