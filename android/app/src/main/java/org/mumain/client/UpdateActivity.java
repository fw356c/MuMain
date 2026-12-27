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
import java.util.Map;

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
 * data update brings its data files instead ({@link DataUpdate}, BuildConfig.DATA_UPDATE_URL), with "Atualizando
 * dados… X de Y" on the same screen, before the game starts and with no Android installer involved.
 */
public class UpdateActivity extends Activity {
    private static final String TAG = "MuMainUpdate";
    private static final String ACTION_INSTALL_STATUS = "org.mumain.client.INSTALL_STATUS";
    private static final int CONNECT_TIMEOUT_MILLISECONDS = 10000;
    private static final int READ_TIMEOUT_MILLISECONDS = 20000;
    private static final int MANIFEST_LONGEST_BYTES = 64 * 1024;
    /** The data manifest lists every data file (some 15 000, about 2 MB). */
    private static final int DATA_MANIFEST_LONGEST_BYTES = 64 * 1024 * 1024;
    private static final int UNKNOWN_STATUS = -1000;
    private static final int REQUEST_SYSTEM_INSTALL = 1;
    private static final String[] XIAOMI_VERSION_PROPERTIES = {"ro.miui.ui.version.name", "ro.mi.os.version.name"};

    private final Handler mMain = new Handler(Looper.getMainLooper());
    private PublicKey mKey;
    private UpdateCheck.Release mRelease;
    /** The channel's android.json, kept for the data update's retries. */
    private UpdateCheck.Release mChannelRelease;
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
        mSecondary.setText(R.string.update_exit);
        mSecondary.setOnClickListener(v -> close());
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
            checkData(release);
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

    /** Compares the data channel with this APK's assets and the overlay, and downloads what differs. */
    private void checkData(UpdateCheck.Release release) {
        mChannelRelease = release;
        if (BuildConfig.DATA_UPDATE_URL.isEmpty()) {
            startGame();
            return;
        }
        showStatus(R.string.update_data_checking);
        final DataOverlay overlay = new DataOverlay(getFilesDir());
        mOverlay = overlay;
        new Thread(() -> {
            try {
                DataUpdate.Manifest channel = fetchDataManifest();
                if (channel == null) {
                    post(() -> showDataError(getString(R.string.update_data_error_signature)));
                    return;
                }
                DataUpdate.Manifest baseline = readBaseline();
                if (baseline == null) {
                    Log.w(TAG, "No " + DataUpdate.BASELINE_ASSET + " in this APK: no data update, its own assets.");
                    overlay.clear();
                    post(this::startGame);
                    return;
                }
                onDataChecked(overlay, channel, baseline);
            } catch (IOException e) {
                Log.w(TAG, "Data check failed: " + e);
                post(() -> onDataFailed(getString(R.string.update_data_error_network)));
            }
        }, "MuMainDataCheck").start();
    }

    /** The data channel's manifest, or null when its signature doesn't match the update key. */
    private DataUpdate.Manifest fetchDataManifest() throws IOException {
        String channel = BuildConfig.DATA_UPDATE_URL;
        byte[] manifest = fetch(UpdateCheck.fileUrl(channel, DataUpdate.MANIFEST), DATA_MANIFEST_LONGEST_BYTES);
        byte[] signature = fetch(UpdateCheck.fileUrl(channel, DataUpdate.SIGNATURE), 4096);
        if (!UpdateCheck.verify(manifest, signature, mKey)) {
            Log.e(TAG, "The data manifest's signature doesn't match the update key.");
            return null;
        }
        return DataUpdate.parse(manifest, DataUpdate.MANIFEST);
    }

