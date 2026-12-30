# Android

The client builds for Android arm64-v8a (64-bit ARM phones and tablets with Vulkan, Android 7.0 / API 24 and up).
It is an early port: the game starts, connects and plays with the touch screen acting as the mouse. There are no
on-screen controls yet (skills, potions, chat), and the interface is the desktop one.

## How it is put together

- `cmake/targets/android.cmake` is the target file (see [../README.md](../README.md#targets)). The game builds as
  `libmain.so` and SDL as `libSDL3.so`, which SDL's `SDLActivity` loads. Crypto++ and libjpeg-turbo are built from
  source; saved logins and the shop's downloads are unavailable (no OpenSSL or libcurl).
- The network library (`ClientLibrary`) is compiled with .NET Native AOT for `linux-bionic-arm64`, linked by the
  NDK's clang, and named `libMUniqueClientLibrary.so` so that Android packs it beside the game.
- The game's content (`Data/`, `fonts/`, `shaders/`) is read from the APK's assets with SDL's title storage, over them
  what the app downloaded. CI's APK carries only the shaders and the defaults, about 20 MB: the app downloads `Data/` and
  `fonts/` ("Data without a new APK"). A local build carries everything `stage.sh` staged; one without `Data/` needs a
  data channel, or Gradle stops.
- Many phone GPUs (Mali among them) lack Vulkan's clip distances, so the vertex shaders' SPIR-V in the APK is the
  set compiled without them, `src/shaders/compiled/no_clip_distance/` (`MU_NO_CLIP_DISTANCE`); desktop builds keep
  the other. The clip they leave out only hid surfaces less than 1 unit in front of the camera, whose nearest
  perspective plane is 20 units away. A build that compiles the shaders (`MU_ENABLE_SHADER_COMPILATION=ON`) writes
  that set to `<build>/shaders-no-clip-distance/`, to copy over the checked-in one when a shader changes.
- The game asks the phone's GPU for depth clamping and anisotropic filtering, and when the device can't be created
  with them it tries again without one, then without both. Without depth clamping the game clips depth at the near
  and far planes instead (a wall closer than 20 units to the camera disappears instead of covering the view); without
  anisotropic filtering, textures seen at a slant are blurrier with Enhanced texture filtering. `MuError.log` lists
  each attempt that failed, with SDL's error, and which features the game went without.
- `android/` is the Gradle project: SDL's Java sources (from `src/ThirdParty/SDL/android-project`), the activity
  `org.mumain.client.MuMainActivity`, and what `android/stage.sh` staged from the CMake build.
- `config.ini` and the log are in the app's shared folder, `Android/data/org.mumain.client/files/`, reachable from a
  PC over USB; the log also goes to logcat: `adb logcat -s MuMain SDL`. A player sends it from the options window
  (Display, "Log do jogo"): Android's share list with one text file, the phone's model and the log's last 2 MB
  (`LogReport`, lent by `LogProvider`). The log says when the app went to the background and came back, when the
  connection was lost and when the character was back in the game.
- The app is profileable and keeps its symbols ([PROFILING.md](PROFILING.md)): with the game running,
  `adb shell simpleperf record --app org.mumain.client -g --duration 15 -o /data/local/tmp/perf.data` then
  `adb shell simpleperf report -i /data/local/tmp/perf.data --sort dso,symbol` shows where a frame's time goes.

## Building

You need the Android SDK (platform 35, build tools), the NDK 28 (28.2.13676358), Java 17, the .NET 10 SDK, CMake
and Ninja.

```bash
cmake -S . -B out/build/android-arm64 -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 -DCMAKE_BUILD_TYPE=Release \
  -DENABLE_EDITOR=OFF -DENABLE_CONTROL_SOCKET=OFF -DENABLE_IN_GAME_TESTS=OFF -DBUILD_TESTING=OFF \
  -DMU_BUILTIN_SERVER=host:port
cmake --build out/build/android-arm64
android/stage.sh out/build/android-arm64
cd android && ./gradlew assembleRelease     # ANDROID_HOME points at the SDK
```

The APK is `android/app/build/outputs/apk/release/app-release.apk`, signed with the SDK's debug key (or the key
`MU_KEYSTORE_FILE` and its passwords name, see Updates). The
`Season 2 Android build` workflow does the same on GitHub Actions and uploads the APK.

To test a branch on a phone that has the game: `./gradlew assembleRelease -PmuAppIdSuffix=.teste` builds the app under an
id of its own, so it installs beside the game (whose signing key is the CI's) and leaves its login and data alone:
`adb install -r app/build/outputs/apk/release/app-release.apk`. A local build carries the whole game and has no update check.

NDK 27 does not work: its libc++ fails on RmlUi's `std::make_shared` of a `Calculation::Node`.

## Brand

The app's icon and opening logo are licensed to the server's owner, so they are not in this public repository. The CI
fetches them from the game VM (`launcher-skin/android-marca.zip`, checked against the SHA-256 in `season2-android.yml`)
into `android/app/brand-res`, which git ignores; without them, or with other ones, the build fails. A release build uses
that folder in place of main's pictures of the same names. A build without the folder shows the icon's own emblem.

A new pack: upload it to the VM's `updates/launcher-skin/` and put its SHA-256 into the workflow. The pictures are part
of the APK, so every player installs the build that brings them.

## Updates

The app updates itself, and the update is mandatory: the game doesn't start on an outdated build. The channel is
the update server on the game's VM (`src/updater/README.md`): `http://<host>:8082/android/android.json`, its signature
`android.json.sig` and the APK it names.

- The launcher's entry is `org.mumain.client.UpdateActivity`, a plain Android activity: SDL and the game's libraries
  never load before the check. It shows the same opening picture with "Verificando atualizações…" while it fetches
  android.json and its signature, verifies the signature (ECDSA P-256 with SHA-256, `java.security`, against the
  public key built into the APK) and compares `versionCode` with the APK's own. The same or a lower version code:
  the data update (below), then `MuMainActivity` (the game), with no animation between them. When the game is already running and
  the player comes back through the icon, it comes back without a new check.
- A higher one whose native code this build lacks (below, "Data without a new APK"): a full screen "Atualização
  obrigatória" with both versions and the download's size, "Baixar e instalar" and "Sair". The APK downloads into the app's cache (`cache/mu-update/`) with a progress bar; an
  interrupted download goes on from where it stopped (HTTP Range). Its size and SHA-256 must be android.json's, or
  it is deleted.
- The install goes through Android's package installer in a session (`PackageInstaller`) first: the result comes
  back to the app (a cancelled install, a full storage, an APK signed with another key), so the screen says what went
  wrong instead of the installer closing without a word. Android asks the player to confirm; from Android 12 it may
  not, since the app updates itself (`UPDATE_PACKAGES_WITHOUT_USER_ACTION`), except on Xiaomi's MIUI and HyperOS
  (`ro.miui.ui.version.name`, `ro.mi.os.version.name`, or a Xiaomi, Redmi or POCO maker), where the session always
  asks. Android then closes the app and replaces it; the player opens the new build from the icon. An update keeps
  the app's data, so the remembered login and the settings stay; nothing in the update deletes anything but its own
  downloads.
- When the session fails, the app opens the same verified APK with Android's installer app (`ACTION_VIEW`,
  `application/vnd.android.package-archive`, a read-only `content://org.mumain.client.update/<apk>` address from
  `UpdateApkProvider`, which serves only APK names in `cache/mu-update/`; the app has no AndroidX, so no
  FileProvider). MIUI with "MIUI optimisation" on refuses sessions of ordinary apps with
  "INSTALL_FAILED_INTERNAL_ERROR: Permission Denied" (seen on a Mi 9T); there the screen says "A instalação direta
  não funcionou neste aparelho" and Android's (or MIUI's) installer opens by itself. Any failure goes on this way,
  also a session that can't be created, but a cancelled install, another signing key, an incompatible APK and a full
  storage, which the installer app would only repeat: those show their reason with "Tentar novamente" and
  "Instalar pelo instalador do Android". The installer app reports nothing back: when it closes and the app is still
  running, the update wasn't installed, and the screen says so with "Instalar pelo instalador do Android" and "Sair".
  The game still doesn't start until the new version is installed. The decisions (Xiaomi's system, the unattended
  session, which failures go on to the installer app) are in `InstallRoute`, with JVM tests.
