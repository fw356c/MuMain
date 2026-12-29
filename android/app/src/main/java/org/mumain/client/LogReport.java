package org.mumain.client;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.io.RandomAccessFile;
import java.nio.charset.StandardCharsets;

/**
 * The text file the player sends when something goes wrong: a heading about the phone, then the end of the game's log.
 * One file, whose name says it is the game's, for apps that list files by name. Plain Java, tested without Android.
 */
final class LogReport {
    static final String MIME_TYPE = "text/plain";
    private static final String NAME_START = "MuSkadi-log-";
    private static final String NAME_END = ".txt";
    /** The log's end that is sent: hours of play, and still a small message. */
    static final long LONGEST_LOG_BYTES = 2 * 1024 * 1024;
    private static final int BUFFER_BYTES = 64 * 1024;

    private LogReport() {
    }

    static String fileName(String time) {
        return NAME_START + time + NAME_END;
    }

    static boolean isReportName(String name) {
        return name != null && name.startsWith(NAME_START) && name.endsWith(NAME_END) && name.indexOf('/') < 0
                && name.indexOf('\\') < 0;
    }

    /**
     * Writes the report: the heading and the last LONGEST_LOG_BYTES of the logs, given newest first (the game starts a
     * new file when one is full, so the newest may hold only minutes). The logs that don't exist are left out.
     */
    static void write(File report, String heading, File... logsNewestFirst) throws IOException {
        long[] starts = new long[logsNewestFirst.length];
        long left = LONGEST_LOG_BYTES;
        for (int i = 0; i < logsNewestFirst.length; ++i) {
            long length = logsNewestFirst[i].length();
            starts[i] = Math.max(length - left, 0);
            left -= length - starts[i];
        }
        try (OutputStream out = new FileOutputStream(report)) {
            out.write((heading + "\n").getBytes(StandardCharsets.UTF_8));
            for (int i = logsNewestFirst.length - 1; i >= 0; --i) {
                copyFrom(logsNewestFirst[i], starts[i], out);
            }
        }
    }

    private static void copyFrom(File log, long start, OutputStream out) throws IOException {
        if (log.length() <= start) {
            return;
        }
        try (RandomAccessFile in = new RandomAccessFile(log, "r")) {
            in.seek(start);
            byte[] buffer = new byte[BUFFER_BYTES];
            for (int read = in.read(buffer); read >= 0; read = in.read(buffer)) {
                out.write(buffer, 0, read);
            }
        }
    }
}
