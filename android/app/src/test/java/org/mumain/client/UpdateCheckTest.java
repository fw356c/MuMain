package org.mumain.client;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.assertNull;
import static org.junit.Assert.assertTrue;
import static org.junit.Assert.fail;

import org.junit.Test;

import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.security.KeyPair;
import java.security.KeyPairGenerator;
import java.security.PublicKey;
import java.security.Signature;
import java.security.spec.ECGenParameterSpec;
import java.util.Base64;

/** The update's checks (UpdateCheck), as CI's manifest tool signs android.json (src/updater's contract). */
public class UpdateCheckTest {
    private static final String MANIFEST = "{\"versionCode\":57,\"versionName\":\"0.1.57\",\"apk\":\"MuMain-57.apk\","
            + "\"size\":3,\"sha256\":\"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad\"}";

    private static KeyPair newKeyPair() throws Exception {
        KeyPairGenerator generator = KeyPairGenerator.getInstance("EC");
        generator.initialize(new ECGenParameterSpec("secp256r1"));
        return generator.generateKeyPair();
    }

    private static String pem(PublicKey key) {
        return "-----BEGIN PUBLIC KEY-----\n" + Base64.getMimeEncoder(64, "\n".getBytes(StandardCharsets.US_ASCII))
                .encodeToString(key.getEncoded()) + "\n-----END PUBLIC KEY-----\n";
    }

    /** The .sig file: one line of base64 of the DER signature. */
    private static byte[] sign(KeyPair keys, byte[] data) throws Exception {
        Signature signer = Signature.getInstance("SHA256withECDSA");
        signer.initSign(keys.getPrivate());
        signer.update(data);
        return (Base64.getEncoder().encodeToString(signer.sign()) + "\n").getBytes(StandardCharsets.US_ASCII);
    }

    @Test
    public void readsTheKeyOfAPem() throws Exception {
        KeyPair keys = newKeyPair();
        PublicKey key = UpdateCheck.publicKeyFromPem(pem(keys.getPublic()));
        assertNotNull(key);
        assertEquals(keys.getPublic(), key);
    }

    @Test
    public void hasNoKeyWithoutARealPem() {
        assertNull(UpdateCheck.publicKeyFromPem(""));
        assertNull(UpdateCheck.publicKeyFromPem(null));
        assertNull(UpdateCheck.publicKeyFromPem("PLACEHOLDER: run openssl to make the key"));
        assertNull(UpdateCheck.publicKeyFromPem("-----BEGIN PUBLIC KEY-----\nPLACEHOLDER\n-----END PUBLIC KEY-----"));
        assertNull(UpdateCheck.publicKeyFromPem("-----BEGIN PUBLIC KEY-----\nAAAA\n-----END PUBLIC KEY-----"));
    }

    @Test
    public void verifiesTheSignatureOfTheExactBytes() throws Exception {
        KeyPair keys = newKeyPair();
        byte[] manifest = MANIFEST.getBytes(StandardCharsets.UTF_8);
        byte[] signature = sign(keys, manifest);
        assertTrue(UpdateCheck.verify(manifest, signature, keys.getPublic()));

        byte[] changed = MANIFEST.replace("57,", "58,").getBytes(StandardCharsets.UTF_8);
        assertFalse(UpdateCheck.verify(changed, signature, keys.getPublic()));
        assertFalse(UpdateCheck.verify(manifest, signature, newKeyPair().getPublic()));
        assertFalse(UpdateCheck.verify(manifest, "not base64!".getBytes(StandardCharsets.US_ASCII),
                keys.getPublic()));
        assertFalse(UpdateCheck.verify(manifest, new byte[0], keys.getPublic()));
    }

    /** A key and signature made with openssl, as the owner and CI make them (src/updater's contract). */
    @Test
    public void verifiesASignatureMadeByOpenssl() {
        String pem = "-----BEGIN PUBLIC KEY-----\n"
                + "MFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAELuTM96uLCS7zaCY2KiXjJ7+tRvtX\n"
                + "OnHKisGWEae0riIDhlSBnQyqq5lfZYFaGAAVI6vkEuRUIctWZWThygYbjQ==\n"
                + "-----END PUBLIC KEY-----";
        byte[] signature = ("MEUCIQC42VsX4Y49DfYdSOouO9+gwBP1Ne5vrmAjEOo0wqyq4AIgLJuYT+UYY8FDEqdq9lqOj3qBh4ZLz8z5PI2IlcvN"
                + "/KA=\n").getBytes(StandardCharsets.US_ASCII);
        PublicKey key = UpdateCheck.publicKeyFromPem(pem);
        assertNotNull(key);
        assertTrue(UpdateCheck.verify(MANIFEST.getBytes(StandardCharsets.UTF_8), signature, key));
    }

    @Test
    public void readsTheManifest() throws IOException {
        UpdateCheck.Release release = UpdateCheck.parse(MANIFEST.getBytes(StandardCharsets.UTF_8));
        assertEquals(57, release.versionCode);
        assertEquals("0.1.57", release.versionName);
        assertEquals("MuMain-57.apk", release.apk);
        assertEquals(3, release.size);
    }

