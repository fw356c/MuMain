package org.mumain.client;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.Collection;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;

/**
 * A pack of the data channel: a zip of many data files, for the downloads of a whole game. One request brings hundreds
 * of files, a third smaller. Which files a pack holds is in the manifest ("pack" of a file, an index into "packs").
 */
final class DataPack {
    private static final int BUFFER_BYTES = 64 * 1024;

    /** Under packs/ of the channel. */
    final String name;
    final long size;
    final String sha256;

    DataPack(String name, long size, String sha256) {
        this.name = name;
        this.size = size;
        this.sha256 = sha256;
    }

    /** The name of the pack's download in staging/, the same for the next version that has the pack too. */
    String downloadName() {
        return "pack-" + sha256 + ".part";
    }

    /** How files are downloaded: the packs worth their size with the files to take from each, the others one by one. */
    static final class Route {
        final Map<Integer, List<DataUpdate.FileEntry>> packs = new TreeMap<>();
        final List<DataUpdate.FileEntry> singles = new ArrayList<>();
        /** What crosses the network. */
        long bytes;
    }

    /** A pack is worth downloading when it is no bigger than the files needed of it. */
    static Route route(Collection<DataUpdate.FileEntry> files, List<DataPack> packs) {
        Route route = new Route();
        Map<Integer, List<DataUpdate.FileEntry>> byPack = new TreeMap<>();
        for (DataUpdate.FileEntry entry : files) {
            if (entry.pack == DataUpdate.FileEntry.NO_PACK) {
                route.singles.add(entry);
            } else {
                byPack.computeIfAbsent(entry.pack, key -> new ArrayList<>()).add(entry);
            }
        }
        for (Map.Entry<Integer, List<DataUpdate.FileEntry>> wanted : byPack.entrySet()) {
            DataPack pack = packs.get(wanted.getKey());
            if (pack.size <= DataUpdate.bytes(wanted.getValue())) {
                route.packs.put(wanted.getKey(), wanted.getValue());
                route.bytes += pack.size;
            } else {
                route.singles.addAll(wanted.getValue());
            }
        }
        route.bytes += DataUpdate.bytes(route.singles);
        return route;
    }

    /** Where a file of the pack goes: written to `part`, and `done` once it is whole and checked. */
    interface Target {
        File part(DataUpdate.FileEntry entry);

        void done(DataUpdate.FileEntry entry) throws IOException;
    }

    /** Takes the files out of a downloaded pack; throws at the first one that isn't what the manifest says. */
    static void extract(File zip, List<DataUpdate.FileEntry> files, Target target) throws IOException {
        try (ZipFile pack = new ZipFile(zip)) {
            for (DataUpdate.FileEntry entry : files) {
                ZipEntry packed = pack.getEntry(entry.path);
                if (packed == null) {
                    throw new IOException(zip.getName() + " has no " + entry.path);
                }
                try (InputStream in = pack.getInputStream(packed)) {
                    copyChecked(in, target.part(entry), entry);
                }
                target.done(entry);
            }
        }
    }

    private static void copyChecked(InputStream in, File to, DataUpdate.FileEntry entry) throws IOException {
        MessageDigest digest = UpdateCheck.newSha256();
        long size = 0;
        try (OutputStream out = new FileOutputStream(to)) {
            byte[] buffer = new byte[BUFFER_BYTES];
            for (int read = in.read(buffer); read >= 0; read = in.read(buffer)) {
                size += read;
                if (size > entry.size) {
                    break;
                }
                digest.update(buffer, 0, read);
                out.write(buffer, 0, read);
            }
        }
        if (size != entry.size || !UpdateCheck.hex(digest.digest()).equals(entry.sha256)) {
            throw new IOException(entry.path + " in the pack isn't the manifest's");
        }
    }
}
