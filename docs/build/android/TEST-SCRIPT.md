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

1. Loading screen, then the server list: screenshot. The picture must fill the whole screen.
2. Pick the server, tap the account field: screenshot with the keyboard open (the field must stay visible).
   Ask the player to type the account and password on the phone and log in, then continue.
3. Character selection, enter the game: screenshot.
4. Touch HUD: screenshot of the whole screen in the town. Note every touch button you see.
5. Each HUD button, one at a time: tap it, wait 1 s, screenshot, close what opened (tap the same button or
   `KEYCODE_BACK`), screenshot. Include the "More" menu and each of its entries.
6. Item names toggle: tap it twice, a screenshot after each tap.
7. Walk: tap the ground 1/4 of the screen to the right of the hero, wait 2 s, screenshot. Hold the ground for 3 s
   (`swipe X Y X Y 3000`) with a screenshot right after.
8. Inventory: open it; drag an item to an empty cell (`swipe`), screenshot; hold an item 0.6 s (tooltip shows
   while holding: take the screenshot during a 2000 ms hold from a second terminal, or skip), screenshot.
9. Potions and skills on the bottom bar: tap a potion slot, screenshot; tap a skill slot, screenshot.
10. Fight: go to a map with monsters (the "More" → Move list or the player's help), hold the attack button 3 s,
    screenshot during or right after; hold on a monster 2 s, screenshot.
11. Options (Menu → Options): change "Resolução" to 100 %, screenshot; tap a few buttons to check the taps
    still land; back to "Automática", screenshot.
12. Background and back: `adb shell input keyevent KEYCODE_HOME`, wait 5 s, start the game again
    (`adb shell monkey -p org.mumain.client 1`), wait 5 s, screenshot (no black screen).
13. Chat: tap the chat button, screenshot with the keyboard, type `adb shell input text "teste"`, Enter, screenshot.

The player tests by hand what adb can't do (two fingers): pinch zoom, twist to rotate the camera, two-finger tap to
reset it; ask them how it felt and write it down.

## Collect

1. Stop the logcat.
2. `adb pull /sdcard/Android/data/org.mumain.client/files mu-test/files` (MuError.log and config.ini).
3. Write `mu-test/notes.md`: each step, what you saw, anything wrong, and the player's notes on the gestures.
4. Zip `mu-test` (without passwords; MuError.log and config.ini hold none in plain text) and tell the player
   where the zip is, to send it.
