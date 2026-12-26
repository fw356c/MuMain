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
  (APK)                  MuMain-<run>.apk, android.json(.sig)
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
- **Android** runs the manifest tool on the signed APK and publishes the Release `season2-android-<run>` with
  `MuMain-<run>.apk`, `android.json` and `android.json.sig`. The APK's versionCode is the run number, the same
  as in `android.json`.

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
| `http://<host>:8082/android/android.json` (+ `.sig`) | Android manifest | `no-cache` |
| `http://<host>:8082/android/MuMain-<run>.apk` | the APK | one year, immutable (the name carries the version) |

The VM verifies nothing: the clients check the manifest's signature with the public key built into them, then
every file's size and SHA-256.

## 3. The clients update

- **PC**: the launcher downloads `manifest.json` and its signature, verifies them, compares every listed file
  with the game folder and downloads only the missing or changed ones; then it starts `Main.exe`. Files the
  manifest doesn't list (the player's `config.ini`, logs, screenshots; the list is
  `src/updater/manifest-tool/src/exclusions.txt`) are never touched.
- **Android**: the app compares `android.json`'s versionCode with its own, downloads the APK, checks it and hands
  it to the system installer.

## A new build, end to end

1. Push the client changes to `season2-custom`.
2. Run "Season 2 Windows build" and/or "Season 2 Android build" with the `server` input.
3. Wait for the Release (Releases page of fw356c/MuMain); within 15 minutes the VM serves it (or, on the VM:
   `python3 fetch-client-updates.py updates` in `/opt/openmu-season2/server`).
4. Players get it on their next start.

To stop a broken build from spreading, delete its Release on GitHub before the VM fetches it; once served, publish
a fixed build (rolling back on the VM is possible, see VPS.md, but the cron moves back to the newest Release).
