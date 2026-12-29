# Auto-update pipeline (PC and Android)

Players install the client once; after that the PC launcher (`MuLauncher.exe`) and the Android app update it
before the game starts, and an update is mandatory. This page is how a build gets from GitHub Actions to the
players. The key and the manifest tool: [`src/updater/README.md`](../src/updater/README.md). The launcher:
`src/updater/launcher/README.md`. The Android updater: [`build/android/README.md`](build/android/README.md).

```
season2-windows.yml ──> Release season2-pc-<run>       ──┐                         ┌─> MuLauncher.exe (PC)
  (client + launcher)    MuMain-season2-pc-full.zip      │  game VM, every 15 min  │
                         pc-update.zip                   ├─> update-server :8082 ──┤
season2-android.yml ──> Release season2-android-<run>  ──┘   /pc/  /android/       └─> the app (Android)
  (APK + data)           MuMain-<run>.apk, android.json(.sig)      /android-data/
                         android-data.zip
```

## 1. CI builds and signs

Both workflows start by hand on `season2-custom` (Actions, Run workflow) with the `server` input, the game
server's `host:port`. After the usual build and artifact:

- **Windows** builds the launcher (`dotnet publish src/updater/launcher/MuLauncher.csproj -c Release -r win-x64
  --self-contained true -p:PublishSingleFile=true`) and puts `MuLauncher.exe` at the client root, next to
  `Main.exe` (so the normal artifact has it too). It then stages the client (`Release/` plus `Data/` and
  `fonts/`), runs the manifest tool and publishes the Release `season2-pc-<run>` with:
  - `MuMain-season2-pc-full.zip`: the whole client, for new players (downloaded from GitHub, not from the VM);
  - `pc-update.zip`: `manifest.json`, `manifest.json.sig` and `files/` (every shipped file under its path).
- **Android** runs the manifest tool on the staged assets (`android-data`: the data channel, whose manifest also
  goes into the APK as `assets/data-manifest.json`, without the files the APK leaves out), builds the APK without
  `Data/` and `fonts/`, runs the tool on it and publishes the Release
  `season2-android-<run>` with `MuMain-<run>.apk`, `android.json`, `android.json.sig` and `android-data.zip`
  (`manifest.json`, `manifest.json.sig`, `files/`, `packs/`). The APK's versionCode is the run number, the same as in
  `android.json` and as the data manifest's `engine`. Both manifests carry the oldest APK that doesn't need this
  one (`minVersionCode` in android.json, `minEngine` in the data manifest): see "Android data" below.

Versions are `0.1.<run>` (run numbers count per workflow, so PC and Android numbers differ).

The update channel is skipped, with a warning in the run, unless all of these hold; the build artifact is
uploaded as before either way:

| Needed | Why |
|---|---|
| Branch `season2-custom` | Builds of other branches never reach players. |
| `server` input set | The launcher and the app derive the update host from it (port 8082). |
| Secret `MU_UPDATE_SIGNING_KEY` | The manifests are signed; clients refuse unsigned ones. |
| Windows: `src/updater/launcher/MuLauncher.csproj` exists | The channel needs the launcher. |
| Android: secret `MU_KEYSTORE_BASE64` (+ password, alias) | Android installs an update only with the same APK key. |

The private key is written to `$RUNNER_TEMP` for the manifest tool only and deleted after it; it never appears
in the log. The workflows have `contents: write` for `gh release create`.

## 2. The game VM serves

The OpenMU repository's `deploy/season2/install-vps.sh` adds the container `update-server` (nginx, port 8082,
GET/HEAD only, static files, read-only) and `fetch-client-updates.py`, run at install and every 15 minutes by cron.
It asks the public GitHub API for the newest release of each tag prefix, downloads `pc-update.zip` and the Android
assets, extracts them into a new folder and swaps a symlink, so a channel is never served half-written. Details
and maintenance commands: `deploy/season2/VPS.md` in OpenMU, section "Atualizações dos clientes".

| URL | Content | Cache-Control |
|---|---|---|
| `http://<host>:8082/pc/manifest.json` (+ `.sig`) | PC manifest | `no-cache` |
| `http://<host>:8082/pc/files/<path>` | each client file, path URL-encoded per segment | `no-cache` (same URL, new content in a later version; revalidated by ETag) |
| `http://<host>:8082/launcher-skin/manifest.json` (+ `.sig`), `files/<path>` | the launcher's pictures, published by the server's owner | `no-cache` |
| `http://<host>:8082/android/android.json` (+ `.sig`) | Android manifest | `no-cache` |
| `http://<host>:8082/android/MuMain-<run>.apk` | the APK | one year, immutable (the name carries the version) |
| `http://<host>:8082/android-data/manifest.json` (+ `.sig`) | Android data manifest | `no-cache` |
| `http://<host>:8082/android-data/files/<path>` | each data file, like `/pc/files/` | `no-cache` |
| `http://<host>:8082/android-data/packs/<name>.zip` | many data files in one, for the first download | `no-cache` |

