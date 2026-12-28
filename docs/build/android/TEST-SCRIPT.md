# Android test script (for a local assistant with adb)

A script a Claude session on the player's computer runs with the phone on USB (USB debugging on, `adb devices`
lists it). It drives the game with `adb shell input`, takes a screenshot after every step, and packs everything
into one zip to send back. Look at each screenshot before the next step: the buttons' places are found on the
screenshots, not assumed.

Never type the account's password through adb or into the chat: the player types it on the phone.

## Setup

1. Install the APK the player downloaded (artifact `MuMain-season2-android-arm64` of the latest
   `season2-android.yml` run): `adb install -r <apk>`.
2. `adb shell wm size` gives the screen's size (e.g. 1080x2340, landscape 2340x1080); use landscape coordinates.
3. Make a folder `mu-test` and keep every file there. Helpers:
   - screenshot: `adb exec-out screencap -p > mu-test/NN-name.png`
   - tap: `adb shell input tap X Y`
   - hold (long press): `adb shell input swipe X Y X Y 1200` (the last number is milliseconds)
   - drag: `adb shell input swipe X1 Y1 X2 Y2 600`
   - key: `adb shell input keyevent KEYCODE_ENTER` (or `KEYCODE_BACK`)
4. Start a log: `adb logcat -c` then `adb logcat -v time > mu-test/logcat.txt` in the background.
5. Start the game: `adb shell monkey -p org.mumain.client 1`.

## Steps (screenshot after each one, named in order)

1. Loading screen, then the server list: screenshot. The picture must fill the whole screen. The groups are a column
   of big buttons left of the middle (the picked one gold), the channels big rows right of it, each name over its
   load bar.
