package org.mumain.client;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;

import org.junit.After;
import org.junit.Before;
import org.junit.Rule;
import org.junit.Test;
import org.junit.rules.TemporaryFolder;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.security.KeyPair;
import java.security.KeyPairGenerator;
import java.security.spec.ECGenParameterSpec;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.TreeMap;

/**
 * The data update's policy (DataUpdater, DataOverlay) against a channel on localhost: mandatory with a signed manifest,
 * never blocking without one, and the active state always one complete version.
 */
public class DataUpdaterTest {
    private static final int INSTALLED = 60;
    private static final long PLENTY_OF_SPACE = 1L << 40;
    private static final long NO_PAUSE = 1;

    @Rule
    public TemporaryFolder mTemporary = new TemporaryFolder();

    private KeyPair mKeys;
    private FakeDataChannel mChannel;
    private DataOverlay mOverlay;
    private DataUpdate.Manifest mBaseline;

    @Before
    public void setUp() throws Exception {
        KeyPairGenerator generator = KeyPairGenerator.getInstance("EC");
        generator.initialize(new ECGenParameterSpec("secp256r1"));
        mKeys = generator.generateKeyPair();
        mChannel = new FakeDataChannel();
        mOverlay = new DataOverlay(mTemporary.getRoot());
        mBaseline = parse(manifestJson("apk", INSTALLED, files(
                "Data/a.txt", "apk-a", "Data/b.txt", "apk-b", "Data/gone.txt", "apk-gone")));
    }

    @After
    public void tearDown() throws Exception {
        mChannel.close();
    }

    private static Map<String, String> files(String... pathsAndContents) {
        Map<String, String> files = new LinkedHashMap<>();
        for (int i = 0; i < pathsAndContents.length; i += 2) {
            files.put(pathsAndContents[i], pathsAndContents[i + 1]);
        }
        return files;
    }

    private static String sha256(String content) {
        return UpdateCheck.hex(UpdateCheck.newSha256().digest(content.getBytes(StandardCharsets.UTF_8)));
    }

    private static String manifestJson(String version, int engine, Map<String, String> files) {
        StringBuilder entries = new StringBuilder();
        for (Map.Entry<String, String> file : files.entrySet()) {
            if (entries.length() > 0) {
                entries.append(',');
            }
            entries.append("{\"path\":\"").append(file.getKey()).append("\",\"size\":")
                    .append(file.getValue().getBytes(StandardCharsets.UTF_8).length).append(",\"sha256\":\"")
                    .append(sha256(file.getValue())).append("\"}");
        }
        return "{\"version\":\"" + version + "\",\"engine\":" + engine + ",\"minEngine\":" + engine + ",\"files\":["
                + entries + "]}";
    }

    private static DataUpdate.Manifest parse(String json) throws IOException {
        return DataUpdate.parse(json.getBytes(StandardCharsets.UTF_8), "manifest");
    }

    /** Serves a signed version of the data: its manifest and every file. */
    private void serve(String version, Map<String, String> files) throws Exception {
        mChannel.putManifest(manifestJson(version, INSTALLED, files), mKeys);
        for (Map.Entry<String, String> file : files.entrySet()) {
            mChannel.putFile(file.getKey(), file.getValue().getBytes(StandardCharsets.UTF_8));
        }
    }

    private static Map<String, String> version1() {
        return files("Data/a.txt", "v1-a", "Data/b.txt", "apk-b", "Data/gone.txt", "apk-gone");
    }

    private static Map<String, String> version2() {
        return files("Data/a.txt", "v2-a", "Data/b.txt", "v2-b", "Data/new.txt", "v2-new");
    }

    private DataUpdater.Result run(String channelUrl) {
        DataUpdater updater = new DataUpdater(mOverlay, channelUrl, mKeys.getPublic(), mBaseline, true, INSTALLED,
                () -> PLENTY_OF_SPACE, NO_PAUSE);
        return updater.run(true, (filesDone, fileCount, bytesDone, byteCount) -> {
        });
    }

    /** The active state at version 1, as a successful earlier update leaves it. */
    private void activateVersion1() throws Exception {
        serve("v1", version1());
        assertEquals(DataUpdater.Outcome.UP_TO_DATE, run(mChannel.url()).outcome);
    }

    private File overlayFile(String name) {
        return new File(mOverlay.folder(), name);
    }

    private String rootFile(String path) throws IOException {
        return new String(Files.readAllBytes(overlayFile("root/" + path).toPath()), StandardCharsets.UTF_8);
    }

    private void assertVersion1IsActive() throws IOException {
        assertEquals("v1", mOverlay.activeVersion());
        assertEquals("v1-a", rootFile("Data/a.txt"));
        assertFalse(overlayFile("root/Data/b.txt").exists());
        assertFalse(overlayFile("root/Data/new.txt").exists());
    }