The VM switches the Android data before the APK, and leaves the APK as it is when the data couldn't be fetched: the APK
carries no game data, so an app that installs it needs its data served already.

The VM verifies nothing: the clients check the manifest's signature with the public key built into them, then
every file's size and SHA-256.

## 3. The clients update

- **PC**: the launcher downloads `manifest.json` and its signature, verifies them, compares every listed file
  with the game folder and downloads only the missing or changed ones; then it starts `Main.exe`. Files the
  manifest doesn't list (the player's `config.ini`, logs, screenshots; the list is
  `src/updater/manifest-tool/src/exclusions.txt`) are never touched.
- **Android**: the app compares `android.json`'s versionCode with its own. When the newer APK is required, it
  downloads it, checks it and hands it to the system installer. Otherwise it compares the data manifest with its
  APK's own assets and downloads only the data files that differ into its storage, where the game reads them first;
  no installer, no "Instalar" tap.

## Android data

What counts as data: everything `android/stage.sh` stages as assets, in the APK or downloaded: `Data/` (interface, texts, items,
monsters, maps, textures, sounds), `fonts/`, `shaders/`, `config.ini.template`, the icon. The engine: the native
libraries (`libmain.so`, SDL, the .NET library) and the Java code. A data change reaches the players without an APK;
an engine change needs the APK, with the installer's tap.

CI decides per build which it is, in "Build the data channel": it hashes the sources the engine is built from (every
tracked file except `src/bin/Data`, `src/bin/fonts`, `docs/`, `tests/`, `*.md`, `.github/` but this workflow, and the
PC launcher) with the built-in server, and compares that with the previous release's `engineHash` in android.json:

- the same: `minEngine` (and `minVersionCode`) stay the previous release's, so players with any APK from that one on
  update only the data;
- different, or no earlier release, or the run's `apk_update` input checked: they become this run's number, and every
  player installs this APK once (the first build with the data channel is such a build).

To force an APK install for a native change the check misses, run the workflow with `apk_update` checked. A bump
can't be undone: the builds after it keep its `minEngine` while the engine stays the same.

What the app does with the data channel on each start (details: `docs/build/android/README.md`, "Data without a
new APK"):

| The data channel | The app |
|---|---|
| answers with a manifest signed by the update key, newer data | downloads it, mandatory: the game starts when it is in place |
| the same, but the download fails (network drop) | 3 automatic retries, then "Tentar novamente" or "Jogar com os dados atuais" |
| the first start of an APK without the data (CI's) | asks, then downloads everything in packs, about 480 MB; the game never starts without all of it |
| 404, no answer, 5xx (after 3 tries), a broken or unsigned manifest | starts the game with the current data, after a 2-second line "Servidor de atualização indisponível; usando os dados atuais." |
| data for a newer APK (`minEngine`) | the mandatory APK update; without a newer APK on the APK channel, the current data |
| data older than the APK | an APK with the data: its own. One without: waits, trying again every 30 seconds |

"The current data" is always one complete version: the last update that finished, or the own data of an APK that has it. A new
version is downloaded aside and switched to only when every file is there, so the VM not serving the data channel
(nginx not reloaded, the channel not fetched yet) never keeps a phone that has the data from starting, and an unsigned manifest is
never applied.

## Sounds and music

No build carries them (they can't be in a public repository). The server's owner publishes them from a computer that
has them, signed with the update key, to `http://<host>:8082/sounds/`; the launcher and the app download what is
missing after their own update. Optional on both: without the pack, or when its download fails, the game starts all the
same. See [`src/updater/sounds/README.md`](../src/updater/sounds/README.md).

## The launcher's pictures

The PC launcher's art is licensed to the server's owner and reaches the players the same way, from
`http://<host>:8082/launcher-skin/`, after the client's update; without it the launcher draws a plain header. See
[`src/updater/skin/README.md`](../src/updater/skin/README.md).

## A new build, end to end

1. Push the client changes to `season2-custom`. On Android a data-only change is downloaded by the app; a change of
   the engine's sources makes the APK mandatory (above).
2. Run "Season 2 Windows build" and/or "Season 2 Android build" with the `server` input.
3. Wait for the Release (Releases page of fw356c/MuMain); within 15 minutes the VM serves it (or, on the VM:
   `python3 fetch-client-updates.py updates` in `/opt/openmu-season2/server`).
4. Players get it on their next start.

To stop a broken build from spreading, delete its Release on GitHub before the VM fetches it; once served, publish
a fixed build (rolling back on the VM is possible, see VPS.md, but the cron moves back to the newest Release).