2. Pick the server: the login is a framed panel in the middle (silver scroll corners, as the HUD's window menu), the
   server's name in gold on top, Conta and Senha over two tall fields, an eye at the password's end, Lembrar conta
   and Lembrar senha side by side, a gold Entrar and Cancelar: screenshot. Tap the eye: the password shows as text,
   screenshot; tap it again: dots. Tap the account field: the panel jumps to the top of the screen, the server's
   name hides, and both fields stay above the keyboard: screenshot with the keyboard open. Tap Lembrar conta's label
   (not its box): it toggles. Ask the player to type the account and password on the phone (the keyboard's Enter
   goes from the account to the password, then logs in), then continue.
3. Character selection: Criar, Menu, Entrar and Apagar are big buttons along the bottom, screenshot. Open Criar:
   the name field takes a tap anywhere on its frame and the screen pans so it and OK stay above the keyboard,
   screenshot; Cancelar. Enter the game: screenshot.
4. Touch HUD: screenshot of the whole screen in the town. Note every touch button you see. The PC bar
   (dragons, orbs, Q/W/E/R) and the map's bar (map name, wrench/pause, Invasions) must be gone; check the
   status frame top left (emblem, name, level, four bars with "current / max" that fit, the map and position
   under them), the system messages under it (at most three short lines), the chat three lines at the
   bottom centre, the thin experience bar along the bottom edge with its percentage (EXP MAX at level 400),
   the joystick ring bottom left, the back arrow in the bottom-left corner, the Invasions icon in the
   top-right row, and bottom right the attack button, the skill arc, Auto, pick-up, the
   Skills button and the potion strip with the potions' pictures and counts.
5. Each HUD button, one at a time: tap it, wait 1 s, screenshot, close what opened (tap the same button or
   `KEYCODE_BACK`), screenshot. Include the "More" menu and each of its entries (Comandos de chat and Roulette;
   no Commands and no Windows entry), and the Invasions icon: it opens a small window under the row, right-aligned
   with it like More (not the old window at the top left over the status frame), listing the running
   invasions with their monsters alive, or "Nenhuma invasão ativa."; tapping outside it, tapping a
   monster row and `KEYCODE_BACK` each close it, screenshot each. With the inventory open, screenshot: the
   inventory stands large in the middle, the world and the HUD's buttons dimmed behind it (step 33). Open the MU Helper setup (More → Helper setup): it must fit between the status frame
   and the screen's bottom, with six tabs (Caça, Skills, Cura/Buffs, Coleta, Itens extras, Outros) and Fechar,
   Inicialização and Salvar whole along its bottom; tap each tab, screenshot each.
   Every window that opens (inventory, character, vault, shops, trade, chaos machine, NPC dialogue, quests, party,
   guild, friends, options, MU Helper, Move, chat commands, roulette, cash shop, bank, invasions, a confirmation,
   the item popover, the player menu, the game menu) must wear the same frame: the window menu's silver scroll
   corners and lines over dark stone, and (where it had one) a gold close mark in a silver ring at its top right
   that closes it. Item grids must still sit on their cells.
6. Item names: in a map with many drops, screenshot (lamp lit: every drop's name, still while walking); tap it:
   none, screenshot; tap it: back on.
7. Walk: tap the ground 1/4 of the screen to the right of the hero, wait 2 s, screenshot. Hold the ground for 3 s
   (`swipe X Y X Y 3000`) with a screenshot right after.
8. Inventory: open it; tap an item: it lights gold and a framed popover opens right of the inventory with the item's
   tooltip and its buttons (a potion: Usar, Pôr no atalho, Mover, Largar; a weapon: Equipar...), screenshot. Tap Mover: the
   popover closes, a bar right of the inventory says "Toque onde o item vai" and the free cells light green, screenshot; tap an
   empty cell: the item lands there, screenshot. Tap an item, Mover, then tap the dimmed world: the item goes back. Tap
   an item and press `KEYCODE_BACK`: only the popover closes. Hold an item 2 s (`swipe X Y X Y 2000`): its popover
   opens (the PC's big tooltip never shows), lifting leaves it open, and nothing is used or equipped. Tap Largar on a cheap item: a confirmation asks first; cancel it. Tap an
   equipped item (a slot): Desequipar and Mover. Tap Organizar (bottom row of the inventory): the items move one by
   one into a packed order and the system messages say it is sorted, screenshot before and after.
9. Potions and skills: tap the first potion of the strip (lose some life first if you can), screenshot: its
   count drops by one. Tap the Skills button: the five shortcuts and the list of every learned
   skill open, screenshot; tap a skill: the attack button shows it, the shortcuts light up and the list stays; tap
   shortcut 2: the skill stands there and on the arc, screenshot. Hold shortcut 2 for 1.5 s: it is empty again. Press
   `KEYCODE_BACK`: only the list closes. In the inventory tap a potion, Pôr no atalho, 3: the strip's third slot shows
   it with its count. Leave the game and enter again: the shortcuts are as you left them.
10. Fight: go to a map with monsters (the "More" → Move list or the player's help), hold the attack button 3 s,
    screenshot during or right after; hold on a monster 2 s, screenshot.
11. Options (Menu → Options): change "Resolução" to 100 %, screenshot; tap a few buttons to check the taps
    still land; back to "Automática", screenshot.
12. Background and back: `adb shell input keyevent KEYCODE_HOME`, wait 5 s, start the game again
    (`adb shell monkey -p org.mumain.client 1`), wait 5 s, screenshot (no black screen).
13. Chat: tap the chat button, screenshot with the keyboard, type `adb shell input text "teste"`, Enter, screenshot.
14. Joystick: find the ring bottom left on the screenshot (its centre: RX RY). Drag from the centre up
    and hold: `adb shell input swipe RX RY RX $((RY-120)) 3000`, screenshot during the hold from a
    second terminal and right after: the hero walked away from the camera and stopped when the swipe
    ended (no walking on by several tiles). Repeat to the right (`RX+120`), to the left and down. A
    plain tap on the ring (`input tap RX RY`) must not move the hero; a tap elsewhere on the ground
    still walks there.
15. Back arrow (bottom-left corner): open the inventory, tap the arrow: it closes, screenshot. Tap
    it again with nothing open: the game menu opens, screenshot; close it.
16. Auto: in town tap Auto: the system messages say the helper runs only in the field, screenshot.
    In a map with monsters tap it: it lights green with a stop sign and the hero fights, screenshot;
    tap again: it stops.
17. Messages: kill monsters at level 400 (or anything that repeats a message): the line shows once with a
    count `(xN)` and goes after a few seconds; a chat line from another player shows at the bottom centre.
18. Status frame: after a fight or a potion, screenshot: the bars and numbers follow life, mana, AG and
    SD; the level line shows the level (and master level, resets when the hero has them).
19. Scrolling like an app (`adb shell input swipe` is a drag; a short duration is a flick). For each list:
    screenshot, slow drag up by 1/4 of the screen over the list's rows (not its scroll bar) in 1500 ms,
    screenshot (the rows moved about as far as the finger, nothing was clicked or opened), then a flick
    up by 1/5 of the screen in 80 ms and a screenshot right away and one 2 s later (it glided on past
    where the finger stopped, then stopped; at the end of the list it stops there):
    - More → Move: the map list.
    - Chat button, then the chat's frame (the chat history, several lines in it): drag down shows older lines.
    - Menu → Options: the options list, and an open drop-down.
    - More → Comandos de chat: the command list scrolls by whole rows.
    Then flick a list and tap it at once while it glides: it stops and nothing is clicked; tap a row again:
    it is clicked. A drag on a scroll bar still moves it. A sideways drag over the Move list scrolls nothing.

20. Shops: open an NPC shop; tap an item of the shop: Comprar, tap it, the item is bought, screenshot. Tap an
    item of the inventory: Vender (and Mover), tap Vender: it is sold (an expensive one asks first). Open the vault:
    tap an item in it, Mover, tap an inventory cell: it moves, screenshot.
21. Chat commands (More → Comandos de chat, or O): the commands are tall buttons, six at a time;
    pick `/f` (or another with a number): "Remover dos favoritos" / "Adicionar aos favoritos" and "Salvar como
    modelo" are two wide buttons, screenshot; tap the value box: the number keyboard opens, screenshot; type,
    Executar. The templates page (right button): each row with a big red x to remove it.
22. Quick commands: More → Comandos rápidos: a popover with the server's commands (Reset, Auto reset, Auto
    pontos, Pick, Loja offline, Roleta, Recompensa diária: only those the server has), screenshot. Tap Auto
    reset: the server answers on/off in the system messages; tap it again. Tap Reset: a confirmation asks first;
    cancel it. Tap Auto pontos: the chat commands window opens on `/auto`, with its values to fill.
23. Jewel bank (J, or the server's command): rows with the jewel and its count, scroll the list with a drag;
    tap a jewel: an amount field (tap it: the number keyboard), quick steps 1 / 10 / Tudo, and Sacar N /
    Depositar N / Depositar tudo / Voltar, screenshot; tap 10 then Sacar 10: ten come into the inventory.
    With the bank open, tap a jewel of that kind in the inventory: the popover offers "Depositar no banco", which
    deposits one.

24. Move (More → Move): a wider list of cards, about six at a time, the map's name large and under it its level (and
    master level / resets) and its zen; maps the hero can't go to are grey with the missing part red, screenshot.
    Tap a grey card: nothing. Tap a white card: it gets a gold frame and the button under the list says "Mover para
    <mapa>", screenshot; drag the list: it scrolls, the pick stays; tap the button: the hero warps. Open it again: no
    card is picked; tap a card twice: the second tap warps.
25. Small buttons: tap just beside (a few mm off) a window's close mark (character, inventory, party, quests), the
    storage's page arrows, a stat's + in the character window and the MU Helper's +/-: each still works. Tap the
    empty space of the inventory's grid next to the buttons along its bottom while moving an item (Mover): the item
    lands in the cell, no button acts.
26. Windows for fingers, one screenshot each (`--body-class touch` look): Options (Menu → Options: taller rows,
    tabs and drop-downs; open a drop-down and pick a value), Friends (More → Friends: bigger window, tabs, rows,
    buttons and the window's corner buttons), a letter (write one: To, Subject, the text), the guild window's
    member list, an NPC's answers (talk to an NPC with choices, a quest NPC), the chaos machine's socket list, the
    server list (taps between two channels pick the nearer).
27. Keyboard fields, each: tap it, the keyboard opens and the field stays visible above it (screenshot with the
    keyboard up); type; then the keyboard's action key: letters To → Subject → text; the guild name, the jewel
    bank's amount, the MU Helper's numbers and its item name, the shop's title: the keyboard closes. Numbers (MU
    Helper's distance and delays, the trade's and vault's zen, a shop price, the jewel bank's amount): the number
    keyboard. Back closes the keyboard and the field lets go of the keys (the hotkeys work again). Fields low in a
    window (the jewel bank's amount, a letter's text, the chat) must not hide under the keyboard.
    In More → Comandos de chat, `/auto`: tap the Amount box (keyboard up), then tap another parameter, a command row and
    the empty part of the window: the keyboard closes whenever no box shows a caret, screenshot each.

28. Player menu (needs a second character online, standing next to the hero in a town; note its screen position
    PX PY): hold on it 1 s (`adb shell input swipe PX PY PX PY 1000`): a framed menu opens beside it with its name
    (and guild) and buttons (Troca, Grupo, Sussurrar, Adicionar amigo, Seguir, Duelo; Guilda only when it is a guild
    master and the hero has no guild), screenshot. Nothing was attacked or cast. Tap outside: it closes. Open it and
    press `KEYCODE_BACK`: it closes. Open it, tap Sussurrar: the chat line opens with the name in the whisper field
    and the keyboard, screenshot. Tap Troca: the other player gets the trade request (screenshot on both). Walk 6
    tiles away from it, open the menu and tap Grupo: the hero walks to it and the invitation goes out. Tap Seguir and
    walk the other character: the hero follows. Hold on a monster 2 s: the skill is still cast at it.
    More must have no Commands entry; Comandos de chat opens the chat commands window.
29. PvP attack (needs the second character and a duel): from the menu, Duelo; once the other player accepts, tap
    them, then hold the attack button: the hero attacks the opponent, screenshot. Outside a duel (a peaceful player
    tapped, then the attack button): the hero attacks the nearest monster, never the player.

30. Quest NPC (a Dark Knight of level 150 or more, the class-change quest; or any character at an NPC that gives a
    quest, such as Sebina the Priest in Devias or Marlon): walk to the NPC, screenshot with the NPC on screen (note
    where it stands: under the joystick's area, beside the hero...). Tap the middle of its body once, wait 2 s,
    screenshot. Tap it again a second time from right beside it, screenshot. If a dialog opens, tap each answer in
    turn up to the one that starts the quest, screenshot after each. Then talk to a shop NPC the same way, screenshot.
    Write down the time of each tap. MuError.log gets a `[touch]` line for every step of a talk (with the touch
    controls on only): `Finger at (x, y) taken by HUD control N` (a HUD button or the joystick's area took the finger),
    `World press at (x, y): NPC i (number n) ...` (what was under the finger; NPC -1 means it missed the NPC),
    `Click on NPC number n ...`, `Talk request to NPC key k`, the server's answer (`Quest dialog answer: quest q state s`,
    `NPC window answer w`, or `NPC number n says: ...`), and `Quest dialog closed ...` / `A walk closes the quest dialog`.
    Copy every `[touch]` line around those times into notes.md.

The player tests by hand what adb can't do (two fingers): pinch zoom, twist to rotate the camera, two-finger tap to
reset it; walking with the left thumb on the joystick while the right thumb holds the attack button or taps
skills and potions; turning the camera and checking that up on the joystick still walks away from the camera;
scrolling the lists above with a thumb, quick flicks and catching a glide (does it feel like a phone's lists?);
ask them how it felt and write it down.

## Collect

1. Stop the logcat.
2. `adb pull /sdcard/Android/data/org.mumain.client/files mu-test/files` (MuError.log and config.ini).
3. Write `mu-test/notes.md`: each step, what you saw, anything wrong, and the player's notes on the gestures.
4. Zip `mu-test` (without passwords; MuError.log and config.ini hold none in plain text) and tell the player
   where the zip is, to send it.
31. Talk button (Devias, any character): walk into the church to about 4 tiles from Sebina the Priest and stop
    (from outside the church she is not offered, as a click outside doesn't pick her).
    Screenshot: the big attack button shows the talk cursor, **Falar** and Sebina's name on a plate under it. Tap it
    once: the hero walks to her and her dialog opens, screenshot; MuError.log gets `Talk button: NPC i (number 235)
    ...` and the usual `Click on NPC number 235 ...` and `Talk request ...` lines. Close the dialog. Stand where two
    NPCs are near (by the shops), tap the button twice quickly before a window opens: the second tap goes to the
    other NPC, screenshot. Walk slowly away from the NPCs: the button turns back into the attack button a tile
    later than it turned into Falar, without flickering at the edge, screenshot. Near a town guard, or outside
    the town, it stays the attack button.
32. MU Helper setup (More → Helper setup), one screenshot after each step: Caça: tap the label of "Posição Original":
    its switch turns; tap + and - beside Alcance: the number moves (0 to 6); tap the seconds' field: the number
    keyboard, the field above it; tap -/+: the number steps. Skills: tap Skill 1's tile: the picker opens left of
    the window with big tiles; tap one: it shows in the tile; hold the tile 1 s: it clears. Turn Atraso on: Cond turns
    off; tap Config. beside Cond: the condition page opens beside the window; tap a whole choice row: it is picked.
    Cura/Buffs: Config. beside Poção: the threshold page; drag the bar and tap - and +: the percent follows. Coleta:
    turn "Pegar todos" on: "Pegar itens selecionados" turns off. Itens extras: type a name, Incluir: it is listed;
    drag the list (with several names); tap a row, Excluir: it goes. Salvar: the window closes; open it again: every
    change is still there. On a PC the MU Helper window must look exactly as before.
33. Larger item windows (Lorencia, the vault's NPC and a shop's): open the inventory: it opens in the middle in two
    panes, the equipment and Zen/WC/WP/GP on the left, the grid with Fechar, Reparar, the shop button and Organizar
    under it on the right, the world dimmed around it, a free column on its right, screenshot. Its cells must be about
    1.7 times as big as before (about 40 units on a 6.4" phone) and every item must sit on its cells, as large as them
    (check a 1x1 potion, a 2x3 armour and a 2x4 weapon), and in its equipment slot; screenshot, zoomed crops welcome.
    Tap an item in each corner cell of the grid: each opens its own popover in the column on the right, level with
    it, never over the grid, screenshot. Hold an equipped item 2 s: its popover opens, no tooltip. Tap the dimmed
    world: the inventory closes; open it, tap an item, tap the dimmed world: only the popover closes. Open the
    vault: the vault takes the left pane, the inventory shows only its bag on the right (no equipment), screenshot.
    Mover an item from the bag into the vault and one back: the green cells show in both, the item lands where tapped,
    screenshot each. Close the vault (its close mark): the inventory closes too, as on a PC. Open an NPC shop: the
    same two panes, shop left; buy with Comprar and sell with Vender, screenshot. Tap Organizar with the shop open:
    the items move inside the bag. Open the trade with the second character (if online): the trade left, the bag
    right. On a PC (or `MU_TOUCH_CONTROLS=0`) the inventory, the vault and the shops must dock on the right exactly as
    before, with the PC's tooltips.
34. Paged vault and shop, Chaos Machine (Lorencia's vault NPC and a shop, Noria's Chaos Goblin): open the vault: its
    cells are exactly as big as the bag's beside it, it shows 8 rows, the title ends in "pág. 1/2" and a strip down
    the grid's right side has ▲ (dim), "1/2" and ▼, with a red number on ▼ when items lie wholly on rows 9-15,
    screenshot. Tap ▼: rows 8-15 show (row 8 on both pages), "pág. 2/2", the red number moves to ▲, screenshot. Put a
    tall item (a 2x3 armour or a 1x4 staff) with Mover so it stands on rows 7-9: it is cut at the grid's edge on both
    pages, never drawn over the zen bar or the title, and a tap on its visible part opens its popover, screenshot.
    Mover an item from the bag to page 2: the green cells are page 2's, it lands where tapped. With the vault full on
    page 1 and free on page 2, Para o baú on a bag item: it goes to page 2 (the number on ▼ goes up). Close and open
    the vault: page 1 again. Open an NPC shop with more than 8 rows of items: the same, its items where the server put
    them; buy from page 2 with Comprar, sell a bag item with Vender and by Mover onto the shop, screenshot each. Talk
    to the Chaos Goblin: the "Select method of combination" menu opens with its frame in the column on the right, not
    over the windows, screenshot; pick Regular Combination: the machine shows beside the bag with cells as big as the
    bag's, its texts inside its frame (none cut at the right edge), "Please upload the assembly" under the grid and
    Mix at the bottom right, screenshot; put a chaos item in and mix. On a PC the vault, the shops, the Chaos Machine
    and the menu must look exactly as before (15 rows, no strip).
35. One tap opens an item (any item window): tap an item quickly once, without holding, in the bag, an equipment
    slot, the vault (both pages), an NPC shop, another player's shop and your own, the trade (yours and the partner's:
    the partner's shows only its text, no buttons), the Chaos Machine and the lucky items: each time the popover
    opens at once, screenshot each. Tap the same item again: it stays open. Tap another item: it shows that one. Tap
    an empty cell: it closes and nothing else happens (nothing bought, nothing picked up). Tap at a normal pace (not
    a flick, the finger down about a tenth of a second) many times in a row on different items, in every item window:
    each tap opens its item at once, the one before closes, never a hold needed. Tap an item in a cell next to a
    button (Organizar, the close mark, a page arrow): the item opens, the button does nothing. With the popover open,
    tap its buttons: they act on the item shown, not on an item under them. Tap with a finger that slides
    a little while tapping: it still opens. Hold an item 1 s: it opens too, no right click. Mover an item and tap a
    free cell: it drops there (also after resting the finger on the cell). Jewel bank: tap a row: its page opens (a
    list, not a grid). On a PC a click still picks an item up as before.
36. Status portrait and avatar: in the world, tap the round portrait at the top left once: the character window
    opens, screenshot; tap it again: it closes. Without an avatar uploaded the class emblem shows in the rim. Upload
    an avatar for this character on the website, then open the character window with the portrait (or wait ten
    minutes): the picture shows inside the gold rim, round, its edge under the rim, screenshot. Log out, close the game
    with the phone's airplane mode on, start it and enter the world: the avatar shows at once from the cache,
    screenshot. Switch to another character without an avatar: the emblem shows, not the first one's picture. Delete
    the avatar on the website, open the character window with the portrait after 30 seconds: the emblem comes back,
    screenshot. Logcat: no "Avatar of" warnings. On a PC (or `MU_TOUCH_CONTROLS=0`) nothing changes.
37. Mandatory update (with the owner's update server on the VM; the APKs signed with the same release key): install
    an older build with the updater (`adb install -r <older apk>`), log in once with Lembrar conta. Publish a newer
    build on the channel (a newer `season2-android.yml` run and `install-vps.sh`, or by hand: its APK, android.json
    and android.json.sig in the server's `android/` folder), check `curl http://<host>:8082/android/android.json`
    shows the higher versionCode. Start the game: the opening picture with "Verificando atualizações…", then
    "Atualização obrigatória" with both versions and the size, screenshot. `KEYCODE_BACK`: the app closes. Start it
    again and tap "Baixar e instalar": without "Install unknown apps" allowed, the explanation and "Abrir
    configurações" show, screenshot; open it, allow, come back with `KEYCODE_BACK`: the download starts by itself.
    During the download, screenshot (the gold bar, "X de Y MB"); turn airplane mode on: "O download foi
    interrompido", screenshot; off again and "Tentar novamente": it goes on from where it stopped. Android's
    confirmation (if it shows): screenshot, tap Atualizar/Instalar. On a Xiaomi phone (MIUI or HyperOS) the session
    may be refused: then "A instalação direta não funcionou neste aparelho" shows and Android's or MIUI's installer
    opens by itself with the update, screenshot (logcat: "Install status 1: INSTALL_FAILED_INTERNAL_ERROR..." and
    "Installing ... with Android's installer app"); tap Cancelar first: "A atualização ainda não foi instalada" with
    "Instalar pelo instalador do Android" and "Sair", screenshot, the game doesn't start; tap the button and then
    Instalar/Atualizar. The app closes; open it from the icon: no update
    screen, the game starts, `adb shell dumpsys package org.mumain.client | grep versionName` shows the new version,
    and the login screen still has the remembered account. Start the app in airplane mode: "Sem conexão com o
    servidor de atualizações" with "Tentar novamente" and "Sair", the game doesn't start, screenshot. Logcat
    `adb logcat -s MuMainUpdate`: the channel's and the installed versions, any install status.
38. Data update without a new APK (the update server on the VM, a build with this updater installed): run
    `season2-android.yml` again with only a data change (a text in `Data/Local`, a `.rml`), wait for the VM
    (`curl http://<host>:8082/android-data/manifest.json | head` shows the new version, and `android.json`'s
    `minVersionCode` is the installed build's versionCode or lower). Start the game: no "Atualização obrigatória";
    "Verificando os dados do jogo…", then "Atualizando dados… X de Y" with the gold bar and "a de b MB", screenshot;
    the game opens by itself and shows the change, screenshot. Logcat `adb logcat -s MuMainUpdate`: "Data update: N
    files ..." with only the changed files, and the game's log "Content: the update's files in ... come first".
    Start again: no download, the game starts at once. During a download turn airplane mode on: after the automatic
    retries "Não foi possível baixar os dados novos do jogo" with "Tentar novamente", "Jogar com os dados atuais" and
    "Sair", screenshot; `adb shell run-as org.mumain.client ls files/data-overlay` shows `staging/`, and
    `files/data-overlay/root/` still holds only the previous version. "Jogar com os dados atuais": the game opens
    without the change; close it. Airplane mode off and start again: the download goes on (the files already
    downloaded are kept) and the game shows the change. `adb shell run-as org.mumain.client ls
    files/data-overlay/root/Data/Local` lists only the changed files, and `staging/` is gone. Data channel missing
    (on the VM rename `android-data/manifest.json`, or before nginx serves it): start the game: "Servidor de
    atualização indisponível; usando os dados atuais." for 2 seconds, then the game with the last data, screenshot;
    logcat "Data channel unavailable (... HTTP 404)". Put the file back. A run with `apk_update` checked (or a native
    change) brings the "Atualização obrigatória" screen of step 37 instead.
39. Event brackets by level (a character of the third class, e.g. Grand Master, of level 103, with an Invisibility
    Cloak +2 and a Devil's Invitation +1 in the inventory): talk to the Messenger of Archangel in Devias: the window
    lists Castle 1 to 7 with their levels and no "Castle 8 (Master Level)"; only "Castle 2 (81~130)" is enabled,
    screenshot. Tap it while Blood Castle is open: the character enters Blood Castle 2 (with the cloak +8 instead:
    "Você precisa de um ingresso para entrar neste evento" from the messenger). Charon in Noria: Devil Square 1 to 6,
    no Devil Square 7, only Devil Square 1 (15~130) enabled, screenshot. Long press an Armor of Guardsman: the table
    lists Chaos Castle 1 to 6 and highlights 2 (50~119), no row of the master level, screenshot. A Dark Lord or Magic
    Gladiator (or their third class) of level 103: Castle 2 (61~110) is enabled.
