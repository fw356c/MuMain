package org.mumain.client;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;

import org.junit.After;
import org.junit.Before;
import org.junit.Rule;
import org.junit.Test;
import org.junit.rules.TemporaryFolder;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.security.KeyPair;
import java.security.KeyPairGenerator;
import java.security.spec.ECGenParameterSpec;
import java.util.Arrays;
import java.util.Map;
import java.util.Random;
import java.util.TreeMap;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

/**
 * An APK without the game's data (BuildConfig.DATA_IN_APK false): the packs bring it, a dropped download goes on, and the
 * game is playable only with all the data of the APK's build or a later one.
 */
public class SlimApkTest {
    private static final int INSTALLED = 70;
    private static final int FILE_BYTES = 40000;
    private static final String PACK = "packs/first.zip";

    @Rule
    public TemporaryFolder mTemporary = new TemporaryFolder();

    private KeyPair mKeys;
    private FakeDataChannel mChannel;
    private DataOverlay mOverlay;
    private long mFreeSpace = 1L << 40;

    @Before
    public void setUp() throws Exception {
        KeyPairGenerator generator = KeyPairGenerator.getInstance("EC");
        generator.initialize(new ECGenParameterSpec("secp256r1"));
        mKeys = generator.generateKeyPair();
        mChannel = new FakeDataChannel();
        mOverlay = new DataOverlay(mTemporary.getRoot());
    }

    @After
    public void tearDown() throws Exception {
        mChannel.close();
    }

    /** `count` files that compress to about three quarters. */
    private static Map<String, byte[]> game(int count, int seed) {
        Map<String, byte[]> files = new TreeMap<>();
        for (int i = 0; i < count; ++i) {
            byte[] content = new byte[FILE_BYTES];
            new Random(seed * 1000L + i).nextBytes(content);
            Arrays.fill(content, 0, FILE_BYTES / 4, (byte) 0);
            files.put("Data/World" + i + "/map.bmd", content);
        }
        return files;
    }

    private static byte[] zip(Map<String, byte[]> files) throws IOException {
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        try (ZipOutputStream zip = new ZipOutputStream(bytes)) {
            for (Map.Entry<String, byte[]> file : files.entrySet()) {
                zip.putNextEntry(new ZipEntry(file.getKey()));
                zip.write(file.getValue());
            }
        }
        return bytes.toByteArray();
    }

    private static String sha256(byte[] content) {
        return UpdateCheck.hex(UpdateCheck.newSha256().digest(content));
    }

    /** Serves the files one by one and all in one pack; returns the pack's size. */
    private int serve(int engine, Map<String, byte[]> files) throws Exception {
        byte[] pack = zip(files);
        StringBuilder entries = new StringBuilder();
        for (Map.Entry<String, byte[]> file : files.entrySet()) {
            mChannel.putFile(file.getKey(), file.getValue());
            entries.append(entries.length() > 0 ? "," : "").append("{\"path\":\"").append(file.getKey())
                    .append("\",\"size\":").append(file.getValue().length).append(",\"sha256\":\"")
                    .append(sha256(file.getValue())).append("\",\"pack\":0}");
        }
        mChannel.put(PACK, pack);
        mChannel.putManifest("{\"version\":\"0.1." + engine + "\",\"engine\":" + engine + ",\"minEngine\":" + engine
                + ",\"packs\":[{\"name\":\"first.zip\",\"size\":" + pack.length + ",\"sha256\":\"" + sha256(pack)
                + "\"}],\"files\":[" + entries + "]}", mKeys);
        return pack.length;
    }

    private DataUpdater.Result run(int installed) {
        return new DataUpdater(mOverlay, mChannel.url(), mKeys.getPublic(), DataUpdate.Manifest.empty(), false, installed,
                () -> mFreeSpace, 1).run(true, (filesDone, fileCount, bytesDone, byteCount) -> {
                    assertTrue(bytesDone >= 0 && bytesDone <= byteCount);
                    assertTrue(filesDone <= fileCount);
                });
    }

