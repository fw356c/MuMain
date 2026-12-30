# MuLauncher (PC launcher)

`MuLauncher.exe` sits in the client folder, next to `Main.exe`, and is what players start. It brings the client up
to date from the game VM's update channel (`http://<game host>:8082/pc/`) and only then lets the player in: the
update is mandatory. It also edits the game's own options and opens the server's site. Texts are in Portuguese; the
look follows the server's site (cold night, crimson for the main action, ice for progress, gold) and is drawn in
code.

The whole pipeline (CI, releases, the VM): [`docs/auto-update.md`](../../../docs/auto-update.md); the update key:
[`../README.md`](../README.md).

## What the player sees

- **Jogar**: unlocked only when every file matches the signed manifest; it starts the manifest's `launch`
  (`Main.exe`) with the client folder as working directory and closes the launcher. After a failure the button reads
  **Tentar de novo**.
- **Opções**: the game options (below).
- **Site**: opens `SiteUrl` in the browser; the button is only there when there is one.
- A status line, the file being checked or downloaded, what is left and the speed, and a footer with the installed
  version, the server's version and the launcher's own.

## How it updates

1. Downloads `manifest.json` and `manifest.json.sig` and checks the signature (ECDSA P-256, SHA-256) with the
   public key built into the launcher (`src/updater/mu-update-pub.pem`). A wrong signature stops everything.
2. If the manifest's `launcher` differs from the running file (size, then SHA-256), it downloads the new one to
   `MuLauncher.new.exe`, checks it, renames itself to `MuLauncher.old.exe`, puts the new one in place and restarts
   with the same arguments (plus `--after-self-update`; a launcher that still differs then stops instead of looping).
   The next start deletes the old copy.
3. Checks every file of the manifest: the size first, the SHA-256 only when the size matches. Hashes are cached in
   `.mu-update/hashes.json` with size and modification time, so a start without changes doesn't read the whole
   client again.
4. Downloads what is missing or different, 4 at a time, into `.mu-update/download/`, checks size and SHA-256 and only
   then moves each file over the old one. A file that arrives wrong is fetched again, up to 3 times. An interrupted
   update leaves every file either old or new, and the next start goes on from there.
5. Writes the version to `.mu-update/version.txt` and unlocks Jogar.

The launcher never touches a file the manifest doesn't list, and refuses even listed player files: `config.ini`,
`*.log`, `Screenshots/`, `Logs/` and its own `.mu-update/` folder. Problems are logged in `.mu-update/launcher.log`.