- Installing needs "Install unknown apps" for MuSkadi (Android 8 and later, `REQUEST_INSTALL_PACKAGES`): without it
  the screen explains it and "Abrir configurações" opens that setting; back in the app, the update goes on.
- Without an answer (no network, the VM or its port 8082 down, a missing android.json, a bad signature) the game
  doesn't start: the screen says so and offers only "Tentar novamente" and "Sair". That is what mandatory means,
  so the update server must be up whenever the game's server is.
- Back closes the app, on every screen.

What the build puts in (`android/app/build.gradle`):

- `BuildConfig.UPDATE_URL`, `http://<host>:8082/android/`, the host from `MU_BUILTIN_SERVER` (host:port, from the
  environment as the workflow sets it, or `-PmuServer=host:port`); `-PmuUpdateUrl=<url>` names another channel.
  Plain HTTP is allowed to that host only, by a generated network security config
  (`build/generated/res/update/xml/network_security_config.xml`); every other host keeps Android's default. The
  game's own connections are native sockets, which the config doesn't touch.
- `BuildConfig.DATA_UPDATE_URL`, the data channel: the update URL with `android/` replaced by `android-data/`
  (`-PmuDataUpdateUrl=<url>` for another; empty, no data update, without an APK channel).
- `BuildConfig.UPDATE_PUBLIC_KEY`, the PEM of `src/updater/mu-update-pub.pem` (`-PmuUpdatePublicKey=<file>` for
  another).
