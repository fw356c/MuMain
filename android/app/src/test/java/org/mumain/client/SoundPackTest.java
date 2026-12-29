package org.mumain.client;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertThrows;
import static org.junit.Assert.assertTrue;

import org.junit.After;
import org.junit.Before;
import org.junit.Rule;
import org.junit.Test;
import org.junit.rules.TemporaryFolder;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.security.KeyPair;
import java.security.KeyPairGenerator;
import java.security.spec.ECGenParameterSpec;

/** The sound pack from a channel on localhost: the player's choice, and an overlay apart from the data update's. */
public class SoundPackTest {
    private static final String EFFECT = "Data/Sound/a\uCFE4\uB454.wav";
    private static final String MUSIC = "Data/Music/MuTheme.mp3";

    @Rule
    public TemporaryFolder mTemporary = new TemporaryFolder();

    private KeyPair mKeys;
    private FakeDataChannel mChannel;
    private DataOverlay mOverlay;
    private DataUpdater mUpdater;

    @Before
    public void setUp() throws Exception {
        KeyPairGenerator generator = KeyPairGenerator.getInstance("EC");
        generator.initialize(new ECGenParameterSpec("secp256r1"));
        mKeys = generator.generateKeyPair();
        mChannel = new FakeDataChannel();
        mOverlay = new DataOverlay(mTemporary.getRoot(), SoundPack.OVERLAY_FOLDER);
        mUpdater = new DataUpdater(mOverlay, mChannel.url(), mKeys.getPublic(), SoundPack.noBaseline(), true,
                SoundPack.NO_ENGINE, () -> 1L << 40, 1);
    }

    @After
    public void tearDown() throws Exception {
        mChannel.close();
    }

    private void serve(String... paths) throws Exception {
        StringBuilder files = new StringBuilder();
        for (String path : paths) {
            byte[] content = path.getBytes(StandardCharsets.UTF_8);
            files.append(files.length() > 0 ? "," : "").append("{\"path\":\"").append(path).append("\",\"size\":")
                    .append(content.length).append(",\"sha256\":\"")
                    .append(UpdateCheck.hex(UpdateCheck.newSha256().digest(content))).append("\"}");
            mChannel.putFile(path, content);
        }
        // The pack's manifest names no engine (scripts/publish-sounds.ps1).
        mChannel.putManifest("{\"version\":\"1\",\"launch\":\"Main.exe\",\"files\":[" + files + "]}", mKeys);
    }

    private DataUpdater.Outcome download(SoundPack.Choice choice) throws IOException {
        mOverlay.recover(true);
        return mUpdater.apply(SoundPack.select(mUpdater.fetchManifest(), choice), false,
                (filesDone, fileCount, bytesDone, byteCount) -> {
                }).outcome;
    }

    private boolean has(String path) {
        return new File(mTemporary.getRoot(), "sound-overlay/root/" + path).isFile();
    }

    @Test
    public void theMusicComesOnlyWhenChosen() throws Exception {
        serve(EFFECT, MUSIC);

        assertEquals(DataUpdater.Outcome.UP_TO_DATE, download(SoundPack.Choice.EFFECTS));
        assertTrue(has(EFFECT));
        assertFalse(has(MUSIC));

        assertEquals(DataUpdater.Outcome.UP_TO_DATE, download(SoundPack.Choice.EFFECTS_AND_MUSIC));
        assertTrue(has(MUSIC));
        assertEquals(2, mChannel.fileRequests());
    }

    @Test
    public void theDataUpdateAndTheSoundsDontTouchEachOther() throws Exception {
        serve(EFFECT);
        download(SoundPack.Choice.EFFECTS);

        DataOverlay data = new DataOverlay(mTemporary.getRoot());
        data.recover(true);
        data.clear();

        assertTrue(has(EFFECT));
    }

    @Test
    public void refusesAPackWithOtherFiles() throws Exception {
        serve(EFFECT, "Data/Local/Item.bmd");

        assertThrows(IOException.class, () -> download(SoundPack.Choice.EFFECTS_AND_MUSIC));
        assertFalse(has(EFFECT));
    }

    @Test
    public void anUnknownKeptChoiceIsAskedAgain() {
        assertEquals(SoundPack.Choice.ASK, SoundPack.Choice.fromName(""));
        assertEquals(SoundPack.Choice.EFFECTS, SoundPack.Choice.fromName("EFFECTS"));
    }
}
