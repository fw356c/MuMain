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
| A window | Drag | Press where the finger landed, then follow it (sliders, scroll bars, moving a window). |
| A window | Hold still about half a second | Shows what is under the finger (an item's tooltip, a button's hint); lifting then clicks nothing. |
| A window | Hold still one second | Right click (use or equip an inventory item, as the right button does). |
| A text field | Tap | Focuses it and opens the phone's keyboard. |
| The world | Tap | Left click: walk there, attack the monster, talk to the NPC, pick up the item. |
| The world | Hold and slide | The left button stays down: the hero keeps walking towards the finger. |
| A monster or player | Hold still about half a second | Turns into the right button, held: the selected skill is cast at it again and again until the finger lifts. On bare ground a hold only walks. |
| The world | Two fingers, pinch | Zoom in and out (the wheel's zoom lock does not apply). |
| The world | Two fingers, twist, or slide up and down together | Switch to the Orbital camera and rotate it. |
| The world | Two fingers, quick tap | Back to the Default camera's starting view. |
| A window | Two fingers, slide up and down | Scroll it, as the wheel does. |

## The on-screen buttons

Shown in the world only, over it and under every window: a window opened over a button covers
it and takes the fingers there. Several buttons can be held at once while another finger walks.
The PC HUD (gauges, experience, the PC skill row and Q/W/E/R slots) stays where it is: the touch
buttons only add what a keyboard and a right button gave, so the two never show the same thing
twice where it matters, and a tap on the PC HUD still works as a click.

Bottom right, for fighting:

- **Attack** (the big button, showing the current skill and its cooldown): while held, the hero
  fights the monster picked last, or else the nearest one within 8 tiles: walks into range and
  casts the current skill, or attacks plainly when the skill can't be cast (no mana, cooling down,
  no skill). A buff, heal or defence skill is cast once on the hero instead.
- **1 to 5** around it: the skills on hotkeys 1-5. A tap selects the skill (as its number key)
  and attacks with it; holding keeps attacking.
- **Pegar / Pick up** and **Q W E R** above: Space (pick up the nearest item) and the potion
  hotkeys, with what is left of each potion.

Top left, the menu: **Inventory** (V), **Character** (C), **Chat** (Enter: opens the chat line and
the phone's keyboard), **MU Helper** (Home: start or stop, the lamp is lit while it runs),
**Names** (the names of the items on the ground; the lamp is lit while they show) and **More**,
a drawer with **Map** (Tab), **Move** (M), **Party** (P), **Guild** (G), **Friends** (F),
**Quests** (T), **Helper setup** (Z), **Camera** (reset the view) and **Menu** (Esc). These send
the PC key, so they follow its rules: no inventory while a shop is selling, no chat line in Chaos
Castle, nothing while a text field is being typed in.

## Item names

On a PC the names of items on the ground show while Alt toggles them. A phone has no Alt, so with
the touch controls on they show from the start, and the **Names** button toggles them.

## Themes

`touch_controls.rml`, styled by `themes/legacy/touch_controls.rcss` (the Season 2, Classic and
Legacy themes) and `themes/modern/touch_controls.rcss`. Each button names its action in its
`data-touch` attribute; a theme may move, resize or restyle any of them.
