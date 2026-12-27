package org.mumain.client;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.security.PublicKey;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Set;
import java.util.TreeMap;
import java.util.TreeSet;
import java.util.regex.Pattern;

/**
 * The decisions of the data update, without Android's classes so the JVM tests run them (src/test): the game's data
 * files (Data/, fonts/, shaders/) that changed since the APK are downloaded into the app's own storage, where the game
 * reads them before the APK's assets (Core/Content/ContentOverlay), so most updates need no new APK.
 * <ul>
 * <li>The channel (http://&lt;host&gt;:8082/android-data/): manifest.json, signed like android.json into manifest.json.sig,
 * lists every data file with its size and SHA-256, the APK version it was built with ("engine") and the oldest APK
 * version whose native code reads it ("minEngine"); each file is at files/&lt;path&gt;.</li>
 * <li>The baseline: the same manifest of the APK's own assets, which CI puts into the APK as assets/data-manifest.json.
 * A file the APK already has, byte for byte, is never downloaded.</li>
 * <li>The overlay: data-overlay/ in the app's files folder. The active state, always complete: root/ holds the
 * downloaded files under their paths, index.json their sizes and SHA-256 and the version they are ("activeVersion"),
 * removed.txt the APK's files that the channel no longer has, which the game hides. A new version is downloaded into
 * staging/ first and switched to only when every file is there (DataOverlay).</li>
 * </ul>
 * The data update is mandatory only while the channel answers with a manifest signed by the update key: without one
 * (no answer, an HTTP error, a broken or unsigned manifest) the game starts with the active state, never blocked.
 */
public final class DataUpdate {
    public static final String MANIFEST = "manifest.json";
    public static final String SIGNATURE = "manifest.json.sig";
    /** The baseline's name among the APK's assets. */
    public static final String BASELINE_ASSET = "data-manifest.json";
    /** Under the app's files folder; the native side has the same name (Winmain.cpp, AndroidDataOverlayFolder). */
    public static final String OVERLAY_FOLDER = "data-overlay";
    public static final String OVERLAY_ROOT = "root";
    public static final String OVERLAY_INDEX = "index.json";
    public static final String OVERLAY_REMOVED = "removed.txt";
    /** The next version's files, until all of them are there. */
    public static final String OVERLAY_STAGING = "staging";
    /** The switch to the next version, written before it starts: present, the switch is finished at the next start. */
    public static final String OVERLAY_NEXT_INDEX = "next-index.json";
    public static final String OVERLAY_NEXT_REMOVED = "next-removed.txt";
    /** The first data update's download folder (APK 54), which moved files into root/ one by one: an update cut short. */
    public static final String OVERLAY_LEGACY_DOWNLOADS = "downloads";

    private static final Pattern SHA256_HEX = Pattern.compile("[0-9a-f]{64}");
    private static final String FILES_FOLDER = "files/";

    private DataUpdate() {
    }

    /** One data file: its path ('/' separators, from the content root), size and SHA-256. */
    public static final class FileEntry {
        public final String path;
        public final long size;
        public final String sha256;

        public FileEntry(String path, long size, String sha256) {
            this.path = path;
            this.size = size;
            this.sha256 = sha256;
        }

        boolean sameContent(FileEntry other) {
            return other != null && size == other.size && sha256.equals(other.sha256);
        }
    }

    /** A data manifest: the channel's, or the APK's baseline. */
    public static final class Manifest {
        public final String version;
        public final int engine;
        public final int minEngine;
        public final Map<String, FileEntry> files;

        Manifest(String version, int engine, int minEngine, Map<String, FileEntry> files) {
            this.version = version;
            this.engine = engine;
            this.minEngine = minEngine;
            this.files = files;
        }
    }

    /** What to do with the channel's data on this APK. */
    public enum Decision {
        /** The data needs a newer APK (minEngine above the installed version code): the APK update comes first. */
        NEEDS_APK,
        /** The APK is newer than the channel's data (the VM hasn't fetched its build yet): its own assets are read. */
        APK_IS_NEWER,
        /** The channel's data is for this APK: download what differs. */
        APPLY,
    }

    public static Decision decide(Manifest channel, int installedVersionCode) {
        if (channel.minEngine > installedVersionCode) {
            return Decision.NEEDS_APK;
        }
        if (channel.engine < installedVersionCode) {
            return Decision.APK_IS_NEWER;
        }
        return Decision.APPLY;
    }

