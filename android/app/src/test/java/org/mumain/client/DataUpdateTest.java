package org.mumain.client;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;
import static org.junit.Assert.fail;

import org.junit.Test;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;

/** The data update's decisions (DataUpdate): the channel against the APK's baseline and the overlay. */
public class DataUpdateTest {
    private static final String A = "1111111111111111111111111111111111111111111111111111111111111111";
    private static final String B = "2222222222222222222222222222222222222222222222222222222222222222";
    private static final String C = "3333333333333333333333333333333333333333333333333333333333333333";

    private static String entry(String path, long size, String sha256) {
        return "{\"path\":\"" + path + "\",\"size\":" + size + ",\"sha256\":\"" + sha256 + "\"}";
    }

    private static DataUpdate.Manifest manifest(int engine, int minEngine, String... entries) throws IOException {
        String json = "{\"version\":\"0.1." + engine + "\",\"engine\":" + engine + ",\"minEngine\":" + minEngine
                + ",\"files\":[" + String.join(",", entries) + "]}";
        return DataUpdate.parse(json.getBytes(StandardCharsets.UTF_8), "manifest.json");
    }

    private static Set<String> present(Map<String, DataUpdate.FileEntry> overlay) {
        return new HashSet<>(overlay.keySet());
    }

    private static List<String> paths(List<DataUpdate.FileEntry> entries) {
        List<String> paths = new ArrayList<>();
        for (DataUpdate.FileEntry entry : entries) {
            paths.add(entry.path);
        }
        return paths;
    }

    @Test
    public void downloadsOnlyWhatDiffersFromTheApk() throws Exception {
        DataUpdate.Manifest baseline = manifest(60, 60, entry("Data/a.json", 1, A), entry("Data/b.json", 1, B));
        DataUpdate.Manifest channel = manifest(61, 60, entry("Data/a.json", 1, A), entry("Data/b.json", 2, C),
                entry("Data/new file.rml", 5, C));
        Map<String, DataUpdate.FileEntry> overlay = Collections.emptyMap();

        DataUpdate.Plan plan = DataUpdate.plan(channel, baseline, overlay, present(overlay));

        assertEquals(Arrays.asList("Data/b.json", "Data/new file.rml"), paths(plan.downloads));
        assertEquals(7, plan.downloadBytes);
        assertTrue(plan.deletes.isEmpty());
        assertTrue(plan.removed.isEmpty());
    }

    @Test
    public void keepsTheOverlaysCurrentFilesAndReplacesStaleOnes() throws Exception {
        DataUpdate.Manifest baseline = manifest(60, 60, entry("Data/a.json", 1, A));
        DataUpdate.Manifest channel = manifest(62, 60, entry("Data/a.json", 2, B), entry("Data/c.json", 3, C));
        Map<String, DataUpdate.FileEntry> overlay = DataUpdate.parseIndex(DataUpdate.writeIndex("0.1.61", 61,
                manifest(61, 60, entry("Data/a.json", 2, B), entry("Data/c.json", 3, A)).files)).files;

        DataUpdate.Plan plan = DataUpdate.plan(channel, baseline, overlay, present(overlay));

        assertEquals(Collections.singletonList("Data/c.json"), paths(plan.downloads));
        assertEquals(Collections.singletonList("Data/c.json"), plan.deletes);
        assertEquals(Collections.singleton("Data/a.json"), plan.kept.keySet());
    }

    @Test
    public void downloadsAgainAnIndexedFileThatIsMissing() throws Exception {
        DataUpdate.Manifest baseline = manifest(60, 60);
        DataUpdate.Manifest channel = manifest(61, 60, entry("Data/a.json", 2, B));
        Map<String, DataUpdate.FileEntry> overlay = channel.files;

        DataUpdate.Plan plan = DataUpdate.plan(channel, baseline, overlay, Collections.emptySet());

        assertEquals(Collections.singletonList("Data/a.json"), paths(plan.downloads));
    }

    @Test
    public void deletesOverlayFilesTheApkHasOrTheChannelDropped() throws Exception {
        DataUpdate.Manifest baseline = manifest(61, 61, entry("Data/a.json", 1, A), entry("Data/gone.json", 1, B));
        DataUpdate.Manifest channel = manifest(61, 61, entry("Data/a.json", 1, A));
        Map<String, DataUpdate.FileEntry> overlay =
                manifest(60, 60, entry("Data/a.json", 2, B), entry("Data/old.json", 1, C)).files;

        DataUpdate.Plan plan = DataUpdate.plan(channel, baseline, overlay, present(overlay));

        assertTrue(plan.nothingToDownload());
        assertEquals(Arrays.asList("Data/a.json", "Data/old.json"), plan.deletes);
        assertEquals(Collections.singletonList("Data/gone.json"), plan.removed);
        assertEquals("Data/gone.json\n", new String(DataUpdate.writeRemoved(plan.removed), StandardCharsets.UTF_8));
    }

    @Test
    public void decidesByTheApksVersionCode() throws Exception {
        DataUpdate.Manifest channel = manifest(70, 65);
        assertEquals(DataUpdate.Decision.NEEDS_APK, DataUpdate.decide(channel, 64));
        assertEquals(DataUpdate.Decision.APPLY, DataUpdate.decide(channel, 65));
        assertEquals(DataUpdate.Decision.APPLY, DataUpdate.decide(channel, 70));
        assertEquals(DataUpdate.Decision.APK_IS_NEWER, DataUpdate.decide(channel, 71));
    }

    @Test
    public void refusesUnsafePaths() {
        assertTrue(DataUpdate.isSafePath("Data/Interface/a b.rml"));
        for (String path : new String[] {"", "/etc/passwd", "../x", "Data/../../x", "Data//a", "Data/./a", "Data\\a",
                "C:/x", "Data/", "a\nb"}) {
            assertFalse(path, DataUpdate.isSafePath(path));
            try {
                manifest(1, 1, entry(path.replace("\\", "\\\\").replace("\n", "\\n"), 1, A));
                fail("accepted " + path);
            } catch (IOException expected) {
                // Refused.
            }
        }
    }

    @Test
    public void encodesEachPartOfAFilesAddress() {
        assertEquals("http://h:8082/android-data/files/Data/a%20b%2Bc/%C3%A9.json",
                DataUpdate.fileUrl("http://h:8082/android-data/", "Data/a b+c/\u00e9.json"));
    }

    @Test
    public void namesPartialDownloadsByContentAndPath() {
        DataUpdate.FileEntry first = new DataUpdate.FileEntry("Data/a.json", 1, A);
        DataUpdate.FileEntry samePathOtherContent = new DataUpdate.FileEntry("Data/a.json", 1, B);
        DataUpdate.FileEntry sameContentOtherPath = new DataUpdate.FileEntry("Data/b.json", 1, A);
        assertFalse(DataUpdate.downloadName(first).equals(DataUpdate.downloadName(samePathOtherContent)));
        assertFalse(DataUpdate.downloadName(first).equals(DataUpdate.downloadName(sameContentOtherPath)));
        assertTrue(DataUpdate.downloadName(first).endsWith(".part"));
    }

    @Test
    public void checksTheFreeSpaceWithAMargin() {
        assertTrue(DataUpdate.fits(0, 64L * 1024 * 1024));
        assertFalse(DataUpdate.fits(100L * 1024 * 1024, 120L * 1024 * 1024));
    }

    @Test
    public void anUnreadableIndexIsAnEmptyOverlay() {
        assertTrue(DataUpdate.parseIndex("not json".getBytes(StandardCharsets.UTF_8)).files.isEmpty());
    }
}
