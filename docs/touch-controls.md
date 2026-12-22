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

## The on-screen buttons

Shown in the world only, over it and under every window: a window opened over a button covers
it and takes the fingers there. Several buttons can be held at once while another finger walks.
The buttons are icons from the game's own art; holding still over one with a mouse shows its name.
The left half of the screen stays free for the hero's frame, the target and the chat.

The PC HUD (gauges, experience, the PC skill row and Q/W/E/R slots) stays where it is and takes
taps: a tap on a **potion slot** uses its potion (as its key, or the right button on a PC), a tap
on a **skill slot** selects that skill (as its number key). So the touch buttons don't repeat them;
they only add what a keyboard and a right button gave.

Bottom right, for fighting (right of the PC bar where the screen is wide enough, above it where it
is not):

- **Attack** (the big button in the corner, showing the current skill and its cooldown): while
  held, the hero fights the monster picked last, or else the nearest one within 8 tiles: walks into
  range and casts the current skill, or attacks plainly when the skill can't be cast (no mana,
  cooling down, no skill). A buff, heal or defence skill is cast once on the hero instead.
- **The skills on hotkeys 1 to 5**, on an arc round it: only the hotkeys that hold a skill show.
  A tap selects the skill (as its number key) and attacks with it; holding keeps attacking.
- **Pick up** (the hand, at the arc's top end): Space, picks up the nearest item.

Top right, a row of icons (left of where the party list docks): **Inventory** (V), **Character**
(C), **Chat** (Enter: opens the chat line and the phone's keyboard; a second tap closes it. The empty
line also closes when its keyboard closes, a tap lands outside it or Enter is pressed; a line being
written stays open), **MU Helper** (Home: start
or stop; the lamp is lit and the icon turns to the stop button while it runs; in a town or another
safe zone it does not start, and a tap says so in the system messages), **Item names** (the
eye: the names of the items on the ground; the lamp is lit while they show) and **More**, which
opens a small window under the row with **Map** (Tab; the full-screen map covers the buttons, and a tap anywhere on it or Back closes it), **Move** (M), **Party** (P), **Guild** (G),
**Friends** (F), **Quests** (T), **Helper setup** (Z), **Camera** (back to the starting view after a zoom or a twist; from the starting view, out to the
widest one) and **Menu**
(Esc). A tap on one of them, on another button or anywhere else closes it. These send the PC key,
so they follow its rules: no inventory while a shop is selling, no chat line in Chaos Castle,
nothing while a text field is being typed in.

## The phone's Back key

Back is Escape: it closes the More popover, the full-screen map, the chat line or the window on top,
and with nothing open it opens the game menu. It never closes the app (use the phone's Home or app
switcher for that). While the phone's keyboard is open, Back first closes the keyboard, as on any
Android app.

## Item names

On a PC the names of items on the ground show while Alt toggles them. A phone has no Alt, so with
the touch controls on they show from the start, and the **Item names** button toggles them.

## Themes

`touch_controls.rml`, styled by `themes/legacy/touch_controls.rcss` (the Season 2, Classic and
Legacy themes) and `themes/modern/touch_controls.rcss`. Each button names its action in its
`data-touch` attribute; a theme may move, resize or restyle any of them.