- A build without a host, without a CI version number (`-PmuVersionCode`) or with the placeholder key has no update
  check: it logs "No update check in this build" (`adb logcat -s MuMainUpdate`) and starts the game, and Gradle
  warns "this APK has no update check". Local builds are that way so they don't replace themselves with CI's APK.

An update only installs when the new APK is signed with the installed one's key: CI signs with the fixed key of the
`MU_KEYSTORE_BASE64`, `MU_KEYSTORE_PASSWORD`, `MU_KEY_ALIAS` and `MU_KEY_PASSWORD` secrets. Until the owner sets them,
each APK has another debug key, Android refuses the update ("assinada com outra chave"), and the app must be
uninstalled once (losing the remembered login) and the new APK installed by hand. The same holds for the first
build with the updater over an older one signed with a debug key.

The checks (manifest fields, signature, version, SHA-256, addresses, how the update installs, which data files
download and which are deleted) have JVM tests:
`cd android && ./gradlew testReleaseUnitTest`.

### Sounds and music

After the data update the app asks `http://<host>:8082/sounds/` (`BuildConfig.SOUND_UPDATE_URL`) for the sound pack
(`src/updater/sounds/README.md`), in the data channel's format. The first time the player chooses "Sons e músicas", "Só
os sons" or "Agora não" (asked again at the next start); the choice is kept, and later packs download by themselves.
"Jogar agora" leaves the download for the next start, which goes on from there; the new files play only once all of them
are there. They live in `files/sound-overlay/`, apart from the data update's folder, which never touches them. No pack,
no space or a failed download never keeps the game from starting. JVM tests: `SoundPackTest`.

### Data without a new APK

Most changes are data: screens and styles (`Data/Interface`), texts (`Data/Local`), items, monsters, maps, textures,
sounds, fonts, shaders. The app downloads those itself, as the PC launcher does, and Android's installer isn't involved:
no "Instalar" tap. A new APK is needed only when the engine changes (the native libraries and the Java code).

