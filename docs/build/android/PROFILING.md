# Measuring the Android client's frame time (simpleperf)

The Android client is profileable and keeps its function names (symbols), so Android's own profiler, `simpleperf`,
can show which functions take a frame's time on a real phone. This page is for a Windows PC with the phone on USB.

## Prompt for an AI assistant on the PC

Paste this into Claude Code (or another assistant that can run commands) on the Windows PC:

```text
I need to measure where the MuMain Android client spends its frame time on my phone (Xiaomi Mi 9T, Android 11),
with Android's simpleperf, and hand the reports to the developer. Please do it step by step on this Windows PC,
telling me in Portuguese what to do on the phone when needed:

1. Install Android's SDK Platform-Tools (adb) if `adb` isn't on PATH: `winget install Google.PlatformTools`,
   then open a new terminal (or find adb.exe under %LOCALAPPDATA%\Microsoft\WinGet\Packages) and check
   `adb version`.
2. Ask me to enable USB debugging on the phone (Settings > About phone > tap "MIUI version" 7 times; then
   Additional settings > Developer options > USB debugging, and also "Install via USB" on MIUI), plug it in,
   choose "File transfer" and accept the authorization prompt on the phone. Check that `adb devices` lists it
   as "device" (not "unauthorized").
3. Download the latest APK of the "Season 2 Android build" workflow of github.com/fw356c/MuMain (artifact
   MuMain-season2-android-arm64). With the GitHub CLI: `gh run list -R fw356c/MuMain -w season2-android.yml -L 1`
   then `gh run download <run id> -R fw356c/MuMain -n MuMain-season2-android-arm64 -D apk`. Without it, ask me to
   download the artifact from the run's page in the browser and to tell you where the zip is; unzip it.
4. Install it: `adb install -r apk\app-release.apk` (if it fails with a signature mismatch, uninstall the old app
   first with `adb uninstall org.mumain.client`, which also deletes its config.ini and logs).
5. Ask me to open the game, log in and stand in Lorencia with nothing happening, and to tell you when I'm there.
   Then record 15 seconds:
   `adb shell simpleperf record --app org.mumain.client -g --duration 15 -o /data/local/tmp/perf.data`
   (if it says the app isn't profileable or permission denied, tell me the exact message).
6. Make the reports and copy them to the PC:
   `adb shell simpleperf report -i /data/local/tmp/perf.data --sort dso,symbol > perf.txt`
   `adb shell simpleperf report -i /data/local/tmp/perf.data --sort comm,dso > perf-threads.txt`
   `adb shell simpleperf report -i /data/local/tmp/perf.data -g caller --percent-limit 2 > perf-callers.txt`
7. Also copy the game's log: `adb pull /sdcard/Android/data/org.mumain.client/files .\mumain-files`
   (it holds a folder with MuError.log).
8. Optionally repeat steps 5 and 6 in a map with many monsters and the MU Helper on, naming the files with a
   "-busy" suffix.
8b. Record where the game thread waits, not only where it works (in Lorencia again):
   `adb shell simpleperf record --app org.mumain.client -g --trace-offcpu -e cpu-clock --duration 15 -o /data/local/tmp/offcpu.data`
   `adb shell simpleperf report -i /data/local/tmp/offcpu.data --sort comm,symbol > perf-offcpu.txt`
   `adb shell simpleperf report -i /data/local/tmp/offcpu.data -g caller --percent-limit 2 > perf-offcpu-callers.txt`
   (if --trace-offcpu is refused, tell me the message).
9. Tell me where perf.txt, perf-threads.txt, perf-callers.txt, perf-offcpu*.txt and MuError.log are, so I can send them to the
   developer. Don't send them anywhere yourself.
```

## By hand

The same steps, as commands:

```bat
winget install Google.PlatformTools
adb devices
adb install -r app-release.apk
rem Open the game and stand in Lorencia, then:
adb shell simpleperf record --app org.mumain.client -g --duration 15 -o /data/local/tmp/perf.data
adb shell simpleperf report -i /data/local/tmp/perf.data --sort dso,symbol > perf.txt
adb shell simpleperf report -i /data/local/tmp/perf.data --sort comm,dso > perf-threads.txt
adb shell simpleperf report -i /data/local/tmp/perf.data -g caller --percent-limit 2 > perf-callers.txt
adb shell simpleperf record --app org.mumain.client -g --trace-offcpu -e cpu-clock --duration 15 -o /data/local/tmp/offcpu.data
adb shell simpleperf report -i /data/local/tmp/offcpu.data --sort comm,symbol > perf-offcpu.txt
adb shell simpleperf report -i /data/local/tmp/offcpu.data -g caller --percent-limit 2 > perf-offcpu-callers.txt
adb pull /sdcard/Android/data/org.mumain.client/files mumain-files
```

## What the reports show

- `perf.txt`: the share of the samples in each library and function, the hottest first: where the processor's time
  goes.
- `perf-threads.txt`: the same by thread, which tells the game's main thread from the network, audio and driver
  threads.
- `perf-callers.txt`: the call chains of the hottest functions, so that a hot helper is traced to the part of the
  game that calls it.
- `perf-offcpu*.txt`: the same with the time each thread spends waiting (sleeping, blocked on the GPU or the
  screen's queue), which the other reports don't count.
- A frame that waits for the GPU spends its time in the Vulkan driver (`vulkan.adreno.so`, `libgsl.so`); a frame
  that's busy in the game spends it in `libmain.so`.
