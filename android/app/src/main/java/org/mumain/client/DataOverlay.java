package org.mumain.client;

import android.util.Log;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeMap;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicLong;
import java.util.concurrent.atomic.AtomicReference;

/**
 * The data update's folder in the app's storage (DataUpdate's layout) and the downloads into it. Plain Java I/O, run
 * off the UI thread. Every file lands in root/ only whole and checked (size, SHA-256), by a rename; the index names only
 * files known to be right, and a file in root/ that it doesn't name (an update cut short) is deleted at the next check.
 */
final class DataOverlay {
    /** Files downloaded at once. */
    private static final int PARALLEL_DOWNLOADS = 4;
    /** Tries per file before the update fails (a dropped connection, a file that doesn't match). */
    private static final int ATTEMPTS = 3;
    private static final int CONNECT_TIMEOUT_MILLISECONDS = 10000;
    private static final int READ_TIMEOUT_MILLISECONDS = 30000;
    private static final int BUFFER_BYTES = 64 * 1024;

    /** The progress of the downloads, from any download thread. */
    interface Progress {
        void onProgress(int filesDone, int fileCount, long bytesDone, long byteCount);
    }

    private final File mFolder;
    private final File mRoot;
    private final File mDownloads;
    private volatile boolean mCancelled;

    DataOverlay(File filesFolder) {
        mFolder = new File(filesFolder, DataUpdate.OVERLAY_FOLDER);
        mRoot = new File(mFolder, DataUpdate.OVERLAY_ROOT);
        mDownloads = new File(mFolder, DataUpdate.OVERLAY_DOWNLOADS);
    }

    File folder() {
        return mFolder;
    }

    void cancel() {
        mCancelled = true;
    }

    /** Removes the whole overlay: the game reads the APK's assets alone. */
    void clear() {
        deleteTree(mFolder);
    }

    /** The index's files; deletes the files in root/ that it doesn't name. */
    Map<String, DataUpdate.FileEntry> loadIndex() {
        File index = new File(mFolder, DataUpdate.OVERLAY_INDEX);
        Map<String, DataUpdate.FileEntry> entries = index.isFile() ? DataUpdate.parseIndex(readAll(index))
                : new TreeMap<>();
        deleteOrphans(mRoot, "", entries);
        return entries;
    }

    /** The indexed files that are in root/ with the index's size. */
    Set<String> present(Map<String, DataUpdate.FileEntry> index) {
        Set<String> present = new HashSet<>();
        for (DataUpdate.FileEntry entry : index.values()) {
            File file = fileOf(entry.path);
            if (file.isFile() && file.length() == entry.size) {
                present.add(entry.path);
            }
        }
        return present;
    }

    /**
     * Makes root/ what the plan says: first the deletes (written to the index before anything is downloaded), then the
     * downloads, then the index and removed.txt. Throws when a file can't be downloaded whole.
     */
    void apply(DataUpdate.Plan plan, String channel, String version, Progress progress) throws IOException {
        Map<String, DataUpdate.FileEntry> index = new TreeMap<>(plan.kept);
        for (String path : plan.deletes) {
            deleteFile(fileOf(path));
        }
        writeAtomically(DataUpdate.OVERLAY_INDEX, DataUpdate.writeIndex(version, index));
        if (!plan.downloads.isEmpty()) {
            downloadAll(plan, channel, new IndexWriter(index, version), progress);
        }
        writeAtomically(DataUpdate.OVERLAY_REMOVED, DataUpdate.writeRemoved(plan.removed));
        writeAtomically(DataUpdate.OVERLAY_INDEX, DataUpdate.writeIndex(version, index));
        deleteTree(mDownloads);
        pruneEmptyFolders(mRoot);
    }

    /**
     * Adds each downloaded file to the index, written again every few seconds: an update cut short keeps what it
     * downloaded, and only the files moved into root/ since the last write are downloaded again.
     */
    private final class IndexWriter {
        private static final long WRITE_EVERY_MILLISECONDS = 3000;
        private final Map<String, DataUpdate.FileEntry> mIndex;
        private final String mVersion;
        private long mLastWrite = System.currentTimeMillis();

