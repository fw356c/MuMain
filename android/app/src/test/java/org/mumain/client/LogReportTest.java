package org.mumain.client;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;

import org.junit.Rule;
import org.junit.Test;
import org.junit.rules.TemporaryFolder;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.Arrays;

public class LogReportTest {
    @Rule
    public TemporaryFolder mTemporary = new TemporaryFolder();

    private File file(String name, byte[] content) throws IOException {
        File file = new File(mTemporary.getRoot(), name);
        Files.write(file.toPath(), content);
        return file;
    }

    private String report(File... logs) throws IOException {
        File report = new File(mTemporary.getRoot(), LogReport.fileName("29-12-20h15"));
        LogReport.write(report, "Poco X8", logs);
        return new String(Files.readAllBytes(report.toPath()), StandardCharsets.UTF_8);
    }

    @Test
    public void theOlderLogComesFirst() throws Exception {
        File newest = file("MuError.log", "new\n".getBytes(StandardCharsets.UTF_8));
        File older = file("MuError.1.log", "old\n".getBytes(StandardCharsets.UTF_8));
        assertEquals("Poco X8\nold\nnew\n", report(newest, older));
    }

    @Test
    public void onlyTheEndOfALongLogIsSent() throws Exception {
        byte[] longLog = new byte[(int) LogReport.LONGEST_LOG_BYTES + 100];
        Arrays.fill(longLog, (byte) 'a');
        longLog[longLog.length - 1] = 'z';
        String report = report(file("MuError.log", longLog), file("MuError.1.log", new byte[] {'o'}));
        assertEquals("Poco X8\n".length() + LogReport.LONGEST_LOG_BYTES, report.length());
        assertTrue(report.endsWith("az"));
        assertFalse(report.contains("\no"));
    }

    @Test
    public void aMissingLogLeavesTheHeading() throws Exception {
        File missing = new File(mTemporary.getRoot(), "none.log");
        assertEquals("Poco X8\n", report(missing, missing));
    }

    @Test
    public void onlyReportsAreLent() {
        assertTrue(LogReport.isReportName(LogReport.fileName("29-12-20h15")));
        assertFalse(LogReport.isReportName(null));
        assertFalse(LogReport.isReportName("config.ini"));
        assertFalse(LogReport.isReportName("MuSkadi-log-../../config.txt"));
    }
}
