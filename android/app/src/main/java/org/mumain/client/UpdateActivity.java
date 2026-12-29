package org.mumain.client;

import android.app.Activity;
import android.app.PendingIntent;
import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.content.pm.PackageInstaller;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.provider.Settings;
import android.util.Log;
import android.view.View;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.ProgressBar;
import android.widget.TextView;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.lang.reflect.Method;
import java.net.HttpURLConnection;
import java.net.URL;
import java.security.PublicKey;
import java.util.Locale;

/**
 * The app's first screen: the mandatory update, before SDL and the game start (docs/build/android/README.md,
 * "Updates"). It shows the opening picture while it asks the channel (BuildConfig.UPDATE_URL) for android.json and
 * its signature. The same or an older build there: the game starts ({@link MuMainActivity}). A newer one: the game
 * doesn't start until it is installed; the player downloads it here, the size and SHA-256 are checked, and Android's
 * package installer replaces the app, which keeps its data (login, settings): in a session, or, when the session fails
 * (Xiaomi's MIUI refuses them), through Android's installer app. Without an answer from the channel the
 * game doesn't start either, only "Tentar novamente". A build without a channel or with the placeholder key starts
 * the game at once.
 * <p>
 * A newer APK whose native code the installed build already has (android.json's minVersionCode) isn't installed: the
 * data update brings its data files instead ({@link DataUpdater}, BuildConfig.DATA_UPDATE_URL), with "Atualizando
 * dados… X de Y" on the same screen, before the game starts and with no Android installer involved. It is mandatory
 * only while the data channel answers with a signed manifest: without one the game starts with the current data.
 */
public class UpdateActivity extends Activity {
    private static final String TAG = "MuMainUpdate";
    private static final String ACTION_INSTALL_STATUS = "org.mumain.client.INSTALL_STATUS";
    private static final int CONNECT_TIMEOUT_MILLISECONDS = 10000;
    private static final int READ_TIMEOUT_MILLISECONDS = 20000;
    private static final int MANIFEST_LONGEST_BYTES = 64 * 1024;
    /** Between the data update's automatic tries. */
    private static final long DATA_RETRY_PAUSE_MILLISECONDS = 2000;
    /** How long the line about an unavailable data channel shows before the game starts. */
    private static final long DATA_NOTICE_MILLISECONDS = 2000;
    private static final int UNKNOWN_STATUS = -1000;
    private static final int REQUEST_SYSTEM_INSTALL = 1;
    /** The preference with the player's SoundPack.Choice. */
    private static final String SOUND_CHOICE = "sound-choice";
    /** Pauses before the data download is tried again by itself, when the game can't start without it. */
    private static final long DATA_RETRY_MILLISECONDS = 10000;
    private static final long DATA_NOT_PUBLISHED_RETRY_MILLISECONDS = 30000;
    private static final String[] XIAOMI_VERSION_PROPERTIES = {"ro.miui.ui.version.name", "ro.mi.os.version.name"};

    private final Handler mMain = new Handler(Looper.getMainLooper());
    private PublicKey mKey;
    private UpdateCheck.Release mRelease;
    /** The channel's android.json, kept for the data update's retries. */
    private UpdateCheck.Release mChannelRelease;
    /** The data download's next try by itself. */
    private final Runnable mDataRetry = this::retryData;
    private DataOverlay mOverlay;
    private File mDownloaded;
    private volatile boolean mClosed;
    /** Waiting for the player to allow installs from this app in Settings: checked again on return. */
    private boolean mWaitingForPermission;