    private void assertHas(Map<String, byte[]> files) throws IOException {
        for (Map.Entry<String, byte[]> file : files.entrySet()) {
            assertTrue(file.getKey(), Arrays.equals(file.getValue(), Files.readAllBytes(rootFile(file.getKey()))));
        }
    }

    private java.nio.file.Path rootFile(String path) {
        return new File(mOverlay.folder(), "root/" + path).toPath();
    }

    @Test
    public void thePackBringsTheWholeGame() throws Exception {
        Map<String, byte[]> game = game(8, 1);
        int packSize = serve(INSTALLED, game);

        DataUpdater.Result result = run(INSTALLED);

        assertEquals(DataUpdater.Outcome.UP_TO_DATE, result.outcome);
        assertTrue(result.playable);
        assertHas(game);
        assertEquals(1, mChannel.requests(PACK));
        assertEquals(packSize, mChannel.sent(PACK));
        assertEquals(0, mChannel.fileRequests());
        assertFalse(new File(mOverlay.folder(), "staging").exists());
    }

    @Test
    public void theSecondStartDownloadsAndRewritesNothing() throws Exception {
        serve(INSTALLED, game(8, 1));
        run(INSTALLED);
        File index = new File(mOverlay.folder(), "index.json");
        assertTrue(index.setLastModified(1000000));

        DataUpdater.Result result = run(INSTALLED);

        assertEquals(DataUpdater.Outcome.UP_TO_DATE, result.outcome);
        assertTrue(result.playable);
        assertEquals(1000000, index.lastModified());
        assertEquals(1, mChannel.requests(PACK));
    }

    @Test
    public void aConnectionThatKeepsDroppingStillGetsThere() throws Exception {
        Map<String, byte[]> game = game(8, 1);
        int packSize = serve(INSTALLED, game);
        // Many more drops than tries: each one gets a bit further.
        mChannel.cutAfter(PACK, packSize / 20);

        DataUpdater.Result result = run(INSTALLED);

        assertEquals(DataUpdater.Outcome.UP_TO_DATE, result.outcome);
        assertHas(game);
        // No byte was downloaded twice.
        assertEquals(packSize, mChannel.sent(PACK));
    }

    @Test
    public void withoutTheChannelTheGameCannotStartBeforeTheFirstDownload() throws Exception {
        mChannel.fail(DataUpdate.MANIFEST, 404);

        DataUpdater.Result result = run(INSTALLED);

        assertEquals(DataUpdater.Outcome.UNAVAILABLE, result.outcome);
        assertFalse(result.playable);
    }

    @Test
    public void withoutTheChannelTheGameStartsWithTheDataItHas() throws Exception {
        serve(INSTALLED, game(8, 1));
        run(INSTALLED);
        mChannel.fail(DataUpdate.MANIFEST, 404);

        DataUpdater.Result result = run(INSTALLED);

        assertEquals(DataUpdater.Outcome.UNAVAILABLE, result.outcome);
        assertTrue(result.playable);
    }

    @Test
    public void aNewApkKeepsTheDataAndWaitsForItsOwnBuilds() throws Exception {
        Map<String, byte[]> old = game(8, 1);
        serve(INSTALLED, old);
        run(INSTALLED);

        // The new APK, the server still at the old data.
        DataUpdater.Result early = run(INSTALLED + 1);
        assertEquals(DataUpdater.Outcome.NOT_PUBLISHED_YET, early.outcome);
        assertFalse(early.playable);
        assertHas(old);

        // Its data comes: one file changed, one request.
        Map<String, byte[]> next = new TreeMap<>(old);
        next.put("Data/World3/map.bmd", game(4, 2).get("Data/World3/map.bmd"));
        serve(INSTALLED + 1, next);
        DataUpdater.Result result = run(INSTALLED + 1);
        assertEquals(DataUpdater.Outcome.UP_TO_DATE, result.outcome);
        assertTrue(result.playable);
        assertHas(next);
        assertEquals(1, mChannel.requests(PACK));
        assertEquals(1, mChannel.fileRequests());
    }