| Problem | What the player sees |
|---|---|
| Update server down, no internet | "Servidor de atualização fora do ar…", Tentar de novo, no Jogar |
| Wrong signature, broken manifest | "Atualização inválida…", no Jogar |
| File still wrong after 3 tries | Message, Tentar de novo, no Jogar |
| The game is open (a file can't be replaced) | "Feche o jogo e tente de novo" |
| No `UpdateUrl` anywhere | Message, no Jogar |
| No real public key built in (developer build) | Warning "Atualização não configurada…"; no update at all, Jogar opens the client as it is |

After the client's update, with Jogar already unlocked, the launcher downloads the missing sounds and music from
`sounds/` beside the PC channel (`Core/OptionalPackSession`, `src/updater/sounds/README.md`). A failure only goes to the
launcher's log. Starting the game closes the launcher; the files still missing come at its next start.

## One launcher at a time

Two launchers would write to the same `.mu-update/`. A second one started from the same client folder shows the first
one's window and ends (`Core/SingleInstance`, `RunningLauncher`). The launcher that a self-update starts waits for the
old one to close, and goes on in any case after 15 seconds.

## The site's pictures

The launcher shows the pictures of the server's site when the client folder has them in `launcher-skin/`; without
them it draws a plain header. After the client's update it downloads them from `launcher-skin/` beside the PC channel
([`../skin/README.md`](../skin/README.md)); a failure only goes to the log. They are licensed to the server's owner: never add them to this repository.

| File | Size |
|---|---|
| `header.jpg` | 1370 x 528: the art (431 px) and the ornamented bar under it |
| `logo.png` | about 960 x 520, transparent: the server's logo, shown instead of its written name |
| `icon.ico` | the icon of the window and the taskbar (the file's own icon stays the game's) |

The art is dark while the launcher looks for an update, lights up with the download and is fully lit when Jogar is
unlocked; the eyes of the logo's skull then light up. The scene (`Ui/Scene/`) stands still when animation effects are off in Windows or over a remote desktop.
The places of the art's own lights are in `HeroScene`, those of the skull's eyes in `SceneTitle`: another picture
needs them moved.

## launcher.ini

Next to the launcher, written by CI from the workflow's `server` input (MU_BUILTIN_SERVER) and the repository
variable `MU_SITE_URL`; it is part of the client and of the manifest, so a host change reaches every player.

```ini
[Launcher]
UpdateUrl=http://203.0.113.10:8082/pc/
SiteUrl=https://example.com/
```

A missing key (or file) falls back to the address compiled in with `-p:MuDefaultUpdateUrl=` and
`-p:MuDefaultSiteUrl=` (CI passes the same values). Only `http`/`https` addresses are accepted.

## Game options

Saved in the `config.ini` the game reads: `%APPDATA%\MuMain\<name>\config.ini`, where `<name>` is the `[Client] Name`
of `config.ini.template` when it is a plain folder name, else the client folder's name and a hash of its path
(`MuMainS2-4c4cd8a8`), as `src/source/Core/Platform/UserFolder.cpp` computes it from the game's working directory
(which is why the launcher starts the game in the client folder). `MU_USER_FOLDER` overrides it, as for the game.
When the file doesn't exist yet it starts, as in the game, from a `config.ini` next to the game or else from the
template.

| Group | Keys |
|---|---|
| Tela | `[Window]` Width/Height (the display's modes), Mode (Windowed, Borderless, Fullscreen); `[Render]` VSync, FpsCap (24, 30, 60, 120, 144, -1 = no limit); `[UI]` UIScalePercent (75–150) |
| Som | `[Audio]` SoundVolume, MusicVolume (0–10) |
| Gráficos | `[Render]` Look (Classic, Enhanced), Antialiasing (0, 2, 4, 8), Anisotropy (1–16), RenderScale (50–100), EnhancedLighting, DynamicLights, PostProcessing, Bloom, AmbientOcclusion, UseS6PlayerModels |
| Desempenho | `[Render]` DisableEffects, DisableParticles, DisableSkillEffectModels, DisableBodyShadows, DisableWingShadow, DisableBoids |
| Idioma | `[UI]` Locale (the in-game list), TranslateItemNames; `[LOGIN]` Language (Eng, Por, Spn: the game data's texts) |

Every other line, comment and key stays as it was (and the file's encoding). Login, saved password and server keys
are never shown or written. **Padrão** puts every option of the window back to the template's value (the client's
built-in default where the template has none); nothing is written until **Salvar**.

## Building

.NET 10 SDK. The project publishes one self-contained file (about 47 MB): players need no .NET installed. WinForms
can't be trimmed; a framework-dependent build would be a few MB but needs the .NET Desktop Runtime on every PC.

```sh
dotnet publish src/updater/launcher/MuLauncher.csproj -c Release -o out/launcher \
  -p:MuDefaultUpdateUrl=http://<host>:8082/pc/ -p:MuDefaultSiteUrl=<site>
dotnet test src/updater/launcher/Tests/MuLauncher.Tests.csproj
```

It builds on Linux and macOS too (`EnableWindowsTargeting`); it only runs on Windows. The logic lives in
`Core/` (no UI, `net10.0`) so its tests run anywhere. The version is set in `MuLauncher.csproj`, not per build: an
unchanged launcher publishes byte-identical, so players download a new launcher only when it changed. Raise
`<Version>` with each launcher change.