    private View mPanel;
    private TextView mTitle;
    private TextView mMessage;
    private ProgressBar mProgress;
    private TextView mProgressText;
    private TextView mStatus;
    private Button mPrimary;
    private Button mAlternative;
    private Button mSecondary;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        // Back from the game to the icon, with the game still running: no new check, the game comes back.
        if (MuMainActivity.isRunning()) {
            startGame();
            return;
        }
        mKey = UpdateCheck.publicKeyFromPem(BuildConfig.UPDATE_PUBLIC_KEY);
        if (BuildConfig.UPDATE_URL.isEmpty() || mKey == null) {
            Log.w(TAG, "No update check in this build (" + (BuildConfig.UPDATE_URL.isEmpty() ? "no update channel"
                    : "placeholder or missing public key") + "): the game starts as it is.");
            // Data downloaded for another build must not hide this APK's own.
            new DataOverlay(getFilesDir()).clear();
            startGame();
            return;
        }
        setContentView(R.layout.update_activity);
        mPanel = findViewById(R.id.update_panel);
        mTitle = findViewById(R.id.update_title);
        mMessage = findViewById(R.id.update_message);
        mProgress = findViewById(R.id.update_progress);
        mProgressText = findViewById(R.id.update_progress_text);
        mStatus = findViewById(R.id.update_status);
        mPrimary = findViewById(R.id.update_primary);
        mAlternative = findViewById(R.id.update_alternative);
        mSecondary = findViewById(R.id.update_secondary);
        check();
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (mWaitingForPermission) {
            mWaitingForPermission = false;
            startUpdate();
        }
    }

    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        if (ACTION_INSTALL_STATUS.equals(intent.getAction())) {
            onInstallStatus(intent);
        }
    }

    @Override
    public void onBackPressed() {
        close();
    }

    @Override
    protected void onDestroy() {
        mClosed = true;
        mMain.removeCallbacks(mDataRetry);
        cancelDataUpdate();
        super.onDestroy();
    }

    private void close() {
        mClosed = true;
        cancelDataUpdate();
        finishAffinity();
    }

    private void cancelDataUpdate() {
        if (mOverlay != null) {
            mOverlay.cancel();
        }
    }

    private void startGame() {
        startActivity(new Intent(this, MuMainActivity.class));
        finish();
        // The game's activity opens on the same picture: no animation between them.
        overridePendingTransition(0, 0);
    }

    // The check -------------------------------------------------------------------------------------------------

    private void check() {
        showChecking();
        final String channel = BuildConfig.UPDATE_URL;
        new Thread(() -> {
            try {
                byte[] manifest = fetch(UpdateCheck.fileUrl(channel, UpdateCheck.MANIFEST), MANIFEST_LONGEST_BYTES);
                byte[] signature = fetch(UpdateCheck.fileUrl(channel, UpdateCheck.SIGNATURE), 4096);
                if (!UpdateCheck.verify(manifest, signature, mKey)) {
                    Log.e(TAG, "android.json's signature doesn't match the update key.");
                    post(() -> showError(getString(R.string.update_error_signature)));
                    return;
                }
                UpdateCheck.Release release = UpdateCheck.parse(manifest);
                Log.i(TAG, "Channel: " + release.versionName + " (" + release.versionCode + "), installed: "
                        + BuildConfig.VERSION_NAME + " (" + BuildConfig.VERSION_CODE + ")");
                post(() -> onChecked(release));
            } catch (IOException e) {
                Log.w(TAG, "Update check failed: " + e);
                post(() -> showError(getString(R.string.update_error_network)));
            }
        }, "MuMainUpdateCheck").start();
    }

    private void onChecked(UpdateCheck.Release release) {
        if (!UpdateCheck.isRequired(release, BuildConfig.VERSION_CODE)) {
            // This APK's native code is current: what an earlier APK update downloaded is no longer needed, and the
            // data update brings the rest.
            deleteDownloads(null);
            mChannelRelease = release;
            checkData(true);
            return;
        }
        offerApk(release);
    }

    private void offerApk(UpdateCheck.Release release) {
        mRelease = release;
        deleteDownloads(release.apk);
        showUpdate();
    }

    // The data update ------------------------------------------------------------------------------------------

    /**
     * Compares the data channel with this APK's assets and the overlay, and downloads what differs (DataUpdater). A
     * data channel without a signed manifest doesn't keep the game from starting: it starts with the current data, once
     * there is any. `mayAsk`: a big download waits for the player's tap.
     */
    private void checkData(boolean mayAsk) {
        mMain.removeCallbacks(mDataRetry);
        if (BuildConfig.DATA_UPDATE_URL.isEmpty()) {
            startGame();
            return;
        }
        showStatus(R.string.update_data_checking);
        final DataOverlay overlay = new DataOverlay(getFilesDir());
        mOverlay = overlay;
        new Thread(() -> {
            DataUpdater updater = new DataUpdater(overlay, BuildConfig.DATA_UPDATE_URL, mKey, readBaseline(),
                    BuildConfig.DATA_IN_APK, BuildConfig.VERSION_CODE, () -> getFilesDir().getUsableSpace(),
                    DATA_RETRY_PAUSE_MILLISECONDS);
            DataUpdater.Result result = updater.run(mayAsk, (filesDone, fileCount, bytesDone, byteCount) ->
                    post(() -> showDataDownloading(bytesDone, byteCount)));
            post(() -> onDataUpdated(result));
        }, "MuMainDataCheck").start();
    }

    private void retryData() {
        if (!mClosed && !isFinishing()) {
            checkData(false);
        }
    }

    /** The manifest of this APK's own assets (CI writes it), or null in a build without one or with a broken one. */
    private DataUpdate.Manifest readBaseline() {
        try (InputStream in = getAssets().open(DataUpdate.BASELINE_ASSET)) {
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] buffer = new byte[64 * 1024];
            for (int read = in.read(buffer); read >= 0; read = in.read(buffer)) {
                out.write(buffer, 0, read);
            }
            return DataUpdate.parse(out.toByteArray(), DataUpdate.BASELINE_ASSET);
        } catch (FileNotFoundException e) {
            return null;
        } catch (IOException e) {
            Log.e(TAG, DataUpdate.BASELINE_ASSET + " can't be read: " + e);
            return null;
        }
    }

    private void onDataUpdated(DataUpdater.Result result) {
        if (mClosed) {
            return;
        }
        if (result.outcome == DataUpdater.Outcome.ASK_FIRST) {
            showDataQuestion(result);
            return;
        }
        if (!result.playable) {
            onDataMissing(result);
            return;
        }
        switch (result.outcome) {
            case UP_TO_DATE:
            case APK_DATA:
                checkSounds();
                return;
            case UNAVAILABLE:
            case NOT_PUBLISHED_YET:
                startGameWithNotice();
                return;
            case NEEDS_APK:
                onDataNeedsApk();
                return;
            case NO_SPACE:
                showDataError(getString(R.string.update_data_error_space, megabytes(result.downloadBytes)));
                return;
            default:
                showDataError(getString(R.string.update_data_error_network));
        }
    }

    /**
     * This APK has no data of its own and the phone not all of it yet: the game can't start. What only takes time (the
     * connection, a build whose data the server doesn't have yet) is tried again by itself, too.
     */
    private void onDataMissing(DataUpdater.Result result) {
        switch (result.outcome) {
            case NEEDS_APK:
                if (UpdateCheck.isNewer(mChannelRelease.versionCode, BuildConfig.VERSION_CODE)) {
                    offerApk(mChannelRelease);
                    return;
                }
                showDataMissing(getString(R.string.data_not_published), DATA_NOT_PUBLISHED_RETRY_MILLISECONDS);
                return;
            case NOT_PUBLISHED_YET:
                showDataMissing(getString(R.string.data_not_published), DATA_NOT_PUBLISHED_RETRY_MILLISECONDS);
                return;
            case NO_SPACE:
                showDataMissing(getString(R.string.data_no_space, megabytes(result.downloadBytes)), 0);
                return;
            default:
                showDataMissing(getString(R.string.data_no_connection), DATA_RETRY_MILLISECONDS);
        }
    }

    /**
     * The data needs a newer APK than this one: its mandatory update, when the APK channel has it; else the channels
     * disagree, and the game starts with the current data, which this APK reads.
     */
    private void onDataNeedsApk() {
        if (mChannelRelease != null && UpdateCheck.isNewer(mChannelRelease.versionCode, BuildConfig.VERSION_CODE)) {
            offerApk(mChannelRelease);
            return;
        }
        Log.w(TAG, "The data channel needs a newer APK than the APK channel has: the current data.");
        startGameWithNotice();
    }

    /** "Servidor de atualização indisponível; usando os dados atuais." for a moment, then the game. */
    private void startGameWithNotice() {
        showStatus(R.string.update_data_unavailable);
        mMain.postDelayed(() -> {
            if (!mClosed && !isFinishing()) {
                startGame();
            }
        }, DATA_NOTICE_MILLISECONDS);
    }

    // The sounds ------------------------------------------------------------------------------------------------

    /** Compares the sound pack (SoundPack) with the phone's; whatever fails here, the game starts, at worst mute. */
    private void checkSounds() {
        if (BuildConfig.SOUND_UPDATE_URL.isEmpty()) {
            startGame();
            return;
        }
        showChecking();
        final DataOverlay overlay = new DataOverlay(getFilesDir(), SoundPack.OVERLAY_FOLDER);
        mOverlay = overlay;
        final DataUpdater updater = new DataUpdater(overlay, BuildConfig.SOUND_UPDATE_URL, mKey,
                SoundPack.noBaseline(), true, SoundPack.NO_ENGINE, () -> getFilesDir().getUsableSpace(),
                DATA_RETRY_PAUSE_MILLISECONDS);
        new Thread(() -> {
            overlay.recover(true);
            try {
                DataUpdate.Manifest pack = updater.fetchManifest();
                DataUpdate.Manifest effects = SoundPack.select(pack, SoundPack.Choice.EFFECTS);
                post(() -> onSoundPack(updater, pack, effects));
            } catch (IOException e) {
                Log.w(TAG, "No sound pack (" + e.getMessage() + "): the sounds the phone has.");
                post(this::startGame);
            }
        }, "MuMainSoundCheck").start();
    }

    private void onSoundPack(DataUpdater updater, DataUpdate.Manifest pack, DataUpdate.Manifest effects) {
        switch (SoundPack.Choice.fromName(getPreferences(MODE_PRIVATE).getString(SOUND_CHOICE, ""))) {
            case EFFECTS:
                downloadSounds(updater, effects);
                return;
            case EFFECTS_AND_MUSIC:
                downloadSounds(updater, pack);
                return;
            default:
                showSoundChoice(updater, pack, effects);
        }
    }

    private void showSoundChoice(DataUpdater updater, DataUpdate.Manifest pack, DataUpdate.Manifest effects) {
        showPanel(getString(R.string.sounds_title), getString(R.string.sounds_message));
        showPrimary(getString(R.string.sounds_all, megabytes(SoundPack.bytes(pack))),
                v -> chooseSounds(SoundPack.Choice.EFFECTS_AND_MUSIC, updater, pack));
        showAlternative(getString(R.string.sounds_effects, megabytes(SoundPack.bytes(effects))),
                v -> chooseSounds(SoundPack.Choice.EFFECTS, updater, effects));
        showSecondary(R.string.sounds_later, v -> startGame());
    }

    private void chooseSounds(SoundPack.Choice choice, DataUpdater updater, DataUpdate.Manifest chosen) {
        keepSoundChoice(choice);
        downloadSounds(updater, chosen);
    }

    private void keepSoundChoice(SoundPack.Choice choice) {
        getPreferences(MODE_PRIVATE).edit().putString(SOUND_CHOICE, choice.name()).apply();
    }

    private void downloadSounds(DataUpdater updater, DataUpdate.Manifest chosen) {
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        new Thread(() -> {
            DataUpdater.Result result = updater.apply(chosen, false, (filesDone, fileCount, bytesDone, byteCount) ->
                    post(() -> showSoundsDownloading(filesDone, fileCount, bytesDone, byteCount)));
            post(() -> onSoundsUpdated(result));
        }, "MuMainSoundDownload").start();
    }

    private void onSoundsUpdated(DataUpdater.Result result) {
        if (result.outcome != DataUpdater.Outcome.NO_SPACE) {
            startGame();
            return;
        }
        // Asked again at the next start: the player may free space, or leave the music out.
        keepSoundChoice(SoundPack.Choice.ASK);
        showPanel(getString(R.string.sounds_title),
                getString(R.string.sounds_error_space, megabytes(result.downloadBytes)));
        showPrimary(R.string.sounds_play_now, v -> startGame());
    }

    private void showSoundsDownloading(int filesDone, int fileCount, long bytesDone, long byteCount) {
        showProgress(getString(R.string.sounds_title),
                getString(R.string.sounds_downloading, filesDone, fileCount),
                bytesDone, byteCount, R.string.update_data_progress);
        // What is downloaded stays in staging/, and the next start goes on from there.
        showSecondary(R.string.sounds_play_now, v -> {
            cancelDataUpdate();
            startGame();
        });
    }

    // The download ----------------------------------------------------------------------------------------------

    private void startUpdate() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O && !getPackageManager().canRequestPackageInstalls()) {
            showPermission();
            return;
        }
        final UpdateCheck.Release release = mRelease;
        final File target = new File(downloadFolder(), release.apk);
        showDownloading(0, release.size);
        new Thread(() -> {
            try {
                download(UpdateCheck.fileUrl(BuildConfig.UPDATE_URL, release.apk), target, release.size);
                String sha256;
                try (InputStream in = new FileInputStream(target)) {
                    sha256 = UpdateCheck.sha256Hex(in);
                }
                if (!UpdateCheck.matches(release, target.length(), sha256)) {
                    Log.e(TAG, release.apk + ": size " + target.length() + ", sha256 " + sha256 + " instead of "
                            + release.size + ", " + release.sha256);
                    target.delete();
                    post(() -> showUpdateError(getString(R.string.update_error_corrupt)));
                    return;
                }
                mDownloaded = target;
                post(() -> install(target));
            } catch (IOException e) {
                Log.w(TAG, "Download failed: " + e);
                if (!mClosed) {
                    post(() -> showUpdateError(getString(R.string.update_error_download)));
                }
            }
        }, "MuMainUpdateDownload").start();
    }

    private File downloadFolder() {
        return UpdateApkProvider.downloadFolder(getCacheDir());
    }

    /** Deletes the downloaded APKs but the one named (null: all of them). */
    private void deleteDownloads(String keep) {
        File[] files = downloadFolder().listFiles();
        if (files == null) {
            return;
        }
        for (File file : files) {
            if (!file.getName().equals(keep)) {
                file.delete();
            }
        }
    }

    private static HttpURLConnection open(String url) throws IOException {
        HttpURLConnection connection = (HttpURLConnection) new URL(url).openConnection();
        connection.setConnectTimeout(CONNECT_TIMEOUT_MILLISECONDS);
        connection.setReadTimeout(READ_TIMEOUT_MILLISECONDS);
        connection.setUseCaches(false);
        connection.setRequestProperty("Cache-Control", "no-cache");
        return connection;
    }

    private static byte[] fetch(String url, int longest) throws IOException {
        HttpURLConnection connection = open(url);
        try {
            if (connection.getResponseCode() != HttpURLConnection.HTTP_OK) {
                throw new IOException(url + ": HTTP " + connection.getResponseCode());
            }
            ByteArrayOutputStream bytes = new ByteArrayOutputStream();
            try (InputStream in = connection.getInputStream()) {
                byte[] buffer = new byte[8192];
                for (int read = in.read(buffer); read >= 0; read = in.read(buffer)) {
                    bytes.write(buffer, 0, read);
                    if (bytes.size() > longest) {
                        throw new IOException(url + ": longer than " + longest + " bytes");
                    }
                }
            }
            return bytes.toByteArray();
        } finally {
            connection.disconnect();
        }
    }

    /** Downloads to the file, going on from where an interrupted download stopped when the server allows it. */
    private void download(String url, File target, long size) throws IOException {
        long have = target.isFile() ? target.length() : 0;
        if (have > size) {
            target.delete();
            have = 0;
        }
        if (have == size) {
            return;
        }
        HttpURLConnection connection = open(url);
        try {
            if (have > 0) {
                connection.setRequestProperty("Range", "bytes=" + have + "-");
            }
            int code = connection.getResponseCode();
            boolean append = have > 0 && code == HttpURLConnection.HTTP_PARTIAL;
            if (code != HttpURLConnection.HTTP_OK && !append) {
                throw new IOException(url + ": HTTP " + code);
            }
            long done = append ? have : 0;
            long lastShown = 0;
            try (InputStream in = connection.getInputStream();
                 OutputStream out = new FileOutputStream(target, append)) {
                byte[] buffer = new byte[64 * 1024];
                for (int read = in.read(buffer); read >= 0; read = in.read(buffer)) {
                    if (mClosed) {
                        throw new IOException("closed");
                    }
                    out.write(buffer, 0, read);
                    done += read;
                    if (done > size) {
                        throw new IOException(url + ": longer than android.json says");
                    }
                    long now = System.currentTimeMillis();
                    if (now - lastShown > 200) {
                        lastShown = now;
                        final long shown = done;
                        post(() -> showDownloading(shown, size));
                    }
                }
            }
        } finally {
            connection.disconnect();
        }
    }

    // The install -----------------------------------------------------------------------------------------------

    /**
     * Gives the APK to Android's package installer in a session: Android checks that it is signed with the installed
     * app's key, asks the player to confirm (Android 12 and later may skip that, as the app updates itself, but not on
     * Xiaomi's system) and replaces the app, closing it. The result comes back to onNewIntent, also when it failed, so
     * the player sees why (a different signing key above all). A session that can't even start goes on to Android's
     * installer app (installWithSystemInstaller).
     */
    private void install(File apk) {
        showInstalling();
        // Copying the APK into the session takes a while for a big APK: off the UI thread.
        new Thread(() -> {
            PackageInstaller installer = getPackageManager().getPackageInstaller();
            int sessionId = -1;
            try {
                sessionId = installer.createSession(sessionParams(apk));
                commitSession(installer, sessionId, apk);
            } catch (IOException | RuntimeException e) {
                Log.e(TAG, "Install session failed: " + e);
                abandon(installer, sessionId);
                post(() -> installWithSystemInstaller(apk));
            }
        }, "MuMainUpdateInstall").start();
    }

    private PackageInstaller.SessionParams sessionParams(File apk) {
        PackageInstaller.SessionParams params =
                new PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL);
        params.setAppPackageName(getPackageName());
        params.setSize(apk.length());
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            params.setInstallReason(PackageManager.INSTALL_REASON_USER);
        }
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S
                && InstallRoute.asksNoUserAction(Build.VERSION.SDK_INT, isXiaomiSystem())) {
            params.setRequireUserAction(PackageInstaller.SessionParams.USER_ACTION_NOT_REQUIRED);
        }
        return params;
    }

    private void commitSession(PackageInstaller installer, int sessionId, File apk) throws IOException {
        try (PackageInstaller.Session session = installer.openSession(sessionId)) {
            try (OutputStream out = session.openWrite("MuMain.apk", 0, apk.length());
                 InputStream in = new FileInputStream(apk)) {
                byte[] buffer = new byte[64 * 1024];
                for (int read = in.read(buffer); read >= 0; read = in.read(buffer)) {
                    out.write(buffer, 0, read);
                }
                session.fsync(out);
            }
            // Explicit, so it may be mutable: the installer adds the status to it.
            Intent status = new Intent(this, UpdateActivity.class).setAction(ACTION_INSTALL_STATUS);
            int flags = PendingIntent.FLAG_UPDATE_CURRENT
                    | (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S ? PendingIntent.FLAG_MUTABLE : 0);
            PendingIntent pending = PendingIntent.getActivity(this, sessionId, status, flags);
            session.commit(pending.getIntentSender());
        }
    }

    private static void abandon(PackageInstaller installer, int sessionId) {
        if (sessionId < 0) {
            return;
        }
        try {
            installer.abandonSession(sessionId);
        } catch (RuntimeException ignored) {
            // Already gone.
        }
    }

    @SuppressWarnings("deprecation")
    private void onInstallStatus(Intent intent) {
        int status = intent.getIntExtra(PackageInstaller.EXTRA_STATUS, UNKNOWN_STATUS);
        String message = intent.getStringExtra(PackageInstaller.EXTRA_STATUS_MESSAGE);
        Log.i(TAG, "Install status " + status + ": " + message);
        if (status == PackageInstaller.STATUS_PENDING_USER_ACTION) {
            Intent confirm = intent.getParcelableExtra(Intent.EXTRA_INTENT);
            if (confirm == null) {
                installWithSystemInstaller(mDownloaded);
                return;
            }
            try {
                startActivity(confirm);
            } catch (ActivityNotFoundException | SecurityException e) {
                Log.e(TAG, "The session's confirmation doesn't open: " + e);
                installWithSystemInstaller(mDownloaded);
            }
            return;
        }
        if (status == PackageInstaller.STATUS_SUCCESS) {
            // Android usually closes the app before this arrives; the new build opens from the icon.
            showPanel(getString(R.string.update_title), getString(R.string.update_done));
            return;
        }
        if (InstallRoute.fallsBackAutomatically(status)) {
            installWithSystemInstaller(mDownloaded);
            return;
        }
        showUpdateError(sessionFailureText(status, message));
    }

    private String sessionFailureText(int status, String message) {
        switch (status) {
            case PackageInstaller.STATUS_FAILURE_ABORTED:
                return getString(R.string.update_error_cancelled);
            case PackageInstaller.STATUS_FAILURE_CONFLICT:
            case PackageInstaller.STATUS_FAILURE_INCOMPATIBLE:
                return getString(R.string.update_error_signing_key);
            case PackageInstaller.STATUS_FAILURE_STORAGE:
                return getString(R.string.update_error_storage);
            default:
                return getString(R.string.update_error_install, message != null ? message : String.valueOf(status));
        }
    }

    /**
     * Opens the verified APK with Android's installer app (the classic install of a downloaded APK), for phones whose
     * system refuses the session. Android replaces and closes the app when it is installed; the installer app reports
     * nothing back, so when it closes and the app is still here, onActivityResult shows the update again.
     */
    private void installWithSystemInstaller(File apk) {
        if (apk == null || !apk.isFile()) {
            showUpdateError(getString(R.string.update_error_download));
            return;
        }
        Log.i(TAG, "Installing " + apk.getName() + " with Android's installer app.");
        showPanel(getString(R.string.update_title), getString(R.string.update_opening_system_installer));
        Intent view = new Intent(Intent.ACTION_VIEW)
                .setDataAndType(UpdateApkProvider.uriFor(getPackageName(), apk), UpdateApkProvider.APK_MIME_TYPE)
                .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        try {
            startActivityForResult(view, REQUEST_SYSTEM_INSTALL);
        } catch (ActivityNotFoundException | SecurityException e) {
            Log.e(TAG, "Android's installer app doesn't open: " + e);
            showUpdateError(getString(R.string.update_error_no_installer, e.getClass().getSimpleName()));
        }
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode != REQUEST_SYSTEM_INSTALL) {
            return;
        }
        // Still running: the installer app was closed without replacing the app. The update stays mandatory.
        Log.i(TAG, "Android's installer app closed (result " + resultCode + "), the update isn't installed.");
        showSystemInstallerClosed();
    }

    /** Whether the phone runs Xiaomi's MIUI or HyperOS, whose installer policy refuses unattended updates. */
    private static boolean isXiaomiSystem() {
        return InstallRoute.isXiaomiSystem(Build.MANUFACTURER, Build.BRAND,
                systemProperty(XIAOMI_VERSION_PROPERTIES[0]), systemProperty(XIAOMI_VERSION_PROPERTIES[1]));
    }

    /** A system property (android.os.SystemProperties, not public); empty when it can't be read. */
    private static String systemProperty(String name) {
        try {
            Method get = Class.forName("android.os.SystemProperties").getMethod("get", String.class);
            Object value = get.invoke(null, name);
            return value != null ? value.toString() : "";
        } catch (ReflectiveOperationException | RuntimeException e) {
            return "";
        }
    }

    // The screens -----------------------------------------------------------------------------------------------

    private void post(Runnable action) {
        mMain.post(() -> {
            if (!mClosed && !isFinishing()) {
                action.run();
            }
        });
    }

    /** The opening picture, with a line at the bottom. */
    private void showChecking() {
        showStatus(R.string.update_checking);
    }

    private void showStatus(int text) {
        mPanel.setVisibility(View.GONE);
        mStatus.setVisibility(View.VISIBLE);
        mStatus.setText(text);
    }

    private void showPanel(String title, String message) {
        mStatus.setVisibility(View.GONE);
        mPanel.setVisibility(View.VISIBLE);
        mTitle.setText(title);
        mMessage.setText(message);
        mProgress.setVisibility(View.GONE);
        mProgressText.setVisibility(View.GONE);
        mPrimary.setVisibility(View.GONE);
        mAlternative.setVisibility(View.GONE);
        showSecondary(R.string.update_exit, v -> close());
    }

    private void showPrimary(int text, View.OnClickListener action) {
        showPrimary(getString(text), action);
    }

    private void showPrimary(String text, View.OnClickListener action) {
        mPrimary.setVisibility(View.VISIBLE);
        mPrimary.setText(text);
        mPrimary.setOnClickListener(action);
    }

    private void showAlternative(String text, View.OnClickListener action) {
        mAlternative.setVisibility(View.VISIBLE);
        mAlternative.setText(text);
        mAlternative.setOnClickListener(action);
    }

    private void showSecondary(int text, View.OnClickListener action) {
        mSecondary.setVisibility(View.VISIBLE);
        mSecondary.setText(text);
        mSecondary.setOnClickListener(action);
    }

    private void showError(String message) {
        showPanel(getString(R.string.update_error_title), message);
        showPrimary(R.string.update_retry, v -> check());
    }

    private void showUpdate() {
        showPanel(getString(R.string.update_title), getString(R.string.update_message, BuildConfig.VERSION_NAME,
                mRelease.versionName, megabytes(mRelease.size)));
        showPrimary(R.string.update_download, v -> startUpdate());
    }

    private void showAlternative(File apk) {
        showAlternative(getString(R.string.update_system_installer), v -> installWithSystemInstaller(apk));
    }

    /** A failed install: "Tentar novamente" and, with the APK downloaded, "Instalar pelo instalador do Android". */
    private void showUpdateError(String message) {
        showPanel(getString(R.string.update_title), message);
        if (mDownloaded != null && mDownloaded.isFile()) {
            final File apk = mDownloaded;
            showPrimary(R.string.update_retry, v -> install(apk));
            showAlternative(apk);
        } else {
            showPrimary(R.string.update_retry, v -> startUpdate());
        }
    }

    /** The installer app closed without installing: open it again, the session failed on this phone. */
    private void showSystemInstallerClosed() {
        if (mDownloaded == null || !mDownloaded.isFile()) {
            showUpdateError(getString(R.string.update_error_download));
            return;
        }
        final File apk = mDownloaded;
        showPanel(getString(R.string.update_title), getString(R.string.update_system_installer_closed));
        showPrimary(R.string.update_system_installer, v -> installWithSystemInstaller(apk));
    }

    private void showPermission() {
        showPanel(getString(R.string.update_title), getString(R.string.update_permission));
        showPrimary(R.string.update_open_settings, v -> {
            mWaitingForPermission = true;
            startActivity(new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,
                    Uri.parse("package:" + getPackageName())));
        });
    }

    private void showDownloading(long done, long size) {
        showProgress(getString(R.string.update_title), getString(R.string.update_downloading), done, size,
                R.string.update_progress);
    }

    /** `progressText` takes the megabytes done and in all. */
    private void showProgress(String title, String message, long done, long size, int progressText) {
        showPanel(title, message);
        mProgress.setVisibility(View.VISIBLE);
        mProgress.setIndeterminate(false);
        mProgress.setMax(1000);
        mProgress.setProgress(size > 0 ? (int) (done * 1000 / size) : 0);
        mProgressText.setVisibility(View.VISIBLE);
        mProgressText.setText(getString(progressText, megabytes(done), megabytes(size)));
    }

    /**
     * The data download failed with the channel answering: "Tentar novamente" (the files already downloaded are kept)
     * or "Jogar com os dados atuais", the active state, which is always complete (at least the APK's own data).
     */
    private void showDataError(String message) {
        showPanel(getString(R.string.update_data_title), message);
        showPrimary(R.string.update_retry, v -> checkData(false));
        showAlternative(getString(R.string.update_data_play_current), v -> startGame());
    }

    /** The first download of the data (or a big update): its size, and the start is the player's. */
    private void showDataQuestion(DataUpdater.Result result) {
        showPanel(getString(R.string.update_data_title), getString(
                result.playable ? R.string.data_question_update : R.string.data_question_first,
                megabytes(result.downloadBytes)));
        showPrimary(R.string.data_download, v -> checkData(false));
    }

    /** Nothing to play with yet; `retryMilliseconds` 0 leaves the next try to the player. */
    private void showDataMissing(String message, long retryMilliseconds) {
        showPanel(getString(R.string.update_data_title), message);
        showPrimary(R.string.update_retry, v -> checkData(false));
        mMain.removeCallbacks(mDataRetry);
        if (retryMilliseconds > 0) {
            mMain.postDelayed(mDataRetry, retryMilliseconds);
        }
    }

    private void showDataDownloading(long bytesDone, long byteCount) {
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        int percent = byteCount > 0 ? (int) (bytesDone * 100 / byteCount) : 0;
        showProgress(getString(R.string.update_data_title), getString(R.string.update_data_downloading, percent),
                bytesDone, byteCount, R.string.update_data_progress);
    }

    private void showInstalling() {
        showPanel(getString(R.string.update_title), getString(R.string.update_installing));
        mProgress.setVisibility(View.VISIBLE);
        mProgress.setIndeterminate(true);
    }

    private static String megabytes(long bytes) {
        return String.format(Locale.ROOT, "%.1f", bytes / (1024.0 * 1024.0));
    }
}
