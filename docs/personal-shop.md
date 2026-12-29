# Personal shop prices in items and account coins

A personal shop sells its items for zen. When the server allows it (the
OpenMU plugin *Player shop currencies*), the price of each item can also be
set in:

- items which the server configured as price items, by default the Jewels of
  Bless, Soul, Chaos, Creation and Life;
- the account coins WCoin (C), WCoin (P) and Goblin Points, if the server
  allows them.

The server tells the client which price items and coins it allows when the
character enters the game. Without that, the shop works with zen only, as in
the original client.

## Setting a price

Right-click an item in the own shop (or drop one into it) to enter its price.
When the server allows other prices, the price dialog names the currency of the
price in its own line ("Currency: Jewel of Bless"), and its "Currency" button
opens a menu of the allowed currencies:

- the common ones first: zen, the account coins, and the jewels (Bless, Soul,
  Chaos, Life, Creation, Guardian, Harmony);
- the other items the server allows are listed in a second menu, behind an
  "Other items" button, in the order the server sent them.

A long menu takes two columns. Choosing a currency, or closing the menu, returns
to the price dialog and keeps the typed amount. Zen prices below the item's value
still ask for a confirmation; the other currencies don't.

With the touch controls the dialog repeats the typed price with its thousands apart
and its currency ("Price: 1,500,000 Zen"), and says for a stack that the price is for
all its pieces: a shop sells a stack as one item.

Which items can be prices is the server's choice: OpenMU offers the five jewels
Bless, Soul, Chaos, Creation and Life by default, and its administrators can add
any other item.

The server checks every price: a price item or coin that isn't allowed, or an
amount above the server's maximum, is refused with a message.

## Buying

The tooltip of an item in a shop shows its price with the currency, e.g.
`Selling Price: 12 Jewel of Bless`. The "short of zen" warning is only shown
for zen prices.

Item prices are paid with the price items of the inventory: a single item
counts as one piece, and the jewel bundles of the jewel mix as their number of
pieces. The server doesn't split bundles and gives no change, so the buyer
needs items which match the price exactly. When the items or coins are not
enough, the server says which amount is missing.

## Trading

The account coins which the server allows for prices can also be offered in a
trade between two players: the zen button of the trade window opens the amount
dialog, whose "Currency" button chooses between zen and the coins. The offered
coins are shown beside the zen; an amount of 0 takes them back. Jewels aren't in
this menu, as they go into the trade as items.

The client sends the offer as C1 FE, and shows what the server answers with the
same code, for both traders. The server moves the coins between the accounts
when the trade is finished; until then, they stay in the account.
