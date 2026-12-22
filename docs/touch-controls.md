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
| A window (inventory, shop, dialog, login...) | Tap | Left click, once the pointer rested on the target for two frames, as a mouse would: an item grid picks up only an item it saw hovered. Items move as on a PC: tap to pick up, tap where it goes to drop. |
| A window | Drag | Press where the finger landed, then follow it (sliders, scroll bars, moving a window, dragging an item to another cell or slot). It works as soon as the finger moves: the press stays where the finger landed for two frames first, as a mouse pressed and then moved. |
| A list or box that scrolls (an options list, an open drop-down, a chat log) | Drag up or down | Scrolls it, as the wheel does; a tap there still clicks. Its scroll bar takes a drag as above. |
| A window | Hold still about half a second | Shows what is under the finger (an item's tooltip, a button's hint); lifting then clicks nothing. |
| A window | Hold still one second | Right click (use or equip an inventory item, as the right button does). To only read an item's tooltip, lift before the second: a longer hold uses or equips it. |
| A text field | Tap | Focuses it and opens the phone's keyboard. A tap outside the field's window takes the focus away and closes the keyboard. |
| The world | Tap | Left click: walk there, attack the monster, talk to the NPC, pick up the item. |
| The world | Hold and slide | The left button stays down: the hero keeps walking towards the finger. |
| A monster or player | Hold still about half a second | Turns into the right button, held: the selected skill is cast at it again and again until the finger lifts, also when the monster died meanwhile and left an item there. On bare ground a hold only walks. |
| The world | Two fingers, pinch | Zoom in and out (the wheel's zoom lock does not apply). |
| The world | Two fingers, twist, or slide up and down together | Switch to the Orbital camera and rotate it. |
| The world | Two fingers, quick tap | Back to the Default camera's starting view. |
| A window | Two fingers, slide up and down | Scroll it, as the wheel does. |

## The touch HUD

With the touch controls on, the touch HUD replaces the PC bar (gauges, Q/W/E/R slots, skill row,
experience and the bar's buttons), which hides and gives its room back to the windows; everything
the bar offered stays on the screen. The HUD shows in the world only, over it and under every
window: a window opened over a button covers it and takes the fingers there. Several buttons can be
held at once while another finger walks. The buttons are icons from the game's own art; holding
still over one with a mouse shows its name. The middle of the screen stays free for the hero.

**Top left, the hero's status frame**: the class emblem in a round gold rim (a card of the original
login screen per base class: the phoenix for the Dark Wizard and the Summoner, the lion for the
Dark Knight and the Rage Fighter, the scrolls for the Elf, the shark for the Magic Gladiator, the
rider for the Dark Lord), the name, the level line (`Lv 350`, then `ML 37` with a master level and
`R 12` with resets) and four gauges with "current / max": life (red, green while poisoned), mana
(blue), AG (gold) and SD (purple). The numbers shrink to fit their bar. The map's bar (map name,
coordinates, MU Helper buttons) and the chat move under the frame.

**Along the bottom edge, the experience bar**: progress through the level, its percentage at its
left end (the PC bar showed the tenth reached and the progress within it).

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

**The left edge, mid-height, Back**: a small gold arrow, Escape (see the phone's Back key below).

**Bottom right, for fighting**:

- **Attack** (the big button in the corner, showing the current skill and its cooldown): while
  held, the hero fights the monster picked last, or else the nearest one within 8 tiles: walks into
  range and casts the current skill, or attacks plainly when the skill can't be cast (no mana,
  cooling down, no skill). A buff, heal or defence skill is cast once on the hero instead.
- **The skills on hotkeys 1 to 5**, on an arc round it: only the hotkeys that hold a skill show.
  A tap selects the skill (as its number key) and attacks with it; holding keeps attacking.
- **Auto** (the big round button left of the arc): the MU Helper, start or stop (Home); lit green
  with the stop sign while it runs. In a town or another safe zone it does not start, and a tap says
  so in the system messages.
- **Pick up** (the hand, right of the arc's top end): Space, picks up the nearest item.
- **Skills** (above pick up): opens the list of every learned skill and the pet's commands, as the
  PC bar's current-skill slot did; a tap on one makes it the current skill (the attack button's)
  and closes the list. The hotkeys' numbers show on their skills.
- **Potions** (a strip of four above them, Q, W, E and R): the PC bar's item slots, with the item's
  picture and its count; a tap uses it, as its key does.

With a window docked on the right (inventory, character, party, the MU Helper setup...), the fight
buttons and the menu row move left of it, so it never covers them.

**Top right, a row of icons** (left of where the party list docks): **Inventory** (V),
**Character** (C; an orange lamp blinks when a quest waits, as the PC bar's button blinked),
**Chat** (Enter: opens the chat line and the phone's keyboard; a second tap closes it. The empty
line also closes when its keyboard closes, a tap lands outside it or Enter is pressed; a line being
written stays open), **Item names** (the eye: the names of the items on the ground; the lamp is lit
while they show) and **More** (its lamp blinks for a new letter or chat), which opens a small window
under the row with **Map** (Tab; the full-screen map covers the buttons, and a tap anywhere on it or
Back closes it), **Move** (M), **Party** (P), **Guild** (G), **Friends** (F), **Quests** (T),
**Helper setup** (Z), **Commands** (D), **Windows** (U, the window menu), **Camera** (back to the
starting view after a zoom or a twist; from the starting view, out to the widest one) and **Menu**
(Esc). A tap on one of them, on another button or anywhere else closes it. These send the PC key,
so they follow its rules: no inventory while a shop is selling, no chat line in Chaos Castle,
nothing while a text field is being typed in.

What took the PC bar's place:

| PC bar | Touch HUD |
|---|---|
| Life, mana, AG, SD gauges | The status frame's bars, "current / max" |
| Experience bar and its tenth | The bar along the bottom edge, with its percentage |
| Q/W/E/R slots | The potion strip |
| Skill row 1-5 | The arc round the attack button |
| Current skill and its skill list (pet commands too) | The attack button and the Skills list |
| Character, Inventory buttons (and their alerts) | The top-right row |
| Friend button (and its alert), Party, Guild, Commands, window menu | More |

## The phone's Back key

Back is Escape: it closes the More popover or the skill list, the full-screen map, the chat line or
the window on top, and with nothing open it opens the game menu. The HUD's back arrow does the same. It never closes the app (use the phone's Home or app
switcher for that). While the phone's keyboard is open, Back first closes the keyboard, as on any
Android app.

## Item names

On a PC the names of items on the ground show while Alt toggles them. A phone has no Alt, so with
the touch controls on they show from the start, and the **Item names** button toggles them.

## Themes

`touch_controls.rml`, styled by `themes/legacy/touch_controls.rcss` (the Season 2, Classic and
Legacy themes) and `themes/modern/touch_controls.rcss`. Each button names its action in its
`data-touch` attribute; a theme may move, resize or restyle any of them, and picks the class emblems.
The status frame is placed by the workspace's `touch_status` slot (`workspace.rml`, first in the
header), which puts it on a line of its own above the map's bar; a theme without the slot leaves it
where `touch_controls.rcss` puts it.
