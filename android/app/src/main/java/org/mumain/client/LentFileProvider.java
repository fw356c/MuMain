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
 * Lends files of one folder of the app's cache to another app: content://&lt;package&gt;.&lt;suffix&gt;/&lt;file name&gt;, read only,
 * for the activity the app grants it to (not exported, FLAG_GRANT_READ_URI_PERMISSION). It serves nothing but the plain
 * names the subclass allows; the app has no AndroidX, so this does FileProvider's job.
 */
abstract class LentFileProvider extends ContentProvider {
    private static final String READ_ONLY = "r";

    static Uri uriFor(String packageName, String authoritySuffix, File file) {
        return new Uri.Builder().scheme("content").authority(packageName + authoritySuffix)
                .appendPath(file.getName()).build();
    }

    /** A folder of the cache, created when missing. */
    static File folder(File cacheDir, String name) {
        File folder = new File(cacheDir, name);
        folder.mkdirs();
        return folder;
    }

    /** The folder of the cache the files are in. */
    protected abstract File folder(File cacheDir);

    /** Whether the name is one of the lent files'; never one with a separator. */
    protected abstract boolean isLent(String name);

    protected abstract String mimeType();

    @Override
    public boolean onCreate() {
        return true;
    }

    @Override
    public String getType(Uri uri) {
        return mimeType();
    }

    @Override
    public ParcelFileDescriptor openFile(Uri uri, String mode) throws FileNotFoundException {
        if (!READ_ONLY.equals(mode)) {
            throw new FileNotFoundException("read only: " + uri);
        }
        return ParcelFileDescriptor.open(lentFile(uri), ParcelFileDescriptor.MODE_READ_ONLY);
    }

    /** Name and size, which the other apps ask for before they read the file. */
    @Override
    public Cursor query(Uri uri, String[] projection, String selection, String[] selectionArgs, String sortOrder) {
        File file;
        try {
            file = lentFile(uri);
        } catch (FileNotFoundException e) {
            return null;
        }
        String[] columns = {OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE};
        MatrixCursor cursor = new MatrixCursor(columns, 1);
        cursor.addRow(new Object[] {file.getName(), file.length()});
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

    private File lentFile(Uri uri) throws FileNotFoundException {
        String name = uri.getLastPathSegment();
        if (uri.getPathSegments().size() != 1 || !isLent(name)) {
            throw new FileNotFoundException("not a lent file: " + uri);
        }
        File file = new File(folder(getContext().getCacheDir()), name);
        if (!file.isFile()) {
            throw new FileNotFoundException("no such file: " + name);
        }
        return file;
    }
}