    private String closedChannelUrl() throws Exception {
        FakeDataChannel closed = new FakeDataChannel();
        String url = closed.url();
        closed.close();
        return url;
    }

    @Test
    public void aCompleteDownloadSwitchesToTheNewVersion() throws Exception {
        activateVersion1();
        serve("v2", version2());

        DataUpdater.Result result = run(mChannel.url());

        assertEquals(DataUpdater.Outcome.UP_TO_DATE, result.outcome);
        assertEquals("v2", mOverlay.activeVersion());
        assertEquals("v2-a", rootFile("Data/a.txt"));
        assertEquals("v2-b", rootFile("Data/b.txt"));
        assertEquals("v2-new", rootFile("Data/new.txt"));
        assertEquals("Data/gone.txt\n", new String(Files.readAllBytes(overlayFile("removed.txt").toPath()),
                StandardCharsets.UTF_8));
        assertFalse(overlayFile("staging").exists());
        assertFalse(overlayFile("next-index.json").exists());
    }

    @Test
    public void aMissingChannelStartsWithTheActiveState() throws Exception {
        activateVersion1();
        mChannel.fail(DataUpdate.MANIFEST, 404);

        assertEquals(DataUpdater.Outcome.UNAVAILABLE, run(mChannel.url()).outcome);
        assertEquals(DataUpdater.Outcome.UNAVAILABLE, run(closedChannelUrl()).outcome);

        assertVersion1IsActive();
        // A 404 isn't asked again; the first run asked once, this one once.
        assertEquals(2, mChannel.requests(DataUpdate.MANIFEST));
    }

    @Test
    public void aServerErrorIsAskedAgainThenCountsAsUnavailable() throws Exception {
        activateVersion1();
        mChannel.fail(DataUpdate.MANIFEST, 503);

        assertEquals(DataUpdater.Outcome.UNAVAILABLE, run(mChannel.url()).outcome);

        assertVersion1IsActive();
        assertEquals(1 + 3, mChannel.requests(DataUpdate.MANIFEST));
    }

    @Test
    public void aWrongSignatureAppliesNothing() throws Exception {
        activateVersion1();
        serve("v2", version2());
        KeyPairGenerator generator = KeyPairGenerator.getInstance("EC");
        generator.initialize(new ECGenParameterSpec("secp256r1"));
        byte[] manifest = manifestJson("v2", INSTALLED, version2()).getBytes(StandardCharsets.UTF_8);
        mChannel.put(DataUpdate.SIGNATURE, FakeDataChannel.sign(generator.generateKeyPair(), manifest));
        int fileRequestsBefore = mChannel.fileRequests();

        assertEquals(DataUpdater.Outcome.UNAVAILABLE, run(mChannel.url()).outcome);

        assertVersion1IsActive();
        assertEquals(fileRequestsBefore, mChannel.fileRequests());
        assertFalse(overlayFile("staging").exists());
    }

    @Test
    public void aBrokenManifestCountsAsUnavailable() throws Exception {
        activateVersion1();
        byte[] broken = "{\"version\":\"v2\"".getBytes(StandardCharsets.UTF_8);
        mChannel.put(DataUpdate.MANIFEST, broken);
        mChannel.put(DataUpdate.SIGNATURE, FakeDataChannel.sign(mKeys, broken));

        assertEquals(DataUpdater.Outcome.UNAVAILABLE, run(mChannel.url()).outcome);

        assertVersion1IsActive();
    }

    @Test
    public void aDownloadCutShortKeepsTheActiveStateAndWhatItStaged() throws Exception {
        activateVersion1();
        serve("v2", version2());
        mChannel.fail("files/Data/new.txt", 500);

        assertEquals(DataUpdater.Outcome.DOWNLOAD_FAILED, run(mChannel.url()).outcome);

        assertVersion1IsActive();
        // The first try and 3 automatic retries, each trying the file 3 times.
        assertEquals(4 * 3, mChannel.requests("files/Data/new.txt"));
        DataUpdate.FileEntry staged = new DataUpdate.FileEntry("Data/b.txt", 4, sha256("v2-b"));
        assertTrue(mOverlay.stagedFile(staged).isFile());
    }

    @Test
    public void partialStagingWithoutTheChannelStartsWithTheActiveState() throws Exception {
        activateVersion1();
        serve("v2", version2());
        mChannel.fail("files/Data/new.txt", 500);
        run(mChannel.url());

        assertEquals(DataUpdater.Outcome.UNAVAILABLE, run(closedChannelUrl()).outcome);

        assertVersion1IsActive();
        assertTrue(overlayFile("staging").isDirectory());
    }

