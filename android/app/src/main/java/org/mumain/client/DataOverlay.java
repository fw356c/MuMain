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
import java.util.Arrays;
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
 * off the UI thread. The active state (root/, index.json, removed.txt) is always one complete version: a new version
 * is downloaded into staging/, each file whole and checked (size, SHA-256), and only when all of them are there the
 * switch moves them into root/. The switch is written down first (next-index.json), so one cut short is finished at
 * the next start from the files on the phone, without the network, before the game reads the folder.
 */
final class DataOverlay {
    private static final String TAG = "MuMainUpdate";
    /** Files downloaded at once. */
    private static final int PARALLEL_DOWNLOADS = 4;
    /** Tries per file before the download fails (a dropped connection, a file that doesn't match). */
    private static final int ATTEMPTS = 3;
    private static final int CONNECT_TIMEOUT_MILLISECONDS = 10000;
    private static final int READ_TIMEOUT_MILLISECONDS = 30000;
    private static final int BUFFER_BYTES = 64 * 1024;
    private static final long PROGRESS_EVERY_MILLISECONDS = 200;

    /** The progress of the downloads, from any download thread. */
    interface Progress {
        void onProgress(int filesDone, int fileCount, long bytesDone, long byteCount);
    }

    private final File mFolder;
    private final File mRoot;
    private final File mStaging;
    private volatile boolean mCancelled;
    /** The active state as last read, null when it has to be read again: the index lists every file of the game. */
    private DataUpdate.Manifest mActive;

    DataOverlay(File filesFolder) {
        this(filesFolder, DataUpdate.OVERLAY_FOLDER);
    }

    /** An overlay of its own beside the data update's, `folderName` under the app's files (SoundPack). */
    DataOverlay(File filesFolder, String folderName) {
        mFolder = new File(filesFolder, folderName);
        mRoot = new File(mFolder, DataUpdate.OVERLAY_ROOT);
        mStaging = new File(mFolder, DataUpdate.OVERLAY_STAGING);
    }

    File folder() {
        return mFolder;
    }

    void cancel() {
        mCancelled = true;
    }

    boolean isCancelled() {
        return mCancelled;
    }

    /** Removes the whole overlay: the game reads the APK's assets alone. */
    void clear() {
        mActive = null;
        deleteTree(mFolder);
    }

    /**
     * Makes the active state complete without the network: finishes a switch cut short, and deletes the files in root/
     * that the index doesn't name. An active state that can't be made complete (a file gone, the first data update's
     * download cut short, which mixed versions in root/) is cleared: the game reads the APK's own data then. staging/
     * stays, for the next download to go on from. Without data in the APK there is nothing to fall back to, and
     * downloading it all again for one lost file would be a waste: `dataInApk` false keeps the files that are right,
     * under no version, so the game doesn't start before the next download brought the rest.
     */
    void recover(boolean dataInApk) {
        mActive = null;
        if (new File(mFolder, DataUpdate.OVERLAY_LEGACY_DOWNLOADS).exists()) {
            Log.w(TAG, "An earlier data update was cut short in root/: the APK's own data until the next one.");
            clear();
            return;
        }
        if (new File(mFolder, DataUpdate.OVERLAY_NEXT_INDEX).isFile()) {
            try {
                finishSwitch();
            } catch (IOException e) {
                Log.w(TAG, "The switch to the new data can't be finished: " + e);
                abandon(DataUpdate.OVERLAY_NEXT_INDEX, dataInApk);
                return;
            }
        }
        Map<String, DataUpdate.FileEntry> index = loadIndex();
        deleteOrphans(mRoot, "", index);
        if (present(index).size() != index.size()) {
            Log.w(TAG, "Files of the active data are missing.");
            abandon(DataUpdate.OVERLAY_INDEX, dataInApk);
        }
    }

    /** Gives up the state `indexName` describes: the APK's own data, or without any, the state's intact files. */
    private void abandon(String indexName, boolean dataInApk) {
        if (dataInApk) {
            clear();
            return;
        }
        Map<String, DataUpdate.FileEntry> intact = new TreeMap<>();
        for (DataUpdate.FileEntry entry : readIndex(indexName).files.values()) {
            if (isIntact(entry)) {
                intact.put(entry.path, entry);
            }
        }
        deleteOrphans(mRoot, "", intact);
        mActive = null;
        try {
            writeAtomically(DataUpdate.OVERLAY_INDEX, DataUpdate.writeIndex("", 0, intact));
            deleteFile(new File(mFolder, DataUpdate.OVERLAY_NEXT_INDEX));
            deleteFile(new File(mFolder, DataUpdate.OVERLAY_NEXT_REMOVED));
        } catch (IOException e) {
            Log.w(TAG, "The intact data can't be kept: " + e);
            clear();
        }
    }

