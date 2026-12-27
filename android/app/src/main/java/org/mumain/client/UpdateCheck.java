package org.mumain.client;

import org.json.JSONException;
import org.json.JSONObject;

import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.security.GeneralSecurityException;
import java.security.KeyFactory;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.security.PublicKey;
import java.security.Signature;
import java.security.spec.X509EncodedKeySpec;
import java.util.Locale;
import java.util.regex.Pattern;

/**
 * The checks of the mandatory update, without Android's classes so the JVM tests run them (src/test): the channel's
 * file addresses, the public key, the signature of android.json, its fields, the version comparison and the APK's SHA-256.
 * The channel is src/updater's contract: android.json and android.json.sig (base64 of the DER ECDSA P-256 SHA-256
 * signature over the file's exact bytes) at http://&lt;host&gt;:8082/android/, the APK beside them; app/build.gradle
 * puts that folder in BuildConfig.UPDATE_URL.
 */
public final class UpdateCheck {
    public static final String MANIFEST = "android.json";
    public static final String SIGNATURE = "android.json.sig";

    private static final Pattern APK_NAME = Pattern.compile("[A-Za-z0-9_-][A-Za-z0-9._-]*\\.apk");
    private static final Pattern SHA256_HEX = Pattern.compile("[0-9a-f]{64}");

    private UpdateCheck() {
    }

    /** A newer build on the channel: what android.json says. */
    public static final class Release {
        public final int versionCode;
        public final String versionName;
        public final String apk;
        public final long size;
        public final String sha256;
        /**
         * The oldest installed build that doesn't need this APK: its native code reads the data channel's files, which
         * bring the rest (DataUpdate). 0 when android.json doesn't say, so every older build needs it.
         */
        public final int minVersionCode;

        Release(int versionCode, String versionName, String apk, long size, String sha256, int minVersionCode) {
            this.versionCode = versionCode;
            this.versionName = versionName;
            this.apk = apk;
            this.size = size;
            this.sha256 = sha256;
            this.minVersionCode = minVersionCode;
        }
    }

    /** A file of the channel: the folder (ending in '/') and a name. */
    public static String fileUrl(String channel, String name) {
        return channel.endsWith("/") ? channel + name : channel + "/" + name;
    }

    /** The public key of a PEM (SPKI, "BEGIN PUBLIC KEY"), or null when there is none or it is the placeholder. */
    public static PublicKey publicKeyFromPem(String pem) {
        if (pem == null || !pem.contains("-----BEGIN PUBLIC KEY-----") || pem.contains("PLACEHOLDER")) {
            return null;
        }
        int start = pem.indexOf("-----BEGIN PUBLIC KEY-----") + "-----BEGIN PUBLIC KEY-----".length();
        int end = pem.indexOf("-----END PUBLIC KEY-----", start);
        if (end < 0) {
            return null;
        }
        try {
            byte[] der = decodeBase64(pem.substring(start, end));
            return KeyFactory.getInstance("EC").generatePublic(new X509EncodedKeySpec(der));
        } catch (IllegalArgumentException | GeneralSecurityException e) {
            return null;
        }
    }

    /** Whether the signature file (base64 text of the DER signature) signs the manifest's exact bytes. */
    public static boolean verify(byte[] manifest, byte[] signatureFile, PublicKey key) {
        try {
            byte[] der = decodeBase64(new String(signatureFile, StandardCharsets.US_ASCII));
            Signature verifier = Signature.getInstance("SHA256withECDSA");
            verifier.initVerify(key);
            verifier.update(manifest);
            return verifier.verify(der);
        } catch (IllegalArgumentException | GeneralSecurityException e) {
            return false;
        }
    }

