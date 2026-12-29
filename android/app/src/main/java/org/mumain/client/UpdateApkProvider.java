package org.mumain.client;

import android.net.Uri;

import java.io.File;

/**
 * Lends the downloaded update APK, in cache/mu-update/, to Android's installer app (UpdateActivity's fallback when the
 * PackageInstaller session fails).
 */
public class UpdateApkProvider extends LentFileProvider {
    public static final String APK_MIME_TYPE = "application/vnd.android.package-archive";
    static final String DOWNLOAD_FOLDER = "mu-update";
    private static final String AUTHORITY_SUFFIX = ".update";

    /** The address of a downloaded APK for the installer app. */
    public static Uri uriFor(String packageName, File apk) {
        return uriFor(packageName, AUTHORITY_SUFFIX, apk);
    }

    /** The download folder, cache/mu-update/, created when missing. */
    public static File downloadFolder(File cacheDir) {
        return folder(cacheDir, DOWNLOAD_FOLDER);
    }

    @Override
    protected File folder(File cacheDir) {
        return downloadFolder(cacheDir);
    }

    @Override
    protected boolean isLent(String name) {
        return UpdateCheck.isApkName(name);
    }

    @Override
    protected String mimeType() {
        return APK_MIME_TYPE;
    }
}