    /** The APK provider serves only these names from the download folder. */
    @Test
    public void apkNamesArePlainFileNames() {
        assertTrue(UpdateCheck.isApkName("MuMain-57.apk"));
        assertTrue(UpdateCheck.isApkName("MuMain_0.1.57.apk"));
        assertFalse(UpdateCheck.isApkName(null));
        assertFalse(UpdateCheck.isApkName(""));
        assertFalse(UpdateCheck.isApkName("../MuMain-57.apk"));
        assertFalse(UpdateCheck.isApkName("MuMain..57.apk"));
        assertFalse(UpdateCheck.isApkName("sub/MuMain-57.apk"));
        assertFalse(UpdateCheck.isApkName(".hidden.apk"));
        assertFalse(UpdateCheck.isApkName("MuMain-57.exe"));
    }

    @Test
    public void refusesAnUnsafeManifest() {
        String[] bad = {
            MANIFEST.replace("MuMain-57.apk", "../MuMain-57.apk"),
            MANIFEST.replace("MuMain-57.apk", "sub/MuMain-57.apk"),
            MANIFEST.replace("MuMain-57.apk", "MuMain-57.exe"),
            MANIFEST.replace("\"size\":3", "\"size\":0"),
            MANIFEST.replace("ba7816bf", "zz7816bf"),
            "{\"versionCode\":57}",
            "not json",
        };
        for (String manifest : bad) {
            try {
                UpdateCheck.parse(manifest.getBytes(StandardCharsets.UTF_8));
                fail("accepted " + manifest);
            } catch (IOException expected) {
                // Refused.
            }
        }
    }

    @Test
    public void onlyAHigherVersionCodeUpdates() {
        assertTrue(UpdateCheck.isNewer(58, 57));
        assertFalse(UpdateCheck.isNewer(57, 57));
        assertFalse(UpdateCheck.isNewer(56, 57));
    }

    @Test
    public void anApkIsRequiredOnlyWhenItsNativeCodeIsNewerThanTheInstalledOne() throws Exception {
        UpdateCheck.Release withoutMinimum = UpdateCheck.parse(MANIFEST.getBytes(StandardCharsets.UTF_8));
        assertEquals(0, withoutMinimum.minVersionCode);
        assertTrue("no minVersionCode: every older build needs it", UpdateCheck.isRequired(withoutMinimum, 50));
        assertFalse(UpdateCheck.isRequired(withoutMinimum, 57));

        UpdateCheck.Release release = UpdateCheck.parse(MANIFEST.replace("}", ",\"minVersionCode\":55}")
                .getBytes(StandardCharsets.UTF_8));
        assertEquals(55, release.minVersionCode);
        assertTrue("older than the native code", UpdateCheck.isRequired(release, 54));
        assertFalse("the same native code: the data update suffices", UpdateCheck.isRequired(release, 55));
        assertFalse(UpdateCheck.isRequired(release, 56));
        assertFalse("not newer", UpdateCheck.isRequired(release, 57));
    }

    @Test
    public void checksTheApksSizeAndSha256() throws Exception {
        UpdateCheck.Release release = UpdateCheck.parse(MANIFEST.getBytes(StandardCharsets.UTF_8));
        byte[] apk = "abc".getBytes(StandardCharsets.US_ASCII);
        String sha256 = UpdateCheck.sha256Hex(new ByteArrayInputStream(apk));
        assertEquals("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", sha256);
        assertTrue(UpdateCheck.matches(release, apk.length, sha256));
        assertFalse(UpdateCheck.matches(release, apk.length + 1, sha256));
        String other = UpdateCheck.sha256Hex(new ByteArrayInputStream("abd".getBytes(StandardCharsets.US_ASCII)));
        assertFalse(UpdateCheck.matches(release, apk.length, other));
    }

    @Test
    public void buildsTheChannelsAddresses() {
        assertEquals("http://134.65.226.175:8082/android/android.json",
                UpdateCheck.fileUrl("http://134.65.226.175:8082/android/", UpdateCheck.MANIFEST));
        assertEquals("http://mu.example.org:8082/android/MuMain-57.apk",
                UpdateCheck.fileUrl("http://mu.example.org:8082/android", "MuMain-57.apk"));
    }

    @Test
    public void decodesBase64LikeTheJdk() {
        byte[] bytes = new byte[256];
        for (int i = 0; i < bytes.length; ++i) {
            bytes[i] = (byte) i;
        }
        for (int length = 0; length < 10; ++length) {
            byte[] part = java.util.Arrays.copyOf(bytes, length);
            String text = Base64.getEncoder().encodeToString(part);
            assertEquals(Base64.getEncoder().encodeToString(UpdateCheck.decodeBase64(text)), text);
            assertEquals(text, Base64.getEncoder().encodeToString(
                    UpdateCheck.decodeBase64(text.replace("=", ""))));
        }
        assertEquals(256, UpdateCheck.decodeBase64(Base64.getMimeEncoder().encodeToString(bytes)).length);
    }
}