    /** What the overlay needs to match the channel. */
    public static final class Plan {
        /** Files to download, in path order. */
        public final List<FileEntry> downloads;
        /** Overlay files to delete: no longer in the channel, the same as the APK's, or about to be replaced. */
        public final List<String> deletes;
        /** The overlay's files that stay as they are. */
        public final Map<String, FileEntry> kept;
        /** The APK's files the channel doesn't have, sorted: the game hides them. */
        public final List<String> removed;
        public final long downloadBytes;

        Plan(List<FileEntry> downloads, List<String> deletes, Map<String, FileEntry> kept, List<String> removed) {
            this.downloads = downloads;
            this.deletes = deletes;
            this.kept = kept;
            this.removed = removed;
            long bytes = 0;
            for (FileEntry entry : downloads) {
                bytes += entry.size;
            }
            this.downloadBytes = bytes;
        }

        public boolean nothingToDownload() {
            return downloads.isEmpty();
        }
    }

    /**
     * Compares the channel with the APK's baseline and the overlay's index. `present` holds the overlay files that are
     * really there with the index's size (the caller checks the disk); an indexed file that isn't is downloaded again.
     */
    public static Plan plan(Manifest channel, Manifest baseline, Map<String, FileEntry> overlay, Set<String> present) {
        List<FileEntry> downloads = new ArrayList<>();
        Set<String> deletes = new TreeSet<>();
        Map<String, FileEntry> kept = new TreeMap<>();
        for (FileEntry wanted : channel.files.values()) {
            FileEntry inOverlay = overlay.get(wanted.path);
            if (wanted.sameContent(baseline.files.get(wanted.path))) {
                if (inOverlay != null) {
                    deletes.add(wanted.path);
                }
            } else if (wanted.sameContent(inOverlay) && present.contains(wanted.path)) {
                kept.put(wanted.path, inOverlay);
            } else {
                if (inOverlay != null) {
                    deletes.add(wanted.path);
                }
                downloads.add(wanted);
            }
        }
        for (String path : overlay.keySet()) {
            if (!channel.files.containsKey(path)) {
                deletes.add(path);
            }
        }
        List<String> removed = new ArrayList<>();
        for (String path : baseline.files.keySet()) {
            if (!channel.files.containsKey(path)) {
                removed.add(path);
            }
        }
        Collections.sort(removed);
        return new Plan(downloads, new ArrayList<>(deletes), kept, removed);
    }

    /**
     * An HTTP status other than 200 from the channel. A 4xx (404: the VM serves no data channel) isn't asked again; a
     * 5xx or a dropped connection is.
     */
    public static final class HttpStatusException extends IOException {
        public final int status;

        public HttpStatusException(String url, int status) {
            super(url + ": HTTP " + status);
            this.status = status;
        }
    }

    /** Whether asking the channel again may help after this failure. */
    public static boolean isWorthRetrying(IOException failure) {
        final int firstServerError = 500;
        return !(failure instanceof HttpStatusException) || ((HttpStatusException) failure).status >= firstServerError;
    }

    /**
     * The channel's manifest, when its signature is the update key's and it is well-formed; throws otherwise, and the
     * caller treats the channel as unavailable: unsigned data is never applied.
     */
    public static Manifest readChannel(byte[] manifest, byte[] signature, PublicKey key)
            throws IOException {
        if (!UpdateCheck.verify(manifest, signature, key)) {
            throw new IOException(MANIFEST + ": the signature doesn't match the update key");
        }
        return parse(manifest, MANIFEST);
    }

    /** The fields of a verified manifest; throws when one is missing or a path is unsafe. */
    public static Manifest parse(byte[] manifest, String name) throws IOException {
        try {
            JSONObject json = new JSONObject(new String(manifest, StandardCharsets.UTF_8));
            String version = json.optString("version", "");
            int engine = json.optInt("engine", 0);
            int minEngine = json.optInt("minEngine", engine);
            return new Manifest(version, engine, minEngine, parseFiles(json.getJSONArray("files"), name));
        } catch (JSONException e) {
            throw new IOException(name + ": " + e.getMessage(), e);
        }
    }

    private static Map<String, FileEntry> parseFiles(JSONArray files, String name) throws IOException, JSONException {
        Map<String, FileEntry> entries = new TreeMap<>();
        for (int i = 0; i < files.length(); ++i) {
            FileEntry entry = parseEntry(files.getJSONObject(i), name);
            entries.put(entry.path, entry);
        }
        return entries;
    }

