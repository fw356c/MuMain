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
- The game's content (`Data/`, `fonts/`, `shaders/`) is in the APK's assets, which SDL's title storage reads.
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
  PC over USB; the log also goes to logcat: `adb logcat -s MuMain SDL`.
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

The APK is `android/app/build/outputs/apk/release/app-release.apk`, signed with the SDK's debug key. The
`Season 2 Android build` workflow does the same on GitHub Actions and uploads the APK.

NDK 27 does not work: its libc++ fails on RmlUi's `std::make_shared` of a `Calculation::Node`.