        IndexWriter(Map<String, DataUpdate.FileEntry> index, String version) {
            mIndex = index;
            mVersion = version;
        }

        synchronized void add(DataUpdate.FileEntry entry) throws IOException {
            mIndex.put(entry.path, entry);
            long now = System.currentTimeMillis();
            if (now - mLastWrite >= WRITE_EVERY_MILLISECONDS) {
                mLastWrite = now;
                writeAtomically(DataUpdate.OVERLAY_INDEX, DataUpdate.writeIndex(mVersion, mIndex));
            }
        }
    }

    private void downloadAll(DataUpdate.Plan plan, String channel, IndexWriter index, Progress progress)
            throws IOException {
        if (!mDownloads.isDirectory() && !mDownloads.mkdirs()) {
            throw new IOException("can't create " + mDownloads);
        }
        final int fileCount = plan.downloads.size();
        final AtomicInteger filesDone = new AtomicInteger();
        final AtomicLong bytesDone = new AtomicLong();
        final AtomicReference<IOException> failure = new AtomicReference<>();
        ExecutorService pool = Executors.newFixedThreadPool(PARALLEL_DOWNLOADS);
        try {
            List<Future<?>> tasks = new ArrayList<>();
            for (DataUpdate.FileEntry entry : plan.downloads) {
                tasks.add(pool.submit(() -> {
                    if (failure.get() != null || mCancelled) {
                        return;
                    }
                    try {
                        downloadChecked(channel, entry, bytesDone,
                                () -> progress.onProgress(filesDone.get(), fileCount, bytesDone.get(),
                                        plan.downloadBytes));
                        index.add(entry);
                        progress.onProgress(filesDone.incrementAndGet(), fileCount, bytesDone.get(),
                                plan.downloadBytes);
                    } catch (IOException e) {
                        failure.compareAndSet(null, e);
                    }
                }));
            }
            waitFor(tasks);
        } finally {
            pool.shutdownNow();
        }
        if (failure.get() != null) {
            throw failure.get();
        }
        if (mCancelled) {
            throw new IOException("closed");
        }
    }

    private static void waitFor(List<Future<?>> tasks) throws IOException {
        for (Future<?> task : tasks) {
            try {
                task.get();
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
                throw new IOException("interrupted", e);
            } catch (java.util.concurrent.ExecutionException e) {
                throw new IOException(e.getCause());
            }
        }
    }

    /** One file: downloaded (resumed when a part is there), checked and renamed into root/. */
    private void downloadChecked(String channel, DataUpdate.FileEntry entry, AtomicLong bytesDone, Runnable shown)
            throws IOException {
        File part = new File(mDownloads, DataUpdate.downloadName(entry));
        String url = DataUpdate.fileUrl(channel, entry.path);
        IOException last = null;
        for (int attempt = 1; attempt <= ATTEMPTS; ++attempt) {
            long counted = 0;
            try {
                counted = download(url, part, entry.size, bytesDone, shown);
                String sha256;
                try (InputStream in = new FileInputStream(part)) {
                    sha256 = UpdateCheck.sha256Hex(in);
                }
                if (part.length() == entry.size && sha256.equals(entry.sha256)) {
                    moveInto(part, fileOf(entry.path));
                    return;
                }
                last = new IOException(entry.path + ": size " + part.length() + ", sha256 " + sha256
                        + " instead of " + entry.size + ", " + entry.sha256);
            } catch (IOException e) {
                last = e;
            }
            if (mCancelled) {
                throw new IOException("closed");
            }
            // Counted again by the next try.
            bytesDone.addAndGet(-counted);
            deleteFile(part);
        }
        throw last;
    }