    /** The fields of a verified android.json; throws when one is missing or unsafe (an APK name with a path). */
    public static Release parse(byte[] manifest) throws IOException {
        try {
            JSONObject json = new JSONObject(new String(manifest, StandardCharsets.UTF_8));
            int versionCode = json.getInt("versionCode");
            String versionName = json.optString("versionName", String.valueOf(versionCode));
            String apk = json.getString("apk");
            long size = json.getLong("size");
            String sha256 = json.getString("sha256").toLowerCase(Locale.ROOT);
            int minVersionCode = json.optInt("minVersionCode", 0);
            if (!isApkName(apk)) {
                throw new IOException("android.json: unsafe APK name " + apk);
            }
            if (size <= 0 || !SHA256_HEX.matcher(sha256).matches()) {
                throw new IOException("android.json: bad size or sha256");
            }
            return new Release(versionCode, versionName, apk, size, sha256, minVersionCode);
        } catch (JSONException e) {
            throw new IOException("android.json: " + e.getMessage(), e);
        }
    }

    /** Whether the name is a plain APK file name, without a folder or "..": android.json's and the APK provider's check. */
    public static boolean isApkName(String name) {
        return name != null && APK_NAME.matcher(name).matches() && !name.contains("..");
    }

    /** Whether the channel's build replaces the installed one: only a higher version code does. */
    public static boolean isNewer(int channelVersionCode, int installedVersionCode) {
        return channelVersionCode > installedVersionCode;
    }

    /**
     * Whether the installed build must install the channel's APK before the game starts: a newer one whose native code
     * changed since the installed build (minVersionCode above it, or not given). Otherwise the data update suffices.
     */
    public static boolean isRequired(Release release, int installedVersionCode) {
        if (!isNewer(release.versionCode, installedVersionCode)) {
            return false;
        }
        return release.minVersionCode <= 0 || installedVersionCode < release.minVersionCode;
    }

    public static MessageDigest newSha256() {
        try {
            return MessageDigest.getInstance("SHA-256");
        } catch (NoSuchAlgorithmException e) {
            throw new IllegalStateException(e);
        }
    }

    /** The SHA-256 of a stream, lowercase hex. */
    public static String sha256Hex(InputStream in) throws IOException {
        MessageDigest digest = newSha256();
        byte[] buffer = new byte[64 * 1024];
        for (int read = in.read(buffer); read >= 0; read = in.read(buffer)) {
            digest.update(buffer, 0, read);
        }
        return hex(digest.digest());
    }

    public static String hex(byte[] bytes) {
        StringBuilder text = new StringBuilder(bytes.length * 2);
        for (byte b : bytes) {
            text.append(Character.forDigit((b >> 4) & 0xF, 16)).append(Character.forDigit(b & 0xF, 16));
        }
        return text.toString();
    }

    /** Whether a downloaded APK is the one android.json names: its size and SHA-256. */
    public static boolean matches(Release release, long size, String sha256) {
        return size == release.size && release.sha256.equals(sha256);
    }

    /**
     * Standard base64 (RFC 4648, padding optional, whitespace skipped). java.util.Base64 needs API 26 and
     * android.util.Base64 isn't on the JVM of the tests.
     */
    static byte[] decodeBase64(String text) {
        byte[] out = new byte[text.length() * 3 / 4 + 3];
        int length = 0;
        int bits = 0;
        int count = 0;
        boolean padding = false;
        for (int i = 0; i < text.length(); ++i) {
            char c = text.charAt(i);
            int value;
            if (c >= 'A' && c <= 'Z') {
                value = c - 'A';
            } else if (c >= 'a' && c <= 'z') {
                value = c - 'a' + 26;
            } else if (c >= '0' && c <= '9') {
                value = c - '0' + 52;
            } else if (c == '+') {
                value = 62;
            } else if (c == '/') {
                value = 63;
            } else if (c == '=') {
                padding = true;
                continue;
            } else if (Character.isWhitespace(c)) {
                continue;
            } else {
                throw new IllegalArgumentException("not base64: " + c);
            }
            if (padding) {
                throw new IllegalArgumentException("base64 after padding");
            }
            bits = (bits << 6) | value;
            count += 6;
            if (count >= 8) {
                count -= 8;
                out[length++] = (byte) (bits >> count);
                bits &= (1 << count) - 1;
            }
        }
        if (count >= 6) {
            throw new IllegalArgumentException("truncated base64");
        }
        byte[] result = new byte[length];
        System.arraycopy(out, 0, result, 0, length);
        return result;
    }
}
