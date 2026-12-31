package org.mumain.client;

import static org.junit.Assert.assertArrayEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertThrows;

import org.junit.Test;

import java.nio.charset.StandardCharsets;
import java.security.GeneralSecurityException;
import java.util.Arrays;

import javax.crypto.KeyGenerator;
import javax.crypto.SecretKey;

public class LoginKeystoreTest {
    private static final byte[] LOGIN = "player-one".getBytes(StandardCharsets.UTF_8);

    private static SecretKey newKey() throws GeneralSecurityException {
        KeyGenerator generator = KeyGenerator.getInstance("AES");
        generator.init(256);
        return generator.generateKey();
    }

    @Test
    public void opensWhatItSealed() throws GeneralSecurityException {
        SecretKey key = newKey();
        assertArrayEquals(LOGIN, LoginKeystore.open(key, LoginKeystore.seal(key, LOGIN)));
    }

    @Test
    public void theSameLoginIsSealedDifferentlyEachTime() throws GeneralSecurityException {
        SecretKey key = newKey();
        assertFalse(Arrays.equals(LoginKeystore.seal(key, LOGIN), LoginKeystore.seal(key, LOGIN)));
    }

    @Test
    public void refusesAnotherPhonesLogin() throws GeneralSecurityException {
        byte[] sealed = LoginKeystore.seal(newKey(), LOGIN);
        SecretKey other = newKey();
        assertThrows(GeneralSecurityException.class, () -> LoginKeystore.open(other, sealed));
    }

    @Test
    public void refusesAChangedOrCutLogin() throws GeneralSecurityException {
        SecretKey key = newKey();
        byte[] sealed = LoginKeystore.seal(key, LOGIN);
        assertThrows(GeneralSecurityException.class, () -> LoginKeystore.open(key, Arrays.copyOf(sealed, 20)));
        sealed[sealed.length - 1] ^= 1;
        assertThrows(GeneralSecurityException.class, () -> LoginKeystore.open(key, sealed));
    }
}
