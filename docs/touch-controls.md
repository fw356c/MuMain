# Touch controls

How MU is played with fingers: on Android, and on a desktop with a touch screen when turned on.
The PC controls keep working alongside them: a mouse or keyboard plugged into a phone acts as on
a PC, and moving a real mouse hands the pointer back to it.

## Turning them on and off

On by default on Android, off elsewhere. `config.ini`:

```ini
[Touch]
Controls=1   ; 1 on, 0 off; without the line, the platform's default
```

The environment variable `MU_TOUCH_CONTROLS=1` (or `0`) overrides `config.ini`, for a quick try
on a desktop. A desktop's touchpad is never taken for a touch screen.

## Gestures

One finger is the mouse pointer.

| Where | Gesture | Does |
|---|---|---|
| A window (inventory, shop, dialog, login...) | Tap | Left click, once the pointer rested on the target for two frames, as a mouse would: the button goes down in the first frame after the finger lifts and up in the next, so the game always sees it held for a frame. On an item in an item window it opens the item's popover instead (see Items below). |
| A window | Drag | Press where the finger landed, then follow it (sliders, scroll bars, moving a window). It works as soon as the finger moves: the press stays where the finger landed for two frames first, as a mouse pressed and then moved. Items are moved with the popover's Move instead. |
| A list or box that scrolls (an options list, an open drop-down, the chat history, the Move list...) | Drag | The content follows the finger, as a phone's lists do, and glides on after a flick (see Scrolling below); a tap there still clicks. Its scroll bar takes a drag as above. |
| A window | Hold still about half a second | Shows what is under the finger (a button's hint); on an item in an item window it opens the item's popover, as a tap does. Lifting then clicks nothing. |
| A window | Hold still one second | Right click, except over an item: there the hold only opened its popover, however long. |
| A text field | Tap | Focuses it and opens the phone's keyboard. A tap outside the field's window takes the focus away and closes the keyboard. |
| A window, just beside a small button (a close mark, a page arrow, a stat's +) | Tap | Taps the nearest button, check box, row or field of that window within about 12 units (a third of a fingertip) of the finger, when the finger landed on nothing that takes a tap; the art keeps its size. Not on an item grid or an equipment slot (a tap there is the cell's), and a drag starts where the finger is. |
| The world | Tap | Left click: walk there, attack the monster, talk to the NPC, pick up the item. |
| The world | Hold and slide | The left button stays down: the hero keeps walking towards the finger. |
| A monster (or an NPC) | Hold still about half a second | Turns into the right button, held: the selected skill is cast at it again and again until the finger lifts, also when the monster died meanwhile and left an item there. On bare ground a hold only walks. |
| Another player | Tap | Picks them as the attack button's target (see the attack button below); a tap on anything else picks none. |
| Another player | Hold still about half a second | Opens the player menu beside them (see The player menu below); lifting the finger then clicks nothing. In a battle zone (where the PC's command window does not open either) and while PvP is on the hold casts the skill, as on a monster. |
| The world | Two fingers, pinch | Zoom in and out (the wheel's zoom lock does not apply). |
| The world | Two fingers, twist, or slide up and down together | Switch to the Orbital camera and rotate it. |
| The world | Two fingers, quick tap | Back to the Default camera's starting view. |
| A window | Two fingers, slide up and down | Scroll it, as the wheel does. |

## Items

**Larger, side by side.** With the touch HUD, the item windows leave the right edge: they open larger over the middle
of the screen, between the status frame and the bottom edge, from a little in from the left to a column left free on
the right for the item popover. The world behind them dims and takes no fingers: a tap there is Back (it closes the
popover first, or puts back the item being moved; else the window on top, and the inventory takes its companions
along as on a PC), so a finger beside the windows never walks the hero.

- **The inventory alone** has two panes: on the left the equipment, its slots as on a PC, the title and under them
  Zen, WCoin and Goblin points; on the right the 8x8 grid and under it Close, Repair, the personal shop and
  Organizar. It is drawn as large as the room allows: on a 6.4" phone its cells are about 40 units, 1.7 times the
  docked inventory's.
- **With another item window** (the vault and its extension, the NPC shop, a player's personal shop, your own shop,
  the trade, the chaos machine, the lucky items, the jewel bank, the inventory's extensions) that window takes the
  left pane and the inventory shows only its bag on the right: the grid, the wallet and the buttons. Each is drawn as
  large as its half allows, the bag about 1.5 times its docked size. The equipment comes back when the other window
  closes.
- **The personal shops** are drawn only as tall as their parts, so their cells are large. Your own shop's buttons are
  two named plates, the one for its present state gold: Abrir loja and Fechar loja; while the shop is open the first is
  Mudar nome (opening it again gives it the typed name) and the notice says Loja aberta. The notice is two sentences.
  What goes wrong (no name or price, an item that can't be sold, a price the server refuses, with its reason) shows in
  their place until the player's next step or the next visit. The currencies are 44dp buttons in two columns. While a price, a menu or a
  confirmation is open, every tap is its own: none reaches the items behind it.
- **The 8x15 grids** (the vault, its extension and the NPC shop) are as tall as the bag beside them, so their cells
  are exactly the bag's size: they show 8 rows at a time, in two pages, rows 1-8 and 8-15 (row 8 is on both, so no
  row is ever out of reach; the shop's items stay where the server put them). A strip down the grid's right side
  turns the pages: ▲ the page before, ▼ the page after, the page between them, and the title ends with it ("Baú 1/2
  (Aberto) · pág. 1/2"). A red number on an arrow counts the items wholly on the page it goes to. An item standing
  across the page's edge (a tall one on rows 7-9) is cut at the grid's edge on both pages, and a tap on any part of
  it that shows selects it. Taps, Mover's green cells and drops are the shown page's; Para o baú, Comprar, Vender
  and the shop's drops act as on a PC (the one-tap move finds the first free place in all 15 rows, on either page).
  A new list of items (opening the vault or the shop again, the vault's own pages) starts on page 1. The theme
  decides: a grid drawn shorter than its rows is paged, so a PC, whose grids show all their rows, never is.
- **The Chaos Machine** is as tall as the bag too, with cells of the bag's size: its recipe lines under the title,
  the grid in the middle, the lists under it, then Voltar and Combinar; its texts wrap inside the frame. The Chaos
  Goblin's three kinds of combination are chosen in the window itself, in the grid's place. Voltar, the corner arrow
  and the system's Back go from the grid to the choice, and from there out. Items in the machine go back to the
  inventory first, one move at a time (`MixReturner`); when they don't all fit, none moves and the window says so.
  Combinar works once the recipe is complete. An empty machine shows no chance, bonus or zen, and red is for errors.
  The Osbourne, the Jerridon, the Elpis and the other machines have the same window without Voltar, with what they do
  and cost in a line or two under the lists; only the socket mixes, with their list, keep the tall window.
  What goes wrong (no room, with the cells the recipe needs; closing with items inside; a refusal of the server) and
  how the combination ended show in the lists' place, as the dark behind the windows covers the chat; the notice goes
  when an item is picked up. A finished machine says how to take the item out, and is ready again once it is empty.
  The zen shown is what the server takes: the castle's tax only at the Chaos Goblin, and not for the alliance that
  owns the castle (`ChargedTaxRate`); a PC still adds the tax everywhere.
- **Talking to an NPC about a quest** (`npc_quest`, `npc_dialogue`, `quest_progress*`) stands in the screen's centre
  too: the whole text, scrolled instead of turned by pages, what the quest asks and gives beside it, and a button for
  each answer (`base.rcss`'s `.tq-`). The answer that ends a class quest's dialog closes the window.
- **Creating a guild** stands in the screen's centre in three pages: the question, the name with the emblem (32dp
  cells to draw with a finger, a drag filling every cell it passes; the colours; the name above where the keyboard
  opens) and the check of both. The corner's mark closes it on every page, and Back goes one page back.
- **The items** are drawn as large as the cells, and taps, moves, the drop marks, Organizar and the popover all follow
  the larger cells.
- Opening the inventory closes the character window and the pet's (they would stand over it). On a PC, and with the
  touch controls off, the windows dock on the right as before.

In the item windows (the bag and the equipment, the vault on either page, the NPC shop, your own and other players'
shops, both sides of the trade, the Chaos Machine and the lucky items) a single quick tap on an item no longer picks
it up: at once, with no hold, it selects it (its cells light gold) and opens a small
framed popover in the column beside the windows (without the larger windows, beside the item's grid on the side with
more room), level with the item, with what the item's tooltip says (scrolling with a finger when long) and a 44dp
button for each thing that can be done with it. A finger held still on an item opens it too; the PC's tooltip never
shows over the item windows (the repair cost still does, in repair mode):

| Button | Shows for | Does |
|---|---|---|
| Usar | an inventory item the right click uses (potions, scrolls, tickets, fruits...) | what the right click does: uses it, or asks first as the right click asks |
| Aplicar | a jewel or a refining stone, with no shop, vault, trade or mix open (the server refuses it there) | picks it up; tap the item to use it on (the drop that applies it on a PC) |
| Equipar | an inventory item with an equipment slot | puts it on as the right click does (the other ring or hand when the first is taken); a two-handed weapon while a shield or a second weapon is worn, or a shield next to a two-handed weapon, is refused with a message saying what to take off first, and nothing moves |
| Desequipar | an equipped item (not while an NPC shop is open) | takes it off into the first free cell, as the right click on the slot does (not while another item move waits for the server's answer: the item stays on) |
| Comprar | an item of the NPC shop or of a player's shop | buys it as a click does (a gambling shop and a player's shop ask first) |
| Vender | an inventory item while an NPC shop is open | sells it as the right click does; an expensive item asks first |
| Depositar no banco | a jewel the open jewel bank keeps | deposits one of that kind (the bank takes it from the inventory) |
| Para o inventário / Para o baú / Para a troca / Para a máquina | a vault item, your own trade offer or a chaos machine item (to the inventory); an inventory item while the vault, the trade or the chaos machine is open (to that window; not with an NPC shop open) | moves it in one tap to the first free place that fits it there, as the right click moves it between two open windows on a PC (the vault's password, the items the trade or the vault refuse, what the machine takes); with no room there the system messages say so |
| Colocar todas | a gemstone while the Elpis's machine is open and the inventory has more than one | puts all gemstones in, one move at a time (`MixFiller`), as many as fit |
| Mudar preço | an item in your own shop | asks for its price as the right click does, with the present price and currency filled in; it closes the open shop first, which has to be opened again |
| Tirar da loja | an item in your own shop | moves it in one tap to the first free place of the inventory; it closes the open shop first |
| Mover | any item you can move (not the shops' or the other trader's) | picks it up: a bar (at the top, or in the popover's column beside the larger windows) says to tap where it goes and the free places light green in the grids it can go to (the machine's only for an item its recipes use); the next tap on a cell or a slot drops it there, as a click does, also when the finger rested on the cell a while (no hold shows or right-clicks anything while an item is moved) (a stack, a jewel on an item...). Back, Cancelar or a tap off the item windows puts it back. |
| Largar | an inventory item, with no shop, vault, trade or mix open | drops it at the hero's feet after asking; expensive items are refused as on a PC |

Use, equip, unequip and drop follow the PC's rules for when the right click does them (for instance not while the
vault or a shop is open). A tap on another item shows that one; a tap on the item it shows keeps it open. A tap on an
empty cell or slot, beside the windows (which then stay open), the close mark or Back closes it; the windows never act
on a tap the popover took (an empty cell's click, a shop's buy). The tap opens the item where the finger landed as soon as it
lifts, even if it slid a little on the way, also when a window's document took the press: the touch controls report
the tap itself to the popover, not only the mouse button. A tap on the popover's own buttons is theirs, never the item
under them. A tap on a cell next to a window's button stays the cell's (the nearest-button help leaves the item grids
and the equipment slots out). The other trader's items show what they are, with no buttons. A long hold over an
item opens its popover too, and items are moved with Mover rather than dragged; while an item is being moved, a tap
drops it where it lands.

**Organizar** (the last button along the inventory's bottom, only with the touch controls on) sorts the inventory's
grid: the biggest items first (cells, then height), then by kind and level, each in the first free place reading left
to right, top to bottom. It moves one item at a time with the game's ordinary item move and sends the next only once
the server answered; an item in the way moves aside to cells no other item waits for. It stops, saying so, at the
first move that didn't land (or after 5 s without an answer), and never touches the equipment or the inventory
extensions. When the items can't be packed that way or there is no free cell to move one aside, nothing moves and the
system messages say there is no room. Back stops it.

## The player menu

The PC's command window (D) arms a command and then wants a click on a player, which a finger can't do, so the touch
controls leave it out (More has no Commands entry). Instead a finger held still for about half a second on another
player opens a small framed menu beside them (in More's frame), titled with their name and, under it, their guild.
It has a 44dp button, two to a row, for each command of the PC window that makes sense for that player; each runs the
window's own code, so the server gets the same request and the system messages say the same refusals (level too
low, already in a party...):

| Button | Shows when | Does |
|---|---|---|
| Troca | the player sells in no personal shop | asks them to trade (the PC's level 6 rule) |
| Comprar | the player sells in a personal shop | opens their shop |
| Grupo | the hero has no party or leads it, and the player is not in it | invites them to the party |
| Sussurrar | always | puts their name in the chat line's whisper field and opens the chat line and the keyboard |
| Guilda | the hero has no guild and the player is a guild master (with a guild mark) | asks to join their guild |
| Aliança | the hero and the player are both guild masters, their guilds neither allied nor hostile | asks for an alliance |
| Guilda hostil | the same | declares hostility |
| Encerrar hostilidade | both guild masters, the guilds hostile | ends the hostility |
| Adicionar amigo | the friends server is up | sends them a friend request |
| Seguir | always | the hero follows them |
| Duelo | no duel is going on, or the player is the duel's opponent | challenges them, or ends the duel with them (level 30 and the maps the PC refuses still refused) |

In the Illusion Temple the buttons its rules forbid (party; trade, shop and duel while the event says so) don't
show. The PC window acts only on a player within 2 tiles of the hero: a request by the player's key (trade, shop,
party, guild, alliance, hostility, duel) tapped from farther away walks the hero to the player first and goes out once
the hero is within 2 tiles; a tap on the world on the way ends the walk, and a player out of reach for 10 s, or with no
path to them, gets "Não deu para chegar até <nome>." Whisper, Add friend and Follow act at once from anywhere.

A tap on a button, outside the menu (which then goes on to what it tapped), on its close mark, on a HUD button, or
Back closes it; so does the player leaving the screen. The menu is `touch_player_menu.rml`; which buttons show is
decided in `UI/HUD/Touch/PlayerCommands.cpp`.

## Windows for fingers

**One frame for every window.** On the phone every window wears the frame of the Season 2 HUD's window menu (U): its
silver scroll corners and lines over the message box's dark stone, the corner ornaments at their size whatever the
window's size. A window whose frame had a close mark in its top-right corner shows the S6 window's gold close mark in
its silver ring there, which closes it. Only the frame changes: every window keeps its size, its content and its item
grids where they were, except the item windows, which open larger side by side (Items above). It covers the inventory and its extensions, the character, quests, pet, party, guild, vault,
NPC, personal and own shops, trade, chaos machine and lucky items, NPC dialogue, MU Helper setup and detail, chat
commands, the bank, the event windows (Blood Castle, Devil Square...), Move, roulette, cash shop, invasions, options,
friends, letters and chat rooms, menu dialogs (the Classic and Season 2 themes' NPC menus laid out like their
native boxes too: the Chaos Goblin's, the trainer's, Lahap's, Elpis's...) and confirmations, the server's message boxes, the reconnect and
remember-password boxes, the game menu, the item popover and the player menu. Not (yet): the full-screen map (Tab),
whose frame is the screen's edge, the cash shop's buy and gift dialogs, whose art draws their inner boxes, and the
touch HUD's popovers (More, Invasions, Comandos rápidos, Skills).

- **Chat commands** (More → Comandos de chat, O on a keyboard): the commands and the saved templates are 42dp
  buttons (six at a time, still scrolled by dragging), a template's remove mark a 42dp red square; a parameter's value
  is a 32dp box whose field opens the phone's keyboard, its number keyboard for a number; "Add to / Remove from
  favourites" and "Save as template" are two full-width 40dp buttons; Back and Execute are 40dp tall.
- **Cash shop** (More → Loja, X on a PC; the Season 2 theme's window, `themes/season2/in_game_shop.rcss`): the
  window takes the whole panel stage; the categories, the storage tabs, the page arrows, the gift, charge and refresh
  icons, Use and Close are 44dp; a tap anywhere on a package buys it (Comprar is the band along its bottom); the
  storage's rows are 36dp and scroll with a finger.
- **Move** (More → Move, M): a wider list of cards, 48 units tall, about six in view: the map's name large and under it
  the level it needs (with the master level and resets) and its zen, red where the hero falls short; the maps the hero
  can't go to are grey and a tap on them does nothing. A tap picks a map (gold frame) and the button under the list,
  "Mover para <mapa>", warps there; a second tap on the picked map does too. Picking first means a finger that lands
  on the wrong row, or a drag that ends on one, warps nowhere and spends no zen. The list scrolls with a finger as
  before; a new visit starts with nothing picked.
- **Options**: a larger window; the tabs, rows and drop-downs 36 to 40dp tall, a drop-down's values taller, the
  sliders' and gauges' grips taller than their art, a bigger close mark.
- **Friends, letters and chat rooms** (Season 2 and Classic): a larger window; the window's corner buttons 36x28, the
  tabs, buttons, fields and rows 36 to 40dp tall, the parts of the window moved to make room.
- **Guild** (the member and alliance lists), **NPC answers** (the NPC's dialogue, the quest dialogues) and the **chaos
  machine's sockets**: rows 30 to 38 units tall, an answer with a line under it.
- **MU Helper setup** (More → Helper setup, Z): a settings screen of its own, 440 units wide (the window keeps the
  docked windows' height, so it fits between the status frame and the screen's bottom), every option of the PC
  window in six tabs of 44-unit rows; each on/off option is a switch that a tap anywhere on its row turns (a row with
  a number or a button beside it turns with a tap on the switch or its label), each number has 40-unit - and + beside
  its field (the field opens the number keyboard), and Fechar, Inicialização and the gold Salvar are 44 units tall.
  - **Caça**: the hunting range (- 0 to 6 +), long-distance counter attack, return to the original position, the
    distance in seconds; the Dark Lord also gets Dark Spirit and its three modes, picked with a tap.
  - **Skills**: a big tile for the basic skill and the two activation skills (the second only for classes that have
    it): a tap opens the skill picker beside the window (bigger tiles, in columns of seven from the window's top), a
    hold of one second clears the tile. Beside the basic skill: the basic-attack fallback and (Dark Knight) Combo;
    beside each activation skill: its delay switch and seconds, its condition switch and Config., which opens the
    condition's page.
  - **Cura/Buffs**: the potion and Config. (its threshold page), the elf's auto heal or the summoner's drain life,
    the buff duration with the three buff tiles beside it, and for the classes with party support its switch and
    Config.
  - **Coleta**: the pick-up range (- 1 to 8 +), all items or the selected ones, two to a row jewels, set items, zen
    and excellent items, and socket items with their minimum sockets (- 1 to 5 +).
  - **Itens extras**: picking them up, the name field with Incluir and Excluir, and the list, 40-unit rows that
    scroll with a finger (a tap picks the row Excluir removes).
  - **Outros**: repairing items, accepting friends and guild members, the PVP counterattack, and the extension note.
  The detail panel a Config. opens beside it is 250 units wide: a condition's choices are 44-unit rows a tap anywhere
  picks; a threshold is a bar a finger drags with - and + at its ends (a tenth each) and its percent above it; the
  party's options are a switch and the buff interval with - and +; Inicialização and Salvar are 44 units tall, its
  gold close mark at the top right. What each option does and when it is kept is the PC window's: the switches and
  choices write the settings at once, the numbers and the thresholds on Salvar.
- **Server list**: the groups a column of 132x44 buttons left of the middle (the picked one lit gold), the channels
  48 high and at least 200 wide right of it, the name large over its load bar; one tap picks a group, one tap on a
  channel joins it. Five channels show at once; more scroll with a finger.
- **Login**: a 400dp panel in the frame above, centred: the server's name in gold, Conta and Senha over 48dp fields,
  an eye at the password's end that shows it as text (and hides it again; a new visit starts hidden), Lembrar conta
  and Lembrar senha side by side, each a 44dp row a tap takes anywhere, and a big gold **Entrar** beside Cancelar.
  While a field has the focus the panel moves to the top of the screen and the server's name hides, so both fields
  stay above the keyboard; the keyboard's Enter still goes from the account to the password, then logs in.
- **Character selection**: Criar, Menu, Entrar and Apagar are 112x48dp buttons along the bottom; a character is
  picked with a tap on it. **Character creation**: the name field takes a tap on its whole frame, OK and Cancelar are
  44 units tall; its keyboard pans the screen as for any field.
- **Elpis's menu**: in the screen's centre in the touch windows' frame, with 44dp buttons and Close as the corner's mark.
- **Jewel bank**: as wide as the shops and as tall as the bag, with larger texts; taller rows; a jewel's page has an amount (its field opens the number keyboard) with quick steps
  1, 10 and Tudo (the balance); a tap on the field selects its number, so typing replaces it (`data-tap-selects`), and
  another jewel starts at 1 again. The items are as large as their boxes allow. Two buttons a row: Sacar N, Depositar N (the bank takes up to N from the
  inventory's jewels and packs of that kind), Depositar tudo, the packs switch and Voltar.

## Text fields and the phone's keyboard

A tap on a text field focuses it and opens the phone's keyboard; the screen pans so the whole field, where the window
draws it (a docked window is drawn larger than it is laid out), stays above the keyboard with a little room under it.
A field for numbers (the MU Helper's distance, delays, socket count and buff interval, a dialog's amount of zen for the trade, the vault or a shop
price, the jewel bank's amount, a chat command's number) opens the number keyboard. The keyboard's action key (Enter):
the window's own Enter where it has one (log in, create the character, send the chat line, confirm a dialog, run a
chat command); in a letter it moves To → Subject → text; in the gift's recipient it moves to the message; in the
guild's name, the jewel bank's amount, the MU Helper's fields, the shop's title and the Golden Archer's serial it
closes the keyboard and does nothing else (the chat never sees it). Back, or a tap outside the field's window, closes the keyboard and the field lets go of the keys. When the field goes away in any other way (its window closes or hides it, or a chat command's
value box closes), the keyboard closes with it the next frame, so a keyboard never stays up over no field.

## Scrolling

Every list or box that scrolls is moved by dragging its content, as in a phone app, not only by its
scroll bar:

- **Follow the finger.** Once the finger has moved past the touch slop (the same short distance that
  tells a tap from a drag), the content moves exactly as far as the finger does, on screen, also in a
  window drawn smaller or larger by the UI scale. The few pixels before that move nothing, so the list
  does not jump when it starts. A drag that scrolled never clicks, presses or picks up what is under it.
- **Fling.** Lifting the finger while it still moves lets the list glide on at the finger's speed
  and slow down smoothly (exponential friction, about 0.4 s to lose two thirds of its speed; a flick
  travels its speed times that). It stops at the list's end, when it is slow, or when a finger lands
  on the screen; a tap that only stopped a glide clicks nothing. A finger that rested before lifting
  leaves the list where it is.
- **Direction.** The drag locks to one direction once it passed the slop. Over a list that scrolls up
  and down, a drag scrolls it unless it runs clearly sideways (more than about 56 degrees off): that
  presses and drags what is under the finger instead, an item out of a list for instance. Over content
  that scrolls both ways, the drag follows the direction it mostly moved in.
- **A list inside a list.** The innermost list that scrolls in the drag's direction moves: a list
  inside a scrolling pane scrolls first, and a strip that scrolls only sideways leaves an up and down
  drag to the pane around it.
- **Lists that scroll by rows.** A list that shows a fixed number of rows (the chat commands, O, and
  their saved templates) scrolls one row per row height the finger travels, keeping the part of a row
  for the next move, and glides the same way.
- **Scroll bars** stay where they were, show the position, and still take a tap or a drag; the
  mouse wheel and a real mouse work as before. Two fingers sliding on a window still scroll it as the
  wheel does.

## The touch HUD

With the touch controls on, the touch HUD replaces the PC bar (gauges, Q/W/E/R slots, skill row,
experience and the bar's buttons) and the MU Helper bar (map, position, helper buttons, invasions),
which hide and give their room back to the windows; everything they offered stays on the screen. The HUD shows in the world only, over it and under every
window: a window opened over a button covers it and takes the fingers there. Several buttons can be
held at once while another finger walks. The buttons are icons from the game's own art; holding
still over one with a mouse shows its name. The middle of the screen stays free for the hero.

**Top left, the hero's status frame**: the class emblem (or the hero's avatar, below) in a round gold rim (a card of the original
login screen per base class: the phoenix for the Dark Wizard and the Summoner, the lion for the
Dark Knight and the Rage Fighter, the scrolls for the Elf, the shark for the Magic Gladiator, the
rider for the Dark Lord), the name, the level line (`Lv 350`, then `ML 37` with a master level and
`R 12` with resets), four gauges with "current / max": life (red, green while poisoned), mana
(blue), AG (gold) and SD (purple), below them the life of each worn pet (side by side: a Dark Lord wears a horse and a raven), and at the end the map and the hero's tile
(`Kanturu Relics  140, 96`). The numbers shrink to fit their bar.

**The portrait** opens and closes the character window (C on a PC) at a tap, as the Character button does; the whole
round portrait (60 units) takes the finger and its rim lights while pressed. It shows the hero's own **avatar**
instead of the class emblem when the player uploaded one on the server's website (per character); the emblem stays
for a hero without one and while the avatar can't be had. The avatar is downloaded from the server's admin panel
(`GET <address>/api/avatar/<name>`, a 128x128 PNG) on a thread of its own, never holding up the game, and kept in
the user folder (`avatars/`, with its ETag), so at the next login it shows at once and is only checked with the
server (unchanged pictures aren't downloaded again). It is checked when the hero enters the world or another
character is picked, when the character window opens (at most every 30 seconds) and every ten minutes; a new picture
replaces it within that time, and a removed one turns back into the emblem and leaves the cache. Where it comes from
is `config.ini`'s:

```ini
[CONNECTION SETTINGS]
AvatarBaseUrl=http://203.0.113.10:8081   ; empty: no avatars; without the line: http://<connect server's host>:8081
```

The default is the admin panel's port on the connect server's host (the one built into the client with
`MU_BUILTIN_SERVER`, else `ServerIP`); the server must let the phones reach that port, or a `AvatarBaseUrl` names a
proxy that does. The download goes through the network library (ClientLibrary), so it works the same on Android, where
the client has no libcurl; Android's cleartext-HTTP rule applies to Java's HTTP only, so a plain `http://` address
needs no network security config. On a PC with the touch controls off nothing is downloaded and nothing changes.

**Under the status frame, the system messages** as short toasts: at most three lines, each gone six
seconds after it came, and a message that repeats a line still shown counts on it
(`You already reached maximum master Level. (x6)`) instead of filling the screen. The experience of
each kill adds up on one line for as long as the kills keep coming.

**While an item window is open** the messages keep off it: of the chat only the whispers that come meanwhile show, of
the toasts only new ones without the experience. Everything is kept and shows again once the windows close, and all of
it shows while the chat line is open (`CChatLogWindow::SetQuiet`, `CSystemLogWindow::SetQuiet`). The golden
announcements (an invasion, a Game Master's notice) stand in a strip at the top of the screen, between the status frame
and the menu buttons, under the line of buffs and the target's life: the last two, each for six seconds, and one that
repeats a line still shown only keeps it longer. They are under the windows and take no fingers (`UI/HUD/Notices.cpp`,
`notices.rcss`, `TouchStackingDepth`).

**The theme** is always Season 2 in the Android app: a theme saved in `config.ini` doesn't count, and the options leave
its row out (`CfgRmlThemeFixed`). On a PC the choice stays.

**At the bottom centre, the chat**: three lines between the joystick and the fight buttons, over the
experience bar, the chat line under them while typing. The chat's own line count (Options, or a drag
of its frame) can make it taller again.

**Along the bottom edge, the experience bar**: progress through the level, its percentage at its
left end (the PC bar showed the tenth reached and the progress within it); a master class past level
400 shows its master experience (`Master EXP`), and a hero with nothing left to gain (level 400
without master levels, as in Season 2) a full bar and `EXP MAX`.

**Bottom left, the joystick**: a thumb that lands anywhere in the bottom-left area holds it; the
stick's base appears under the thumb and its knob follows it. Pushing past a small dead zone walks
the hero that way, continuously: up on the screen is away from the camera, whatever its turn.
Lifting the thumb, or bringing it back to the middle, stops the hero on the tile it is stepping
onto. At rest the stick shows dimmed at its home place. One thumb steers: a second finger landing in
the area walks or taps the world as anywhere else, and the right thumb fights meanwhile. A tap in
the area walks nowhere; the rest of the screen keeps tap-to-walk and hold-to-walk.

How it walks: the stick's direction on the screen is turned into a direction on the ground through
the camera's view round the hero (where one step along each ground axis shows on the screen,
inverted), then into the tile 4 tiles ahead that way (or the nearest one short of it the path
finder reaches, for a wall). The hero walks there through the path finder exactly as a click there
would, and a new tile is chosen once the hero is 2 tiles from it or the stick turns by more than
about 20 degrees, at most every 120 ms, so the walk is smooth and its packets few. Releasing ends
the walk at the tile being stepped onto and tells the server the hero stops there, as a skill cast
stops a walk.

**The bottom-left corner, Back**: a small gold arrow under the joystick's ring, Escape (see the
phone's Back key below).

**Bottom right, for fighting**:

- **Attack** (the big button in the corner, showing the current skill and its cooldown): while
  held, the hero fights the monster picked last; else the player tapped last, while they are within
  8 tiles and the game lets the hero attack them without Ctrl (the same rule as a click on a PC: the
  duel's opponent, a hostile guild's player, the other side of a guild war or a castle siege, a
  murderer, anyone in Chaos Castle, the Illusion Temple's other team or a battle zone's enemy); else
  the nearest monster within 8 tiles. It walks into range and casts the current skill, or attacks
  plainly when the skill can't be cast (no mana, cooling down, no skill). A peaceful player is never
  attacked by the button unless PvP is on. The next attack starts as soon as the swing before it ends, as with the mouse.
  A skill that aims at nobody (a buff, heal or defence skill, an elf's summon, Recovery, a party teleport) is cast once
  a press, on the spot. Nova charges while held and goes off when the finger lifts. Teleport takes the wizard the way
  they face, to the farthest free tile the skill reaches.
- **The skills on hotkeys 1 to 5**, on an arc round it: only the hotkeys that hold a skill show, and a "+" on the
  next place while one is free, which opens the skill list.
  A tap selects the skill (as its number key) and attacks with it; holding keeps attacking.
- **PvP** (a button of its own on the left, over the joystick's area and in from the edge, where a phone's camera
  is; red while on; away from the fight buttons, so no thumb turns it on by mistake) stands in for the PC's held Ctrl: the attack button, the skills and
  the combo then also fight a peaceful player, but only the one tapped last (`IsForcedTarget`), never one picked for
  the player. It goes off by itself on another map and when the hero leaves the game.
- **Combo** (left of the arc; only a knight past the combo quest sees it): held, the hero casts the three skills of the combo in
  order, again and again. **Mais > Montar combo** opens its popover: for each step the hero's skills the server takes
  there, and two waits with - and + (**Automática**: as soon as the swing ends), together at most 2.4 seconds, as the
  server gives a combo three. The setup is kept per character in `config.ini` (`[TouchCombo]`); a step whose skill
  the hero lacks (another weapon) takes one that fits, a fast one first (`GameLogic/Automation/ComboSequence.h`). A riding hero is told
  to go on foot: the game casts no weapon skill, the combo's first, from a mount.
- **Auto** (the big round button at the arc's lower end): the MU Helper, start or stop (Home); lit green
  with the stop sign while it runs. In a town or another safe zone it does not start, and a tap says
  so in the system messages.
- **Falar** (the attack button, near an NPC in a town or another safe zone): with an NPC that talks within 6 tiles
  of the hero, the attack button shows the game's talk cursor, the word Falar and, on a plate under it, the NPC's
  name; a tap walks to the NPC and talks to it exactly as a tap on the NPC does (its shop, dialog or quest
  opens). It is the nearest such NPC, kept until another is strictly nearer; the button turns back into the
  attack button only once none is within 7 tiles, so it doesn't flicker at the edge. A second tap within 2 s, before
  any NPC window opened, talks to the next nearest instead (and round again), and the plate names it; once a
  window opened, or 2 s later, a tap starts from the nearest again. While an NPC's window (a shop, the vault, a
  dialog...) is open the button does nothing. It offers the NPCs a click could talk to (not one inside a house the
  hero is outside of), except those whose data says `touchTalk: false`: the town guards, who only say a line
  ([monster data](monster-data.md)). Outside safe zones it is always the attack button; pick-up is unchanged.
  A PC has no touch HUD, so nothing changes there.
- **Pick up** (the hand, over Auto): Space, picks up the nearest item.
- **Skills** (over the arc, at the right edge): opens the list of every learned skill and the pet's commands, as the
  PC bar's current-skill slot did, with the five shortcuts (hotkeys 1 to 5) above them. A tap on a skill makes it the
  current one (the attack button's) and lights the shortcuts; a tap on a shortcut then puts the skill there, as Ctrl
  and the number do on a PC, and holding a shortcut for a second empties it. The list stays open for the next one,
  until a tap elsewhere or Back. The hotkeys' numbers show on their skills.
- **Potions** (a strip of four beside it, 1 to 4 from the left; the PC's Q, W, E and R): the PC bar's item slots, with the item's
  picture and its count; an empty slot hides and keeps its place; a tap uses it, as its key does. A hold of one second makes a potion drink by itself (the
  button lights green), another stops it: while the gauge it fills is not full, one potion about every half second,
  the server's limit for all potions together, so several take turns (`GameLogic/Automation/AutoPotion.h`). On a PC F7
  does the same for the Q slot. **Pôr no atalho** in an inventory item's popover puts a potion (or a scroll, an ale...)
  on a slot: the popover then shows the four slots with what they hold.

The phone ticks (its own touch feedback, which its settings turn off) when PvP or a potion's auto-use is switched and
when a shortcut is set or emptied.

With a window docked on the right (character, party, the MU Helper setup...), the fight buttons and the
menu row move left of it, so it never covers them. The row stops at the status frame's right end: beside a wide
window, on a squarer screen, its last buttons lie under the window. The item windows open over the middle instead, over the dimmed
world and its buttons (Items above).

The party list stands in the free column right of that row, from the top edge down: a card for each member with the name,
the life and the X, small enough that five of them end above the potions (`party_list.rcss`, `body.touch`); the warning
icons of worn gear then move left of it.

**Top right, a row of icons** (left of where the party list docks): **Inventory** (V),
**Character** (C; an orange lamp blinks when a quest waits, as the PC bar's button blinked),
**Chat** (Enter: opens the chat line and the phone's keyboard; a second tap closes it. The empty
line also closes when its keyboard closes, a tap lands outside it or Enter is pressed; a line being
written stays open), **Item names** (the eye: which names of the items on the ground show, see
below), **Invasions** (crossed swords, lit while an invasion runs; see below) and **More** (its
lamp blinks for a new letter or chat), which opens a window under the row, its entries in four columns (**Mundo**,
**Social**, **Conta**, **Ajustes**): **Map** (Tab; the full-screen map covers the buttons, and a tap anywhere on it or
Back closes it; in Valley of Loren it opens and closes the siege's small map, which opens by itself only while a siege runs), **Move** (M), **Party** (P), **Guild** (G), **Friends** (F), **Quests** (T),
**Helper setup** (Z), **Comandos de chat** (O: the chat commands window, its commands and their values),
**Roulette**, **Bank** (J), **Loja** (X: the cash shop, which opens only while the hero stands still in a safe zone;
otherwise the game says why), **Camera** (back to the
starting view after a zoom or a twist; from the starting view, out to the widest one), **Menu**
(Esc) and **Comandos rápidos**: a popover in the same place with a 44dp button for each of the server's chat
commands a player uses often, so none needs typing: **Reset** (`/reset`, asks first), **Auto reset** (`/autoreset`;
the server answers whether it is now on or off), **Auto pontos** (opens the chat commands window on `/auto`, to pick
the stat and the target), **Pick** (`/pick`, the server lists its categories), **Loja offline** (`/offstore`, asks
first), **Offlevel** (`/offlevel`, asks first; the MU Helper must be running), **Roleta** (`/roleta`) and **Recompensa diária** (`/recompensa`). Only the commands the server offers this
player show (its list of chat commands); with none, the popover says so. A tap on one of them, on another button or anywhere else closes it. These send the PC key,
so they follow its rules: no inventory while a shop is selling, no chat line in Chaos Castle,
nothing while a text field is being typed in.

**Invasions** opens a small window in the same place and the same frame as More: the running
invasions, each with its monsters alive over those it spawned (`23/40`), and under an open one its
monsters by map (`Golden Goblin - Noria  6/10`, grey once none is alive), or "No invasion is
running." With one invasion its monsters show at once; with several, a tap on one opens or closes
it. A tap on a monster, on another button or anywhere else, or Back, closes it. While it is open
the list refreshes every two seconds, as the PC's invasions window does. Like the row, it moves
left of a window docked on the right.

The event HUDs (the Blood Castle and Chaos Castle timers with their kill counts, the Imperial Guardian timer, the
Doppelganger frame, Kanturu's count and the guild war and duel scores) stand at the top centre of the screen, under
the status frame and the menu buttons, instead of the PC's place above the bar's right end, which on a phone is
the potions, the fight buttons and the joystick. The themes' `workspace.rcss` place them (`body.touch-hud
.event-hud`); a PC keeps the original's places.

The pets' life bars are in the status frame, which grows by their row; the messages under the frame move down with it
(`TouchHud::SyncStatusFrameHeight`). The elf's arrow count stands under the menu row, flush with its right edge (the
classic theme, which season2 uses: `item_endurance.rcss`, `body.touch #pets`), and hides while one of the HUD's popovers,
which open there, is open. The buffs stand in one line along the top, right of the frame, and under the score in a duel
(`buff_strip.rcss`, `body.touch`).

The duel score is a board of its own there (classic, which season2 uses: `duel_window.rcss`, `body.touch`): each
side in its colour, the name over the score. On a phone's wide screen (18:9 and wider) it stands in the header,
between the status frame and the menu row, and moves with the row; on a squarer one, under the header.

What took the PC bar's place:

| PC bar | Touch HUD |
|---|---|
| Life, mana, AG, SD gauges | The status frame's bars, "current / max" |
| Experience bar and its tenth | The bar along the bottom edge, with its percentage |
| Q/W/E/R slots | The potion strip |
| Skill row 1-5 | The arc round the attack button |
| Current skill and its skill list (pet commands too) | The attack button and the Skills list |
| Character, Inventory buttons (and their alerts) | The top-right row |
| Friend button (and its alert), Party, Guild | More |
| Commands (D: trade, party, duel... then a click on the player) | A hold on the player: the player menu |
| The window menu's (U) System, Guild, Move, Map, Roulette | More (Menu is System; Help, a list of PC keys, is left out) |
| The cash shop button (X) | More → Loja |
| MU Helper bar: map and position, start/stop, setup, invasions | The status frame's place line, Auto, More → Helper setup, Invasions |

## The phone's Back key

Back is Escape: it closes the More, Invasions or quick commands popover or the skill list, then the player menu,
then the item popover
(or puts back the item being moved, or stops Organizar), the full-screen map, the chat line or the window on top, and with nothing open it opens the game menu. The HUD's back arrow does the same, and so does a tap on the dimmed world behind the larger item
windows. It never closes the app (use the phone's Home or app
switcher for that). While the phone's keyboard is open, Back first closes the keyboard, as on any
Android app.

## Item names

On a PC the names of items on the ground show while Alt toggles them. A phone has no Alt, so with
the touch controls on they show from the start, as the client draws them on a PC, and the **Item names**
button turns them off and on (its lamp lit while they show). A filter that showed only notable and near drops
and moved names apart made them jump and flicker as the hero moved, and was taken out.

## Themes

With the touch controls on, every document's body has the class `touch`; the themes' finger-sized rules for the
windows (`themes/legacy/touch_windows.rcss`, `themes/modern/touch_windows.rcss`, and the item grids' marks in
`item_grid.rcss`) all start with `body.touch`, so a PC, where the class never appears, keeps its windows as they
are. The one frame for every window is in the legacy theme's `base.rcss` (its `body.touch` section at the end, which
the Season 2 and Classic themes share): one layer of each window's own frame carries it, by the frame families'
shared classes (the docked windows' `.frame-top`, the item windows' `.bg-fill`, the wide windows' `.wf-fill`, the
shell's `.window-shell-sprite-back`, the confirmations' `.gcd-sprite-back`), and the other pieces hide; a window
outside those families sets it in its own sheet with the same sprites (`tf-top`, `tf-bottom`, `tf-back`,
`tf-close`). The item popover is `touch_item_popover.rml` with `touch_item_popover.rcss`. The MU Helper's touch layout
is markup of its own in `mu_helper_config.rml` and `mu_helper_detail.rml` (shown only with the touch controls on),
styled by the legacy theme's `mu_helper_touch.rcss`; the Modern theme keeps its own MU Helper windows. `tools/rml_preview.py
--body-class touch` previews a window as a phone shows it.

The larger item windows are the workspace's: `workspace.rml`'s `item-stage` region (`data-mode="touch-hud"`, its slots
`data-fit="contain"`; the right dock's item slots are `data-not-mode="touch-hud"`), which each theme's
`workspace.rcss` places under `body.touch-hud` and which draws each window at the scale that fits its share
([window placement](rmlui-ui-system/window-placement.md)). The window's panel gets the class `slot-contain`, and
`slot-shared` beside another window: the inventory's two panes and its bag alone are `touch_windows.rcss`'s
`#panel.inventory-panel.slot-contain` rules. The dimmed world is `touch_item_veil.rml`.

`touch_controls.rml`, styled by `themes/legacy/touch_controls.rcss` (the Season 2, Classic and
Legacy themes) and `themes/modern/touch_controls.rcss`. Each button names its action in its
`data-touch` attribute; a theme may move, resize or restyle any of them, and picks the class emblems.
The status frame is placed by the workspace's `touch_status` slot (`workspace.rml`, first in the
header), which puts it on a line of its own above the map's bar; a theme without the slot leaves it
where `touch_controls.rcss` puts it.
