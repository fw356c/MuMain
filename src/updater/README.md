# Auto-update (PC launcher and Android app)

Players never download a client by hand after the first install: the PC launcher (`launcher/`) and the Android app
check the game VM's update server on start, download what changed and refuse anything not signed with the update
key. How the whole pipeline fits (CI, GitHub Releases, the VM): [`docs/auto-update.md`](../../docs/auto-update.md).

| Path | What it is |
|---|---|
| `launcher/` | The PC launcher, MuLauncher.exe (its own README). |
| `manifest-tool/` | The command-line tool CI uses to build and sign the update channels. |
| `sounds/` | The sound pack: the list of the files the game uses and the script that publishes them (its own README). |
| `mu-update-pub.pem` | The update key's public half, built into the launcher and the app. |

## The update key

The manifests are signed with an ECDSA P-256 key. Its public half is committed as `mu-update-pub.pem` (SHA-256 of
its DER form starts with `415f8128f2ce1231`); its private half is the repository secret `MU_UPDATE_SIGNING_KEY`, and
the owner keeps an offline backup. Without the secret, CI publishes no update channel (a warning in the run); a
launcher or app built with a placeholder or missing public key refuses every update.

To create the key again (a lost or leaked key):

1. Generate the pair on a trusted computer (OpenSSL; Git for Windows ships it in `C:\Program Files\Git\usr\bin`):

   ```sh
   openssl ecparam -name prime256v1 -genkey -noout | openssl pkcs8 -topk8 -nocrypt -out mu-update-key.pem
   openssl ec -in mu-update-key.pem -pubout -out mu-update-pub.pem
   ```

2. Store the **private** key as the secret `MU_UPDATE_SIGNING_KEY` (GitHub, fw356c/MuMain, Settings, Secrets and
   variables, Actions), the whole content of `mu-update-key.pem` with its `BEGIN`/`END` lines:
   `gh secret set MU_UPDATE_SIGNING_KEY -R fw356c/MuMain < mu-update-key.pem`.
3. Commit the **public** key as `src/updater/mu-update-pub.pem`.
4. Never commit `mu-update-key.pem`; keep a backup offline. A new key means every installed launcher and app has
   to be replaced by hand once (they only trust the key they were built with); a leaked key lets anyone who can
   answer in the update server's place push code to the players.

Publishing also needs, besides the key: a run on `season2-custom` with the `server` input set (the launcher and
the app derive the update host from it) and, for Android, the fixed APK release key (`MU_KEYSTORE_BASE64`,
`MU_KEYSTORE_PASSWORD`, `MU_KEY_ALIAS`, optionally `MU_KEY_PASSWORD`; docs/build/android/README.md).

## The manifest tool

CI runs it; it can also be run by hand (.NET 10 SDK):

```sh
dotnet run --project src/updater/manifest-tool/src -c Release -- build <clientDir> <outDir> --version 0.1.60 --key mu-update-key.pem
dotnet run --project src/updater/manifest-tool/src -c Release -- android app-release.apk <outDir> --version-code 60 --version-name 0.1.60 --min-version-code 58 --engine-hash <sha256> --key mu-update-key.pem
dotnet run --project src/updater/manifest-tool/src -c Release -- android-data out/build/android-arm64/apk/assets <outDir> --version 0.1.60 --engine 60 --min-engine 58 --downloaded Data,fonts --key mu-update-key.pem
dotnet run --project src/updater/manifest-tool/src -c Release -- verify <outDir>/manifest.json <outDir>/manifest.json.sig src/updater/mu-update-pub.pem
```

- `build` writes `manifest.json` (every shipped file with size and SHA-256), copies the files into `<outDir>/files/`
  and, with `--key`, signs it into `manifest.json.sig`. `--launch` names the game executable (default `Main.exe`).
- The files it never lists, so the launcher never touches them (the player's `config.ini`, logs, screenshots, build
  by-products), are data: `manifest-tool/src/exclusions.txt`.
- `android` copies the APK as `MuMain-<versionCode>.apk` next to `android.json`, signed into `android.json.sig`.
  `--min-version-code` writes `minVersionCode` (the oldest installed APK that doesn't need this one) and
  `--engine-hash` writes `engineHash` (what CI compares with the next build; docs/auto-update.md, "Android data").
- `android-data` writes the Android data channel from the staged assets: `manifest.json` (every file with size and
  SHA-256, plus `engine` and `minEngine`), `files/` and, with `--key`, `manifest.json.sig`. The same exclusions apply.
  `--downloaded` names the folders the APK leaves out: their files also go into `packs/` (zips of about 24 MB of files,
  named by their content), and `apk-baseline.json` lists what is left for the APK.
- Tests: `dotnet run --project src/updater/manifest-tool/tests`.