    /** The manifest of this APK's own assets (CI writes it), or null in a build without one. */
    private DataUpdate.Manifest readBaseline() throws IOException {
        byte[] bytes;
        try (InputStream in = getAssets().open(DataUpdate.BASELINE_ASSET)) {
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] buffer = new byte[64 * 1024];
            for (int read = in.read(buffer); read >= 0; read = in.read(buffer)) {
                out.write(buffer, 0, read);
            }
            bytes = out.toByteArray();
        } catch (FileNotFoundException e) {
            return null;
        }
        return DataUpdate.parse(bytes, DataUpdate.BASELINE_ASSET);
    }

    /** On the check's thread: what the channel's data means for this APK. */
    private void onDataChecked(DataOverlay overlay, DataUpdate.Manifest channel, DataUpdate.Manifest baseline)
            throws IOException {
        Log.i(TAG, "Data channel: " + channel.version + " (engine " + channel.engine + ", minEngine "
                + channel.minEngine + "), installed APK " + BuildConfig.VERSION_CODE);
        switch (DataUpdate.decide(channel, BuildConfig.VERSION_CODE)) {
            case NEEDS_APK:
                post(() -> onDataNeedsApk());
                return;
            case APK_IS_NEWER:
                overlay.clear();
                post(this::startGame);
                return;
            default:
                break;
        }
        Map<String, DataUpdate.FileEntry> index = overlay.loadIndex();
        DataUpdate.Plan plan = DataUpdate.plan(channel, baseline, index, overlay.present(index));
        Log.i(TAG, "Data update: " + plan.downloads.size() + " files (" + plan.downloadBytes + " bytes) to download, "
                + plan.deletes.size() + " to delete, " + plan.removed.size() + " of the APK's removed.");
        if (!DataUpdate.fits(plan.downloadBytes, getFilesDir().getUsableSpace())) {
            post(() -> showDataError(getString(R.string.update_data_error_space, megabytes(plan.downloadBytes))));
            return;
        }
        if (!plan.nothingToDownload()) {
            post(() -> showDataDownloading(0, plan.downloads.size(), 0, plan.downloadBytes));
        }
        try {
            overlay.apply(plan, BuildConfig.DATA_UPDATE_URL, channel.version,
                    (filesDone, fileCount, bytesDone, byteCount) ->
                            post(() -> showDataDownloading(filesDone, fileCount, bytesDone, byteCount)));
        } catch (IOException e) {
            Log.w(TAG, "Data update failed: " + e);
            if (!mClosed) {
                post(() -> showDataError(getString(R.string.update_data_error_network)));
            }
            return;
        }
        post(this::startGame);
    }

    /** The data needs a newer APK than this one: its update, when the APK channel has it. */
    private void onDataNeedsApk() {
        if (mChannelRelease != null && UpdateCheck.isNewer(mChannelRelease.versionCode, BuildConfig.VERSION_CODE)) {
            offerApk(mChannelRelease);
            return;
        }
        showDataError(getString(R.string.update_data_error_needs_app));
    }

    /** No data channel answer: a newer APK, when there is one, brings its data too; else "Tentar novamente". */
    private void onDataFailed(String message) {
        if (mChannelRelease != null && UpdateCheck.isNewer(mChannelRelease.versionCode, BuildConfig.VERSION_CODE)) {
            offerApk(mChannelRelease);
            return;
        }
        showDataError(message);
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
        mSecondary.setVisibility(View.VISIBLE);
    }

    private void showPrimary(int text, View.OnClickListener action) {
        mPrimary.setVisibility(View.VISIBLE);
        mPrimary.setText(text);
        mPrimary.setOnClickListener(action);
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
        mAlternative.setVisibility(View.VISIBLE);
        mAlternative.setText(R.string.update_system_installer);
        mAlternative.setOnClickListener(v -> installWithSystemInstaller(apk));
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
        showPanel(getString(R.string.update_title), getString(R.string.update_downloading));
        mProgress.setVisibility(View.VISIBLE);
        mProgress.setIndeterminate(false);
        mProgress.setMax(1000);
        mProgress.setProgress(size > 0 ? (int) (done * 1000 / size) : 0);
        mProgressText.setVisibility(View.VISIBLE);
        mProgressText.setText(getString(R.string.update_progress, megabytes(done), megabytes(size)));
    }

    private void showDataError(String message) {
        showPanel(getString(R.string.update_data_title), message);
        showPrimary(R.string.update_retry, v -> checkData(mChannelRelease));
    }

    private void showDataDownloading(int filesDone, int fileCount, long bytesDone, long byteCount) {
        showPanel(getString(R.string.update_data_title),
                getString(R.string.update_data_downloading, filesDone, fileCount));
        mProgress.setVisibility(View.VISIBLE);
        mProgress.setIndeterminate(false);
        mProgress.setMax(1000);
        mProgress.setProgress(byteCount > 0 ? (int) (bytesDone * 1000 / byteCount) : 0);
        mProgressText.setVisibility(View.VISIBLE);
        mProgressText.setText(getString(R.string.update_data_progress, megabytes(bytesDone), megabytes(byteCount)));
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