- After the APK check (the APK is current, or the channel's newer one isn't required), the app asks the data channel,
  `http://<host>:8082/android-data/` (`BuildConfig.DATA_UPDATE_URL`, beside the APK channel): `manifest.json`, signed
  with the same key into `manifest.json.sig`, lists every data file with its size and SHA-256.
- The APK carries the same list of its own assets (`assets/data-manifest.json`, written by CI). A file the APK already
  has byte for byte is never downloaded; only the others are, into a staging folder (`files/data-overlay/staging/`),
  4 at a time, each resumed where it stopped and checked (size and SHA-256).
- The manifest also names packs (`packs/<name>.zip`, about 24 MB of files each), which hold every file of `Data/` and
  `fonts/`. The app takes a pack when it is smaller than the files it still needs from it, so the first download is
  about 480 MB in 33 requests and an update of a few files is those files. A missing or damaged pack is made up for by
  its files one by one.
- Only when every file of the new version is there does the app switch to it: the files move into `files/data-overlay/root/`, files no longer needed (or now
  the same as the APK's) are deleted, the APK's files that the channel no longer has are listed in
  `files/data-overlay/removed.txt`, and `index.json` names the new version and its files. The switch is written down
  first (`next-index.json`); one cut short (the app killed) is finished at the next start from the files on the phone,
  without the network. So the game always reads one complete version, never a mix.
- A download of 50 MB or more asks first, with its size (mobile data); one under way goes on without asking. The screen
  shows the bar, the megabytes and the percentage; the game opens by itself when it ends.
  The update is mandatory only while the data channel answers with a manifest signed by the update key:
  - A download that fails with the channel answering (a network drop) is retried 3 times by itself; then the screen
    offers "Tentar novamente" (the files already downloaded are kept), "Jogar com os dados atuais" and "Sair". Not
    enough free space (checked before the download) offers the same.
  - No data channel (404, no answer, a 5xx after 3 tries, a broken manifest, or one whose signature doesn't match,
    which is logged and never applied): the game starts with the current data, after a 2-second line "Servidor de
    atualização indisponível; usando os dados atuais.". A download left in the staging folder goes on at the next
    start that reaches the channel.
  - "The current data" is the last version the app switched to, or the APK's own data when there is none or its
    files are damaged (the app deletes the overlay then). An overlay of the first data update (APK 54), which moved
    files into place one by one, is deleted when its download was cut short.
- The game reads `files/data-overlay/root/` before the APK's assets, for every file and folder listing, and doesn't
  see the files of `removed.txt` (`Core/Content/ContentOverlay`, opened in `Winmain.cpp`). The PC and Linux builds
  don't use it.
- When an update is needed: the manifest's `minEngine` is the oldest APK version whose native code reads the data.
  An installed build below it needs the APK first (the "Atualização obrigatória" screen, with android.json's
  `minVersionCode`, the same number); when the APK channel has no newer APK yet, the game starts with the current
  data. CI sets both: the previous release's value when the native code's sources
  (everything but `src/bin/Data`, `src/bin/fonts`, docs, tests and the PC launcher) and the built-in server are
  unchanged, else the new build's own version code, so every player installs that APK once. For a native change
  the check can't see (none is known), run the workflow with "apk_update" checked.
- An APK without the data (`BuildConfig.DATA_IN_APK` false, CI's) opens the game only with the whole data of its own
  build or a later one (`index.json`'s `engine`). Until then "Jogar com os dados atuais" isn't offered, and the app tries
  again by itself: every 10 seconds without a connection, every 30 while the channel still has an older build's data. A
  file lost from the phone is downloaded again alone.
- An APK with the data that is newer than the channel's (a fresh install before the VM fetched its build) reads its own
  assets: the app deletes the overlay. A build without an update check deletes it too.
- Android's backup leaves the downloaded data out (`res/xml/backup_rules.xml`, `data_extraction_rules.xml`).
- `adb logcat -s MuMainUpdate` shows the data channel's version, `minEngine`, the active version and how many files
  it downloads, or why the channel counts as unavailable.
