package org.mumain.client;

import android.net.Uri;

import java.io.File;

/** Lends the log the player sends (LogReport), in cache/mu-log/, to the app chosen in Android's share list. */
public class LogProvider extends LentFileProvider {
    private static final String LOG_FOLDER = "mu-log";
    private static final String AUTHORITY_SUFFIX = ".log";

    static Uri uriFor(String packageName, File log) {
        return uriFor(packageName, AUTHORITY_SUFFIX, log);
    }

    static File logFolder(File cacheDir) {
        return folder(cacheDir, LOG_FOLDER);
    }

    @Override
    protected File folder(File cacheDir) {
        return logFolder(cacheDir);
    }

    @Override
    protected boolean isLent(String name) {
        return LogReport.isReportName(name);
    }

    @Override
    protected String mimeType() {
        return LogReport.MIME_TYPE;
    }
}