    /** Downloads to `part`, going on from its length when the server allows it; returns the bytes it counted. */
    private long download(String url, File part, long size, AtomicLong bytesDone, Runnable shown) throws IOException {
        long have = part.isFile() ? part.length() : 0;
        if (have > size) {
            deleteFile(part);
            have = 0;
        }
        bytesDone.addAndGet(have);
        long counted = have;
        if (have == size) {
            return counted;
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
            if (!append) {
                bytesDone.addAndGet(-have);
                counted = 0;
            }
            long done = append ? have : 0;
            long lastShown = 0;
            try (InputStream in = connection.getInputStream();
                 OutputStream out = new FileOutputStream(part, append)) {
                byte[] buffer = new byte[BUFFER_BYTES];
                for (int read = in.read(buffer); read >= 0; read = in.read(buffer)) {
                    if (mCancelled) {
                        throw new IOException("closed");
                    }
                    done += read;
                    if (done > size) {
                        throw new IOException(url + ": longer than the manifest says");
                    }
                    out.write(buffer, 0, read);
                    bytesDone.addAndGet(read);
                    counted += read;
                    long now = System.currentTimeMillis();
                    if (now - lastShown > 200) {
                        lastShown = now;
                        shown.run();
                    }
                }
            }
            return counted;
        } finally {
            connection.disconnect();
        }
    }

    static HttpURLConnection open(String url) throws IOException {
        HttpURLConnection connection = (HttpURLConnection) new URL(url).openConnection();
        connection.setConnectTimeout(CONNECT_TIMEOUT_MILLISECONDS);
        connection.setReadTimeout(READ_TIMEOUT_MILLISECONDS);
        connection.setUseCaches(false);
        connection.setRequestProperty("Cache-Control", "no-cache");
        return connection;
    }

    private File fileOf(String path) {
        return new File(mRoot, path);
    }

    private static void moveInto(File part, File target) throws IOException {
        File parent = target.getParentFile();
        if (parent != null && !parent.isDirectory() && !parent.mkdirs()) {
            throw new IOException("can't create " + parent);
        }
        if (!part.renameTo(target)) {
            throw new IOException("can't move " + part + " to " + target);
        }
    }

    /** Writes a file of the overlay folder by a rename, so it is never read half-written. */
    private void writeAtomically(String name, byte[] bytes) throws IOException {
        if (!mFolder.isDirectory() && !mFolder.mkdirs()) {
            throw new IOException("can't create " + mFolder);
        }
        File temporary = new File(mFolder, name + ".new");
        try (FileOutputStream out = new FileOutputStream(temporary)) {
            out.write(bytes);
            out.getFD().sync();
        }
        if (!temporary.renameTo(new File(mFolder, name))) {
            throw new IOException("can't write " + name);
        }
    }

    private void deleteOrphans(File folder, String prefix, Map<String, DataUpdate.FileEntry> index) {
        File[] children = folder.listFiles();
        if (children == null) {
            return;
        }
        for (File child : children) {
            String path = prefix + child.getName();
            if (child.isDirectory()) {
                deleteOrphans(child, path + "/", index);
            } else if (!index.containsKey(path)) {
                deleteFile(child);
            }
        }
    }

    private static void pruneEmptyFolders(File folder) {
        File[] children = folder.listFiles();
        if (children == null) {
            return;
        }
        for (File child : children) {
            if (child.isDirectory()) {
                pruneEmptyFolders(child);
                String[] left = child.list();
                if (left != null && left.length == 0) {
                    deleteFile(child);
                }
            }
        }
    }

    private static void deleteTree(File file) {
        File[] children = file.listFiles();
        if (children != null) {
            for (File child : children) {
                deleteTree(child);
            }
        }
        deleteFile(file);
    }

    private static void deleteFile(File file) {
        if (file.exists() && !file.delete()) {
            Log.w("MuMainUpdate", "can't delete " + file);
        }
    }

    private static byte[] readAll(File file) {
        try (InputStream in = new FileInputStream(file)) {
            ByteArrayOutputStream bytes = new ByteArrayOutputStream();
            byte[] buffer = new byte[BUFFER_BYTES];
            for (int read = in.read(buffer); read >= 0; read = in.read(buffer)) {
                bytes.write(buffer, 0, read);
            }
            return bytes.toByteArray();
        } catch (IOException e) {
            return new byte[0];
        }
    }
}
