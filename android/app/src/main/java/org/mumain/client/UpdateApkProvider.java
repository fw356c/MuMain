package org.mumain.client;

import android.content.ContentProvider;
import android.content.ContentValues;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;

import java.io.File;
import java.io.FileNotFoundException;

/**
 * Lends the downloaded update APK to Android's installer app (UpdateActivity's fallback when the PackageInstaller
 * session fails): content://&lt;package&gt;.update/&lt;apk name&gt;, read only, for the activity the app grants it to
 * (not exported, FLAG_GRANT_READ_URI_PERMISSION). It serves nothing but plain APK names in the download folder,
 * cache/mu-update/; the app has no AndroidX, so this does FileProvider's job for that one folder.
 */
public class UpdateApkProvider extends ContentProvider {
    public static final String APK_MIME_TYPE = "application/vnd.android.package-archive";
    static final String DOWNLOAD_FOLDER = "mu-update";
    private static final String AUTHORITY_SUFFIX = ".update";
    private static final String READ_ONLY = "r";

    /** The address of a downloaded APK for the installer app. */
    public static Uri uriFor(String packageName, File apk) {
        return new Uri.Builder().scheme("content").authority(packageName + AUTHORITY_SUFFIX)
                .appendPath(apk.getName()).build();
    }

    /** The download folder, cache/mu-update/, created when missing. */
    public static File downloadFolder(File cacheDir) {
        File folder = new File(cacheDir, DOWNLOAD_FOLDER);
        folder.mkdirs();
        return folder;
    }

    @Override
    public boolean onCreate() {
        return true;
    }

    @Override
    public String getType(Uri uri) {
        return APK_MIME_TYPE;
    }

    @Override
    public ParcelFileDescriptor openFile(Uri uri, String mode) throws FileNotFoundException {
        if (!READ_ONLY.equals(mode)) {
            throw new FileNotFoundException("read only: " + uri);
        }
        return ParcelFileDescriptor.open(apkFile(uri), ParcelFileDescriptor.MODE_READ_ONLY);
    }

    /** Name and size, which installer apps ask for before they read the APK. */
    @Override
    public Cursor query(Uri uri, String[] projection, String selection, String[] selectionArgs, String sortOrder) {
        File apk;
        try {
            apk = apkFile(uri);
        } catch (FileNotFoundException e) {
            return null;
        }
        String[] columns = {OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE};
        MatrixCursor cursor = new MatrixCursor(columns, 1);
        cursor.addRow(new Object[] {apk.getName(), apk.length()});
        return cursor;
    }

    @Override
    public Uri insert(Uri uri, ContentValues values) {
        throw new UnsupportedOperationException("read only");
    }

    @Override
    public int delete(Uri uri, String selection, String[] selectionArgs) {
        throw new UnsupportedOperationException("read only");
    }

    @Override
    public int update(Uri uri, ContentValues values, String selection, String[] selectionArgs) {
        throw new UnsupportedOperationException("read only");
    }

    private File apkFile(Uri uri) throws FileNotFoundException {
        String name = uri.getLastPathSegment();
        if (uri.getPathSegments().size() != 1 || !UpdateCheck.isApkName(name)) {
            throw new FileNotFoundException("not an update APK: " + uri);
        }
        File apk = new File(downloadFolder(getContext().getCacheDir()), name);
        if (!apk.isFile()) {
            throw new FileNotFoundException("no such APK: " + name);
        }
        return apk;
    }
}