    @Test
    public void partialStagingIsResumedWhenTheChannelIsBack() throws Exception {
        activateVersion1();
        serve("v2", version2());
        mChannel.fail("files/Data/new.txt", 500);
        run(mChannel.url());
        int bRequests = mChannel.requests("files/Data/b.txt");
        // The same version on a channel that serves every file.
        mChannel.close();
        mChannel = new FakeDataChannel();
        serve("v2", version2());

        assertEquals(DataUpdater.Outcome.UP_TO_DATE, run(mChannel.url()).outcome);

        assertEquals("v2", mOverlay.activeVersion());
        assertEquals("v2-new", rootFile("Data/new.txt"));
        assertTrue(bRequests > 0);
        assertEquals(0, mChannel.requests("files/Data/b.txt"));
        assertEquals(1, mChannel.requests("files/Data/new.txt"));
    }

    @Test
    public void aSwitchCutShortIsFinishedWithoutTheChannel() throws Exception {
        activateVersion1();
        serve("v2", version2());
        DataUpdate.Manifest channel = parse(manifestJson("v2", INSTALLED, version2()));
        Map<String, DataUpdate.FileEntry> index = mOverlay.loadIndex();
        DataUpdate.Plan plan = DataUpdate.plan(channel, mBaseline, index, mOverlay.present(index));
        mOverlay.stage(plan, mChannel.url(), (filesDone, fileCount, bytesDone, byteCount) -> {
        });
        Map<String, DataUpdate.FileEntry> next = new TreeMap<>(plan.kept);
        for (DataUpdate.FileEntry entry : plan.downloads) {
            next.put(entry.path, entry);
        }
        Files.write(overlayFile("next-removed.txt").toPath(), DataUpdate.writeRemoved(plan.removed));
        Files.write(overlayFile("next-index.json").toPath(), DataUpdate.writeIndex("v2", INSTALLED, next));
        // The switch moved one file and stopped.
        DataUpdate.FileEntry moved = channel.files.get("Data/a.txt");
        Files.move(mOverlay.stagedFile(moved).toPath(), overlayFile("root/Data/a.txt").toPath(),
                StandardCopyOption.REPLACE_EXISTING);

        assertEquals(DataUpdater.Outcome.UNAVAILABLE, run(closedChannelUrl()).outcome);

        assertEquals("v2", mOverlay.activeVersion());
        assertEquals("v2-a", rootFile("Data/a.txt"));
        assertEquals("v2-b", rootFile("Data/b.txt"));
        assertEquals("v2-new", rootFile("Data/new.txt"));
        assertFalse(overlayFile("next-index.json").exists());
    }

    @Test
    public void aDamagedActiveStateFallsBackToTheApksData() throws Exception {
        activateVersion1();
        assertTrue(overlayFile("root/Data/a.txt").delete());

        assertEquals(DataUpdater.Outcome.UNAVAILABLE, run(closedChannelUrl()).outcome);

        assertFalse(overlayFile("index.json").exists());
        assertEquals("", mOverlay.activeVersion());
    }

    @Test
    public void theFirstUpdatersCutShortDownloadFallsBackToTheApksData() throws Exception {
        activateVersion1();
        assertTrue(overlayFile(DataUpdate.OVERLAY_LEGACY_DOWNLOADS).mkdirs());

        assertEquals(DataUpdater.Outcome.UNAVAILABLE, run(closedChannelUrl()).outcome);

        assertFalse(overlayFile("root").exists());
    }

    @Test
    public void anApkNewerThanTheDataClearsTheOverlay() throws Exception {
        activateVersion1();
        mChannel.putManifest(manifestJson("old", INSTALLED - 1, version2()), mKeys);

        assertEquals(DataUpdater.Outcome.APK_DATA, run(mChannel.url()).outcome);

        assertFalse(mOverlay.folder().exists());
    }

    @Test
    public void dataForANewerApkLeavesTheActiveState() throws Exception {
        activateVersion1();
        mChannel.putManifest(manifestJson("future", INSTALLED + 1, version2()), mKeys);

        assertEquals(DataUpdater.Outcome.NEEDS_APK, run(mChannel.url()).outcome);

        assertVersion1IsActive();
    }

    @Test
    public void tooLittleSpaceLeavesTheActiveState() throws Exception {
        activateVersion1();
        serve("v2", version2());
        DataUpdater updater = new DataUpdater(mOverlay, mChannel.url(), mKeys.getPublic(), mBaseline, true, INSTALLED,
                () -> 0, NO_PAUSE);

        DataUpdater.Result result = updater.run(true, (filesDone, fileCount, bytesDone, byteCount) -> {
        });

        assertEquals(DataUpdater.Outcome.NO_SPACE, result.outcome);
        assertVersion1IsActive();
    }
}