    private static FileEntry parseEntry(JSONObject json, String name) throws IOException, JSONException {
        String path = json.getString("path");
        long size = json.getLong("size");
        String sha256 = json.getString("sha256").toLowerCase(Locale.ROOT);
        if (!isSafePath(path)) {
            throw new IOException(name + ": unsafe path " + path);
        }
        if (size < 0 || !SHA256_HEX.matcher(sha256).matches()) {
            throw new IOException(name + ": bad size or sha256 for " + path);
        }
        return new FileEntry(path, size, sha256);
    }

    /** The overlay's index (index.json); an unreadable one is an empty overlay, whose files are then all orphans. */
    public static Map<String, FileEntry> parseIndex(byte[] index) {
        try {
            return parse(index, OVERLAY_INDEX).files;
        } catch (IOException e) {
            return new TreeMap<>();
        }
    }

    /** The index of the overlay's files, in the manifest's own format. */
    public static byte[] writeIndex(String version, Map<String, FileEntry> files) {
        try {
            JSONArray entries = new JSONArray();
            for (FileEntry entry : files.values()) {
                entries.put(new JSONObject().put("path", entry.path).put("size", entry.size)
                        .put("sha256", entry.sha256));
            }
            return new JSONObject().put("version", version).put("files", entries).toString()
                    .getBytes(StandardCharsets.UTF_8);
        } catch (JSONException e) {
            throw new IllegalStateException(e);
        }
    }

    /** removed.txt: one path per line, as Content::ParseHiddenPaths reads it. */
    public static byte[] writeRemoved(List<String> removed) {
        StringBuilder text = new StringBuilder();
        for (String path : removed) {
            text.append(path).append('\n');
        }
        return text.toString().getBytes(StandardCharsets.UTF_8);
    }

    /**
     * Whether a manifest path stays inside the overlay: relative, '/' separators, no empty, "." or ".." part, no
     * control character or backslash.
     */
    public static boolean isSafePath(String path) {
        if (path == null || path.isEmpty() || path.startsWith("/") || path.endsWith("/")) {
            return false;
        }
        for (int i = 0; i < path.length(); ++i) {
            char c = path.charAt(i);
            if (c < 0x20 || c == 0x7F || c == '\\' || c == ':') {
                return false;
            }
        }
        for (String part : path.split("/", -1)) {
            if (part.isEmpty() || part.equals(".") || part.equals("..")) {
                return false;
            }
        }
        return true;
    }

    /** A file's address on the channel: files/ and its path, each part percent-encoded (UTF-8). */
    public static String fileUrl(String channel, String path) {
        StringBuilder url = new StringBuilder(UpdateCheck.fileUrl(channel, FILES_FOLDER));
        String[] parts = path.split("/", -1);
        for (int i = 0; i < parts.length; ++i) {
            if (i > 0) {
                url.append('/');
            }
            appendEncoded(url, parts[i]);
        }
        return url.toString();
    }

    private static void appendEncoded(StringBuilder url, String part) {
        for (byte b : part.getBytes(StandardCharsets.UTF_8)) {
            int c = b & 0xFF;
            boolean unreserved = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')
                    || c == '-' || c == '.' || c == '_' || c == '~';
            if (unreserved) {
                url.append((char) c);
            } else {
                url.append('%').append(Character.toUpperCase(Character.forDigit(c >> 4, 16)))
                        .append(Character.toUpperCase(Character.forDigit(c & 0xF, 16)));
            }
        }
    }

    /**
     * The name of a file in staging/: its content and path, so a resumed download continues the same file and a file
     * staged for one version serves the next one that has it too.
     */
    public static String stagedName(FileEntry entry) {
        String pathHash = UpdateCheck.hex(UpdateCheck.newSha256().digest(entry.path.getBytes(StandardCharsets.UTF_8)));
        return entry.sha256 + "-" + pathHash.substring(0, 16);
    }

    /** The name of a file's partial download in staging/. */
    public static String downloadName(FileEntry entry) {
        return stagedName(entry) + ".part";
    }

    /** Whether the free space holds the downloads, with a margin for the index and the game's own files. */
    public static boolean fits(long downloadBytes, long usableBytes) {
        final long marginBytes = 32L * 1024 * 1024;
        return usableBytes >= downloadBytes + marginBytes;
    }
}
