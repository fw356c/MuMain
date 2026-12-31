package org.mumain.client;

import android.security.keystore.KeyGenParameterSpec;
import android.security.keystore.KeyProperties;
import android.util.Log;

import java.io.IOException;
import java.security.GeneralSecurityException;
import java.security.Key;
import java.security.KeyStore;
import java.util.Arrays;

import javax.crypto.Cipher;
import javax.crypto.KeyGenerator;
import javax.crypto.SecretKey;
import javax.crypto.spec.GCMParameterSpec;

/**
 * Encrypts the saved login for this phone. The key is made in the Android Keystore and can't be read out of it, so the
 * game's settings file, which a computer on the USB cable can read, holds a login only this app on this phone opens.
 */
final class LoginKeystore {
    private static final String KEYSTORE = "AndroidKeyStore";
    private static final String KEY_NAME = "saved-login";
    private static final String CIPHER = "AES/GCM/NoPadding";
    private static final int NONCE_BYTES = 12;
    private static final int TAG_BITS = 128;

    private LoginKeystore() {
    }

    /** The nonce, then the encrypted bytes with their tag; null when the phone can't encrypt. */
    static byte[] seal(byte[] plain) {
        try {
            return seal(storedKey(true), plain);
        } catch (GeneralSecurityException | IOException | RuntimeException e) {
            Log.w("MuMain", "The saved login's key can't be used, making another: " + e);
        }
        // A key the phone lost or invalidated: another one, once.
        try {
            KeyStore store = openStore();
            store.deleteEntry(KEY_NAME);
            return seal(storedKey(true), plain);
        } catch (GeneralSecurityException | IOException | RuntimeException e) {
            Log.w("MuMain", "The login can't be saved: " + e);
            return null;
        }
    }

    /** What seal() encrypted; null when it was changed, or encrypted on another phone or installation. */
    static byte[] open(byte[] sealed) {
        try {
            SecretKey key = storedKey(false);
            return key != null ? open(key, sealed) : null;
        } catch (GeneralSecurityException | IOException | RuntimeException e) {
            Log.w("MuMain", "The saved login can't be read: " + e);
            return null;
        }
    }

    static byte[] seal(SecretKey key, byte[] plain) throws GeneralSecurityException {
        Cipher cipher = Cipher.getInstance(CIPHER);
        // The cipher makes the nonce: the Keystore takes none from the app.
        cipher.init(Cipher.ENCRYPT_MODE, key);
        byte[] nonce = cipher.getIV();
        if (nonce == null || nonce.length != NONCE_BYTES) {
            throw new GeneralSecurityException("unexpected nonce");
        }
        byte[] encrypted = cipher.doFinal(plain);
        byte[] sealed = Arrays.copyOf(nonce, NONCE_BYTES + encrypted.length);
        System.arraycopy(encrypted, 0, sealed, NONCE_BYTES, encrypted.length);
        return sealed;
    }

    static byte[] open(SecretKey key, byte[] sealed) throws GeneralSecurityException {
        if (sealed.length < NONCE_BYTES + TAG_BITS / 8) {
            throw new GeneralSecurityException("too short");
        }
        Cipher cipher = Cipher.getInstance(CIPHER);
        cipher.init(Cipher.DECRYPT_MODE, key, new GCMParameterSpec(TAG_BITS, sealed, 0, NONCE_BYTES));
        return cipher.doFinal(sealed, NONCE_BYTES, sealed.length - NONCE_BYTES);
    }

    private static KeyStore openStore() throws GeneralSecurityException, IOException {
        KeyStore store = KeyStore.getInstance(KEYSTORE);
        store.load(null);
        return store;
    }

    private static SecretKey storedKey(boolean create) throws GeneralSecurityException, IOException {
        Key key = openStore().getKey(KEY_NAME, null);
        if (key instanceof SecretKey || !create) {
            return (SecretKey) key;
        }
        KeyGenerator generator = KeyGenerator.getInstance(KeyProperties.KEY_ALGORITHM_AES, KEYSTORE);
        generator.init(new KeyGenParameterSpec.Builder(KEY_NAME,
                KeyProperties.PURPOSE_ENCRYPT | KeyProperties.PURPOSE_DECRYPT)
                .setBlockModes(KeyProperties.BLOCK_MODE_GCM)
                .setEncryptionPaddings(KeyProperties.ENCRYPTION_PADDING_NONE)
                .setKeySize(256)
                .build());
        return generator.generateKey();
    }
}
