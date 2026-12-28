package org.mumain.client;

import android.util.Log;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.security.PublicKey;
import java.util.Map;

/**
 * One run of the data update against the channel, off the UI thread; UpdateActivity shows its outcome. The policy: the
 * update is mandatory only while the channel answers with a manifest signed by the update key. Without one the game
 * starts with the active state (the last complete overlay, or the APK's own data), so a missing or broken data channel
 * never keeps the game from starting.
 */
final class DataUpdater {
    private static final String TAG = "MuMainUpdate";
    /** Tries for the manifest before the channel counts as unavailable (a 4xx isn't tried again). */
    private static final int MANIFEST_ATTEMPTS = 3;
    /** Automatic tries of the download after the first one, before the player chooses. */
    private static final int DOWNLOAD_RETRIES = 3;
    /** The data manifest lists every data file (some 15 000, about 2 MB). */
    private static final int MANIFEST_LONGEST_BYTES = 64 * 1024 * 1024;
    private static final int SIGNATURE_LONGEST_BYTES = 4096;
    private static final int BUFFER_BYTES = 8192;

    /** How a run ended. */
    enum Outcome {
        /** The active state is the channel's version: downloaded and switched to, or nothing was missing. */
        UP_TO_DATE,
        /** No signed manifest from the channel (no answer, an HTTP error, broken or unsigned): the active state. */
        UNAVAILABLE,
        /** The overlay was cleared, the game reads the APK's own data: the APK is newer, or carries no baseline. */
        APK_DATA,
        /** The channel's data needs a newer APK (minEngine); the active state is untouched. */
        NEEDS_APK,
        /** Not enough free space for the download; the active state is untouched. */
        NO_SPACE,
        /** The channel answered but the download failed after the automatic retries; the active state is untouched. */
        DOWNLOAD_FAILED,
    }

    /** The outcome, with the download's size (for NO_SPACE). */
    static final class Result {
        final Outcome outcome;
        final long downloadBytes;

        Result(Outcome outcome, long downloadBytes) {
            this.outcome = outcome;
            this.downloadBytes = downloadBytes;
        }
    }

    /** The free space for the overlay, asked when the download's size is known. */
    interface FreeSpace {
        long usableBytes();
    }

    private final DataOverlay mOverlay;
    private final String mChannel;
    private final PublicKey mKey;
    private final DataUpdate.Manifest mBaseline;
    private final int mInstalledVersionCode;
    private final FreeSpace mFreeSpace;
    private final long mRetryPauseMilliseconds;

    /** `baseline` is the APK's own data manifest, null in a build without one. */
    DataUpdater(DataOverlay overlay, String channel, PublicKey key, DataUpdate.Manifest baseline,
                int installedVersionCode, FreeSpace freeSpace, long retryPauseMilliseconds) {
        mOverlay = overlay;
        mChannel = channel;
        mKey = key;
        mBaseline = baseline;
        mInstalledVersionCode = installedVersionCode;
        mFreeSpace = freeSpace;
        mRetryPauseMilliseconds = retryPauseMilliseconds;
    }

    Result run(DataOverlay.Progress progress) {
        mOverlay.recover();
        if (mBaseline == null) {
            Log.w(TAG, "No " + DataUpdate.BASELINE_ASSET + " in this APK: no data update, its own assets.");
            mOverlay.clear();
            return new Result(Outcome.APK_DATA, 0);
        }
        DataUpdate.Manifest channel;
        try {
            channel = fetchManifest();
        } catch (IOException e) {
            Log.w(TAG, "Data channel unavailable (" + e.getMessage() + "): the current data, version '"
                    + mOverlay.activeVersion() + "' over the APK's.");
            return new Result(Outcome.UNAVAILABLE, 0);
        }
        Log.i(TAG, "Data channel: " + channel.version + " (engine " + channel.engine + ", minEngine "
                + channel.minEngine + "), installed APK " + mInstalledVersionCode + ", active data '"
                + mOverlay.activeVersion() + "'");
        switch (DataUpdate.decide(channel, mInstalledVersionCode)) {
            case NEEDS_APK:
                return new Result(Outcome.NEEDS_APK, 0);
            case APK_IS_NEWER:
                mOverlay.clear();
                return new Result(Outcome.APK_DATA, 0);
            default:
                return apply(channel, progress);
        }
    }

