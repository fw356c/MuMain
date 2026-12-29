# The server's success rate in the mix windows

The mix windows calculate the success rate and the price of a mix from the recipes of `mix.bmd`. The server has rules
of its own, which its owner can change (e.g. the Chaos Weapon mix by the item's level, or -20 % for an item which is
excellent and of level 380), so both could differ from what the server really uses.

The server sends its values (packet C1 88, OpenMU's `ItemCraftingPreviewExtended`) whenever the items in the window
changed: the number of the mix, the success rate with the crafting bonus, and the price without the tax. The window
shows them, and checks the character's zen against that price, as long as the packet is for the mix the client
recognizes. Otherwise, e.g. with a server which doesn't send the packet, the client's own calculation is shown.

- The [crafting bonus](crafting-bonus.md) stays a line of its own, so it's taken out of the server's rate before.
- Osbourne's refinery keeps the client's rate: the server decides about each refined item, so the rate of the mix as a
  whole is always 100 percent there.