    @Test
    public void aLostFileAloneIsDownloadedAgain() throws Exception {
        Map<String, byte[]> game = game(8, 1);
        serve(INSTALLED, game);
        run(INSTALLED);
        Files.delete(rootFile("Data/World2/map.bmd"));

        DataUpdater.Result result = run(INSTALLED);

        assertEquals(DataUpdater.Outcome.UP_TO_DATE, result.outcome);
        assertHas(game);
        assertEquals(1, mChannel.requests(PACK));
        assertEquals(1, mChannel.fileRequests());
    }

    @Test
    public void aLostFileWithoutTheChannelKeepsTheGameFromStarting() throws Exception {
        serve(INSTALLED, game(8, 1));
        run(INSTALLED);
        Files.delete(rootFile("Data/World2/map.bmd"));
        mChannel.fail(DataUpdate.MANIFEST, 404);

        assertFalse(run(INSTALLED).playable);
        assertFalse(run(INSTALLED).playable);
        assertTrue(Files.exists(rootFile("Data/World1/map.bmd")));
    }

    @Test
    public void aMissingPackIsMadeUpForByTheFiles() throws Exception {
        Map<String, byte[]> game = game(8, 1);
        serve(INSTALLED, game);
        mChannel.fail(PACK, 404);
        assertEquals(DataUpdater.Outcome.UP_TO_DATE, run(INSTALLED).outcome);
        assertHas(game);
        assertEquals(8, mChannel.fileRequests());
    }

    @Test
    public void aCrowdedServerIsTriedAgainNotLoadedWithTheFiles() throws Exception {
        serve(INSTALLED, game(8, 1));
        mChannel.fail(PACK, 429);

        DataUpdater.Result result = run(INSTALLED);

        assertEquals(DataUpdater.Outcome.DOWNLOAD_FAILED, result.outcome);
        assertFalse(result.playable);
        assertEquals(0, mChannel.fileRequests());
    }

    @Test
    public void theOverlayOfTheBigApkIsNotEnough() throws Exception {
        // What an APK with the data left: an index without "engine", whose files are only the changed ones.
        Map<String, byte[]> game = game(8, 1);
        serve(INSTALLED, game);
        String changed = "Data/World5/map.bmd";
        Files.createDirectories(rootFile(changed).getParent());
        Files.write(rootFile(changed), game.get(changed));
        Files.write(new File(mOverlay.folder(), "index.json").toPath(), ("{\"version\":\"0.1.69\",\"files\":[{\"path\":\""
                + changed + "\",\"size\":" + FILE_BYTES + ",\"sha256\":\"" + sha256(game.get(changed)) + "\"}]}")
                .getBytes(StandardCharsets.UTF_8));
        Files.write(new File(mOverlay.folder(), "removed.txt").toPath(), "Data/World1/map.bmd\n".getBytes(
                StandardCharsets.UTF_8));

        DataUpdater.Result result = run(INSTALLED);

        assertEquals(DataUpdater.Outcome.UP_TO_DATE, result.outcome);
        assertHas(game);
        assertEquals(0, new File(mOverlay.folder(), "removed.txt").length());
    }

    @Test
    public void tooLittleSpaceIsSaidBeforeTheDownload() throws Exception {
        serve(INSTALLED, game(8, 1));
        mFreeSpace = 0;

        DataUpdater.Result result = run(INSTALLED);

        assertEquals(DataUpdater.Outcome.NO_SPACE, result.outcome);
        assertFalse(result.playable);
        assertEquals(0, mChannel.requests(PACK));
    }

    @Test
    public void aBigDownloadAsksFirst() throws Exception {
        mChannel.putManifest("{\"version\":\"0.1.70\",\"engine\":70,\"minEngine\":70,\"files\":[{\"path\":\"Data/a\","
                + "\"size\":600000000,\"sha256\":\"" + sha256(new byte[0]) + "\"}]}", mKeys);

        DataUpdater.Result result = run(INSTALLED);

        assertEquals(DataUpdater.Outcome.ASK_FIRST, result.outcome);
        assertEquals(600000000L, result.downloadBytes);
        assertEquals(0, mChannel.fileRequests());
    }
}