    /** Downloads what the overlay lacks of `channel`, a verified manifest, and switches to it. */
    Result apply(DataUpdate.Manifest channel, DataOverlay.Progress progress) {
        Map<String, DataUpdate.FileEntry> index = mOverlay.loadIndex();
        DataUpdate.Plan plan = DataUpdate.plan(channel, mBaseline, index, mOverlay.present(index));
        Log.i(TAG, "Data update: " + plan.downloads.size() + " files (" + plan.downloadBytes + " bytes) to download, "
                + plan.deletes.size() + " to delete, " + plan.removed.size() + " of the APK's removed.");
        if (!DataUpdate.fits(plan.downloadBytes, mFreeSpace.usableBytes())) {
            return new Result(Outcome.NO_SPACE, plan.downloadBytes);
        }
        for (int attempt = 0; attempt <= DOWNLOAD_RETRIES && !mOverlay.isCancelled(); ++attempt) {
            if (attempt > 0 && !pause()) {
                break;
            }
            try {
                if (!plan.nothingToDownload()) {
                    mOverlay.stage(plan, mChannel, progress);
                }
                mOverlay.switchTo(plan, channel.version);
                return new Result(Outcome.UP_TO_DATE, plan.downloadBytes);
            } catch (IOException e) {
                Log.w(TAG, "Data download, try " + (attempt + 1) + ", failed: " + e);
            }
        }
        return new Result(Outcome.DOWNLOAD_FAILED, plan.downloadBytes);
    }

    /** The channel's verified manifest; throws when there is none, and nothing is applied then. */
    DataUpdate.Manifest fetchManifest() throws IOException {
        byte[] manifest = fetchWithRetries(UpdateCheck.fileUrl(mChannel, DataUpdate.MANIFEST), MANIFEST_LONGEST_BYTES);
        byte[] signature = fetchWithRetries(UpdateCheck.fileUrl(mChannel, DataUpdate.SIGNATURE),
                SIGNATURE_LONGEST_BYTES);
        try {
            return DataUpdate.readChannel(manifest, signature, mKey);
        } catch (IOException e) {
            Log.e(TAG, "The data manifest isn't valid, nothing of it is applied: " + e.getMessage());
            throw e;
        }
    }

    private byte[] fetchWithRetries(String url, int longest) throws IOException {
        IOException last = new IOException("closed");
        for (int attempt = 1; attempt <= MANIFEST_ATTEMPTS; ++attempt) {
            if (attempt > 1 && !pause()) {
                break;
            }
            try {
                return fetch(url, longest);
            } catch (IOException e) {
                last = e;
                if (!DataUpdate.isWorthRetrying(e)) {
                    break;
                }
            }
        }
        throw last;
    }

    /** Waits before the next try; false when the update was cancelled meanwhile. */
    private boolean pause() {
        try {
            Thread.sleep(mRetryPauseMilliseconds);
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
            return false;
        }
        return !mOverlay.isCancelled();
    }

    private static byte[] fetch(String url, int longest) throws IOException {
        HttpURLConnection connection = DataOverlay.open(url);
        try {
            int status = connection.getResponseCode();
            if (status != HttpURLConnection.HTTP_OK) {
                throw new DataUpdate.HttpStatusException(url, status);
            }
            ByteArrayOutputStream bytes = new ByteArrayOutputStream();
            try (InputStream in = connection.getInputStream()) {
                byte[] buffer = new byte[BUFFER_BYTES];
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
}
