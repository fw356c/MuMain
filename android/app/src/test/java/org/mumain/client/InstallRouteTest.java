package org.mumain.client;

import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;

import android.content.pm.PackageInstaller;

import org.junit.Test;

/** How the update installs (InstallRoute): Xiaomi's system, the unattended session, the fallback to the installer app. */
public class InstallRouteTest {
    private static final int ANDROID_10 = 29;
    private static final int ANDROID_11 = 30;
    private static final int ANDROID_12 = 31;
    private static final int ANDROID_14 = 34;
    /** PackageInstaller.STATUS_FAILURE_TIMEOUT, Android 14's; newer than compileSdk's constants may be. */
    private static final int STATUS_FAILURE_TIMEOUT = 8;
    private static final int STATUS_UNKNOWN_TO_THIS_CODE = 42;

    @Test
    public void miuiOrHyperOsPropertyIsXiaomi() {
        assertTrue(InstallRoute.isXiaomiSystem("Other", "Other", "V125", null));
        assertTrue(InstallRoute.isXiaomiSystem("Other", "Other", "", "OS1.0"));
    }

    @Test
    public void xiaomiRedmiAndPocoMakersAreXiaomi() {
        assertTrue(InstallRoute.isXiaomiSystem("Xiaomi", "Xiaomi", null, null)); // Mi 9T
        assertTrue(InstallRoute.isXiaomiSystem("Xiaomi", "Redmi", null, null));
        assertTrue(InstallRoute.isXiaomiSystem("unknown", "POCO", null, null));
        assertTrue(InstallRoute.isXiaomiSystem(" redmi ", null, null, null));
    }

    @Test
    public void otherPhonesAreNotXiaomi() {
        assertFalse(InstallRoute.isXiaomiSystem("samsung", "samsung", "", ""));
        assertFalse(InstallRoute.isXiaomiSystem("Google", "google", null, null));
        assertFalse(InstallRoute.isXiaomiSystem("Xiaomini", "Pocophone2", " ", null));
        assertFalse(InstallRoute.isXiaomiSystem(null, null, null, null));
    }

    @Test
    public void unattendedSessionOnlyFromAndroid12AndNotOnXiaomi() {
        assertFalse(InstallRoute.asksNoUserAction(ANDROID_10, false));
        assertFalse(InstallRoute.asksNoUserAction(ANDROID_11, false));
        assertTrue(InstallRoute.asksNoUserAction(ANDROID_12, false));
        assertTrue(InstallRoute.asksNoUserAction(ANDROID_14, false));
        assertFalse(InstallRoute.asksNoUserAction(ANDROID_12, true));
        assertFalse(InstallRoute.asksNoUserAction(ANDROID_14, true));
    }

    @Test
    public void refusedSessionsGoOnToTheInstallerApp() {
        // MIUI's "INSTALL_FAILED_INTERNAL_ERROR: Permission Denied" arrives as STATUS_FAILURE.
        assertTrue(InstallRoute.fallsBackAutomatically(PackageInstaller.STATUS_FAILURE));
        assertTrue(InstallRoute.fallsBackAutomatically(PackageInstaller.STATUS_FAILURE_BLOCKED));
        assertTrue(InstallRoute.fallsBackAutomatically(PackageInstaller.STATUS_FAILURE_INVALID));
        assertTrue(InstallRoute.fallsBackAutomatically(STATUS_FAILURE_TIMEOUT));
        assertTrue(InstallRoute.fallsBackAutomatically(STATUS_UNKNOWN_TO_THIS_CODE));
    }

    @Test
    public void successWaitingCancelledOtherKeyAndFullStorageStay() {
        assertFalse(InstallRoute.fallsBackAutomatically(PackageInstaller.STATUS_SUCCESS));
        assertFalse(InstallRoute.fallsBackAutomatically(PackageInstaller.STATUS_PENDING_USER_ACTION));
        assertFalse(InstallRoute.fallsBackAutomatically(PackageInstaller.STATUS_FAILURE_ABORTED));
        assertFalse(InstallRoute.fallsBackAutomatically(PackageInstaller.STATUS_FAILURE_CONFLICT));
        assertFalse(InstallRoute.fallsBackAutomatically(PackageInstaller.STATUS_FAILURE_INCOMPATIBLE));
        assertFalse(InstallRoute.fallsBackAutomatically(PackageInstaller.STATUS_FAILURE_STORAGE));
    }
}
