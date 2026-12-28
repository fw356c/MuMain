package org.mumain.client;

import java.io.IOException;
import java.util.Locale;
import java.util.Map;
import java.util.TreeMap;

/**
 * The sounds and the music, which no build carries: the server's owner puts them on the update server
 * (http://&lt;host&gt;:8082/sounds/, in the data channel's format and signed with the same key), and the app keeps them in
 * an overlay of their own, apart from the data update's. Optional: the game runs without them. They are large, so the
 * player chooses first, and the music is a part of its own. No Android classes, for the JVM tests.
 */
final class SoundPack {
    /** Under the app's files folder; the native side has the same name (Winmain.cpp, AndroidSoundOverlayFolder). */
    static final String OVERLAY_FOLDER = "sound-overlay";
    /** The pack belongs to no APK version: the data updater's version checks don't apply. */
    static final int NO_ENGINE = 0;

    private static final String EFFECTS_FOLDER = "data/sound/";
    private static final String MUSIC_FOLDER = "data/music/";

    /** What the player chose to have on the phone, kept by its name. */
    enum Choice {
        ASK,
        EFFECTS,
        EFFECTS_AND_MUSIC;

        static Choice fromName(String name) {
            for (Choice choice : values()) {
                if (choice.name().equals(name)) {
                    return choice;
                }
            }
            return ASK;
        }
    }

    private SoundPack() {
    }

    /** The baseline to compare with: the APK has no sounds. */
    static DataUpdate.Manifest noBaseline() {
        return new DataUpdate.Manifest("", NO_ENGINE, NO_ENGINE, new TreeMap<>());
    }

    /** The pack's files for the choice; throws when the pack holds anything but sounds and music. */
    static DataUpdate.Manifest select(DataUpdate.Manifest pack, Choice choice) throws IOException {
        Map<String, DataUpdate.FileEntry> files = new TreeMap<>();
        for (DataUpdate.FileEntry entry : pack.files.values()) {
            String path = entry.path.toLowerCase(Locale.ROOT);
            boolean music = path.startsWith(MUSIC_FOLDER);
            if (!music && !path.startsWith(EFFECTS_FOLDER)) {
                throw new IOException("not a sound or music file: " + entry.path);
            }
            if (!music || choice == Choice.EFFECTS_AND_MUSIC) {
                files.put(entry.path, entry);
            }
        }
        return new DataUpdate.Manifest(pack.version, pack.engine, pack.minEngine, files);
    }

    static long bytes(DataUpdate.Manifest pack) {
        long bytes = 0;
        for (DataUpdate.FileEntry entry : pack.files.values()) {
            bytes += entry.size;
        }
        return bytes;
    }
}