    private boolean isIntact(DataUpdate.FileEntry entry) {
        File file = fileOf(entry.path);
        if (!file.isFile() || file.length() != entry.size) {
            return false;
        }
        try {
            return sha256(file).equals(entry.sha256);
        } catch (IOException e) {
            return false;
        }
    }

    /** The active state (index.json), empty without one. */
    private DataUpdate.Manifest active() {
        if (mActive == null) {
            mActive = readIndex(DataUpdate.OVERLAY_INDEX);
        }
        return mActive;
    }

    private DataUpdate.Manifest readIndex(String name) {
        File index = new File(mFolder, name);
        return index.isFile() ? DataUpdate.parseIndex(readAll(index)) : DataUpdate.Manifest.empty();
    }

    /** The active version, empty without one. */
    String activeVersion() {
        return active().version;
    }

    /** The build the active data is of; 0 without data, or with data switched to before the index said it. */
    int activeEngine() {
        return active().engine;
    }

    /** The active state's files. */
    Map<String, DataUpdate.FileEntry> loadIndex() {
        return active().files;
    }

    /** Whether the active state is the channel's version already, with nothing to download, delete or hide. */
    boolean isCurrent(DataUpdate.Plan plan, DataUpdate.Manifest channel) {
        return plan.nothingToDownload() && plan.deletes.isEmpty() && activeVersion().equals(channel.version)
                && activeEngine() == channel.engine
                && Arrays.equals(readAll(new File(mFolder, DataUpdate.OVERLAY_REMOVED)),
                        DataUpdate.writeRemoved(plan.removed));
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

    /** The plan's files that aren't in staging/ yet. */
    private List<DataUpdate.FileEntry> missing(DataUpdate.Plan plan) {
        List<DataUpdate.FileEntry> missing = new ArrayList<>();
        for (DataUpdate.FileEntry entry : plan.downloads) {
            if (!isStaged(entry)) {
                missing.add(entry);
            }
        }
        return missing;
    }

    /** The space the rest of the plan's download takes: its files, and the packs while they are taken apart. */
    long spaceNeeded(DataUpdate.Plan plan) {
        List<DataUpdate.FileEntry> missing = missing(plan);
        long biggestPack = 0;
        for (int pack : DataPack.route(missing, plan.packs).packs.keySet()) {
            biggestPack = Math.max(biggestPack, plan.packs.get(pack).size);
        }
        return DataUpdate.bytes(missing) + PARALLEL_DOWNLOADS * biggestPack;
    }

    /** What staging/ holds, whole files and parts: more after a try that got something, however it ended. */
    long stagedBytes() {
        long bytes = 0;
        File[] children = mStaging.listFiles();
        if (children != null) {
            for (File child : children) {
                bytes += child.length();
            }
        }
        return bytes;
    }

    /**
     * Downloads the plan's files into staging/, going on from what an earlier try left there; the files staged for
     * another version that this one doesn't have are deleted first. root/ isn't touched. Throws when a file can't be
     * downloaded whole. The progress counts what crosses the network.
     */
    void stage(DataUpdate.Plan plan, String channel, Progress progress) throws IOException {
        if (!mStaging.isDirectory() && !mStaging.mkdirs()) {
            throw new IOException("can't create " + mStaging);
        }
        deleteUnplanned(plan);
        List<DataUpdate.FileEntry> missing = missing(plan);
        DataPack.Route route = DataPack.route(missing, plan.packs);
        Counts done = new Counts(plan.downloads.size() - missing.size(),
                Math.max(plan.transferBytes - route.bytes, 0));
        final int fileCount = plan.downloads.size();
        final long byteCount = plan.transferBytes;
        final AtomicLong lastShown = new AtomicLong();
        final Runnable shown = () -> {
            long now = System.currentTimeMillis();
            long last = lastShown.get();
            boolean due = now - last >= PROGRESS_EVERY_MILLISECONDS || done.files.get() == fileCount;
            if (due && lastShown.compareAndSet(last, now)) {
                progress.onProgress(done.files.get(), fileCount, Math.min(done.bytes.get(), byteCount), byteCount);
            }
        };
        shown.run();
        downloadAll(route, plan.packs, channel, done, shown);
    }

    /**
     * Makes the plan's version the active state: every file it downloads must be staged. The new index and removed
     * list are written down before anything moves (the switch's journal), then finishSwitch.
     */
    void switchTo(DataUpdate.Plan plan, String version, int engine) throws IOException {
        Map<String, DataUpdate.FileEntry> next = new TreeMap<>(plan.kept);
        for (DataUpdate.FileEntry entry : plan.downloads) {
            if (!isStaged(entry)) {
                throw new IOException(entry.path + " isn't downloaded yet");
            }
            next.put(entry.path, entry);
        }
        mActive = null;
        writeAtomically(DataUpdate.OVERLAY_NEXT_REMOVED, DataUpdate.writeRemoved(plan.removed));
        writeAtomically(DataUpdate.OVERLAY_NEXT_INDEX, DataUpdate.writeIndex(version, engine, next));
        finishSwitch();
    }

    /**
     * Carries out the journal's switch; safe to repeat after one cut short. The files the new version doesn't have
     * leave root/, the staged ones move in (a rename each), every file of the new index is checked, then removed.txt
     * and index.json take the journal's place and staging/ goes.
     */
    private void finishSwitch() throws IOException {
        File nextIndex = new File(mFolder, DataUpdate.OVERLAY_NEXT_INDEX);
        Map<String, DataUpdate.FileEntry> next = DataUpdate.parse(readAll(nextIndex),
                DataUpdate.OVERLAY_NEXT_INDEX).files;
        deleteOrphans(mRoot, "", next);
        // A folder left empty may be the name of a file of the new version.
        pruneEmptyFolders(mRoot);
        for (DataUpdate.FileEntry entry : next.values()) {
            File staged = stagedFile(entry);
            if (staged.isFile()) {
                moveInto(staged, fileOf(entry.path));
            }
            File placed = fileOf(entry.path);
            if (!placed.isFile() || placed.length() != entry.size) {
                throw new IOException(entry.path + " is missing for the switch");
            }
        }
        File nextRemoved = new File(mFolder, DataUpdate.OVERLAY_NEXT_REMOVED);
        if (nextRemoved.isFile()) {
            rename(nextRemoved, new File(mFolder, DataUpdate.OVERLAY_REMOVED));
        }
        rename(nextIndex, new File(mFolder, DataUpdate.OVERLAY_INDEX));
        deleteTree(mStaging);
        pruneEmptyFolders(mRoot);
    }

    /** The staged file of an entry, there only when it was downloaded whole and checked. */
    File stagedFile(DataUpdate.FileEntry entry) {
        return new File(mStaging, DataUpdate.stagedName(entry));
    }

    private boolean isStaged(DataUpdate.FileEntry entry) {
        File staged = stagedFile(entry);
        return staged.isFile() && staged.length() == entry.size;
    }

    /** Deletes what staging/ holds for files the plan doesn't download (a version the channel has moved past). */
    private void deleteUnplanned(DataUpdate.Plan plan) {
        Set<String> wanted = new HashSet<>();
        for (DataUpdate.FileEntry entry : plan.downloads) {
            wanted.add(DataUpdate.stagedName(entry));
            wanted.add(DataUpdate.downloadName(entry));
        }
        for (DataPack pack : plan.packs) {
            wanted.add(pack.downloadName());
        }
        File[] children = mStaging.listFiles();
        if (children == null) {
            return;
        }
        for (File child : children) {
            if (!wanted.contains(child.getName())) {
                deleteTree(child);
            }
        }
    }

    /** The files and bytes downloaded so far, from any download thread. */
    private static final class Counts {
        final AtomicInteger files;
        final AtomicLong bytes;

        Counts(int files, long bytes) {
            this.files = new AtomicInteger(files);
            this.bytes = new AtomicLong(bytes);
        }
    }

    /** One download of a run: a pack, or a file. */
    private interface Download {
        void run() throws IOException;
    }

    private void downloadAll(DataPack.Route route, List<DataPack> packs, String channel, Counts done, Runnable shown)
            throws IOException {
        List<Download> downloads = new ArrayList<>();
        for (Map.Entry<Integer, List<DataUpdate.FileEntry>> wanted : route.packs.entrySet()) {
            DataPack pack = packs.get(wanted.getKey());
            downloads.add(() -> downloadPack(channel, pack, wanted.getValue(), done, shown));
        }
        for (DataUpdate.FileEntry entry : route.singles) {
            downloads.add(() -> downloadSingle(channel, entry, done, shown));
        }
        final AtomicReference<IOException> failure = new AtomicReference<>();
        ExecutorService pool = Executors.newFixedThreadPool(PARALLEL_DOWNLOADS);
        try {
            List<Future<?>> tasks = new ArrayList<>();
            for (Download download : downloads) {
                tasks.add(pool.submit(() -> {
                    if (failure.get() != null || mCancelled) {
                        return;
                    }
                    try {
                        download.run();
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

    /** One file: downloaded and moved to its staged name. */
    private void downloadSingle(String channel, DataUpdate.FileEntry entry, Counts done, Runnable shown)
            throws IOException {
        File part = partOf(entry);
        downloadChecked(DataUpdate.fileUrl(channel, entry.path), part, entry.size, entry.sha256, done.bytes, shown);
        rename(part, stagedFile(entry));
        done.files.incrementAndGet();
        shown.run();
    }

    /**
     * A pack: downloaded, and its `files` taken out into their staged names. A pack that the channel doesn't have, or
     * that holds something else than the manifest says, is made up for by its files one by one.
     */
    private void downloadPack(String channel, DataPack pack, List<DataUpdate.FileEntry> files, Counts done,
                              Runnable shown) throws IOException {
        File zip = new File(mStaging, pack.downloadName());
        try {
            downloadChecked(DataUpdate.packUrl(channel, pack), zip, pack.size, pack.sha256, done.bytes, shown);
        } catch (DataUpdate.HttpStatusException e) {
            if (DataUpdate.isWorthRetrying(e)) {
                throw e;
            }
            Log.w(TAG, "No pack " + pack.name + ", its files one by one: " + e);
            downloadSingles(channel, files, done, shown);
            return;
        }
        try {
            DataPack.extract(zip, files, new DataPack.Target() {
                @Override
                public File part(DataUpdate.FileEntry entry) {
                    return partOf(entry);
                }

                @Override
                public void done(DataUpdate.FileEntry entry) throws IOException {
                    if (mCancelled) {
                        throw new IOException("closed");
                    }
                    rename(partOf(entry), stagedFile(entry));
                    done.files.incrementAndGet();
                    shown.run();
                }
            });
        } catch (IOException e) {
            if (mCancelled) {
                throw e;
            }
            Log.w(TAG, "Pack " + pack.name + " is no use, the rest of its files one by one: " + e);
            downloadSingles(channel, files, done, shown);
        }
        deleteFile(zip);
    }

    private void downloadSingles(String channel, List<DataUpdate.FileEntry> files, Counts done, Runnable shown)
            throws IOException {
        for (DataUpdate.FileEntry entry : files) {
            if (!isStaged(entry)) {
                deleteFile(partOf(entry));
                downloadSingle(channel, entry, done, shown);
            }
        }
    }

    private File partOf(DataUpdate.FileEntry entry) {
        return new File(mStaging, DataUpdate.downloadName(entry));
    }

    private static String sha256(File file) throws IOException {
        try (InputStream in = new FileInputStream(file)) {
            return UpdateCheck.sha256Hex(in);
        }
    }

    /**
     * Downloads to `part` until it has the size and SHA-256. What a dropped connection left stays, for the next try or
     * run to go on from; only a whole file that isn't the right one is deleted.
     */
    private void downloadChecked(String url, File part, long size, String sha256, AtomicLong bytesDone, Runnable shown)
            throws IOException {
        IOException last = null;
        for (int attempt = 1; attempt <= ATTEMPTS; ++attempt) {
            long counted = 0;
            try {
                counted = download(url, part, size, bytesDone, shown);
                String downloaded = sha256(part);
                if (part.length() == size && downloaded.equals(sha256)) {
                    return;
                }
                last = new IOException(url + ": size " + part.length() + ", sha256 " + downloaded + " instead of "
                        + size + ", " + sha256);
                if (part.length() == size) {
                    deleteFile(part);
                }
            } catch (IOException e) {
                last = e;
            }
            if (mCancelled) {
                throw new IOException("closed");
            }
            // Counted again by the next try.
            bytesDone.addAndGet(-counted);
            if (!DataUpdate.isWorthRetrying(last)) {
                break;
            }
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
                throw new DataUpdate.HttpStatusException(url, code);
            }
            if (!append) {
                bytesDone.addAndGet(-have);
                counted = 0;
            }
            long done = append ? have : 0;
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
                    shown.run();
                }
            }
            // Read to its end, the connection serves the next file.
            return counted;
        } catch (IOException e) {
            bytesDone.addAndGet(-counted);
            connection.disconnect();
            throw e;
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
        rename(part, target);
    }

    private static void rename(File from, File to) throws IOException {
        if (!from.renameTo(to)) {
            throw new IOException("can't move " + from + " to " + to);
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
            Log.w(TAG, "can't delete " + file);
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
