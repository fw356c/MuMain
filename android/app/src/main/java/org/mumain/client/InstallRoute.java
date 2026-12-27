package org.mumain.client;

import android.content.pm.PackageInstaller;

import java.util.Locale;

/**
 * How the mandatory update installs on this phone, without Android's classes so the JVM tests run it (src/test; the
 * PackageInstaller statuses are compile-time constants). The app first gives the APK to a PackageInstaller session; when
 * the session fails, it opens the APK with Android's own installer app (UpdateActivity, docs/build/android/README.md,
 * "Updates"). Xiaomi's MIUI and HyperOS refuse sessions of ordinary apps ("INSTALL_FAILED_INTERNAL_ERROR: Permission
 * Denied") unless "MIUI optimisation" is off, and they are the phones where a session must not skip the confirmation.
 */
public final class InstallRoute {
    /** Android 12 (S), the first that lets an app update itself without the player's confirmation. */
    static final int FIRST_SDK_WITHOUT_USER_ACTION = 31;

    private static final String[] XIAOMI_MAKERS = {"xiaomi", "redmi", "poco"};

    private InstallRoute() {
    }

    /**
     * Whether the phone runs Xiaomi's system: a MIUI or HyperOS version property (ro.miui.ui.version.name,
     * ro.mi.os.version.name), or a Xiaomi, Redmi or POCO maker or brand. Any argument may be null or empty.
     */
    public static boolean isXiaomiSystem(String manufacturer, String brand, String miuiVersion, String hyperOsVersion) {
        if (!isBlank(miuiVersion) || !isBlank(hyperOsVersion)) {
            return true;
        }
        return isXiaomiMaker(manufacturer) || isXiaomiMaker(brand);
    }

    /** Whether the session asks Android to install without the player's confirmation: Android 12 and later, not on Xiaomi's system. */
    public static boolean asksNoUserAction(int sdk, boolean xiaomiSystem) {
        return sdk >= FIRST_SDK_WITHOUT_USER_ACTION && !xiaomiSystem;
    }

    /**
     * Whether a failed session goes on to Android's installer app by itself. Every failure does but those the installer
     * app would only repeat or the player chose: cancelled (ABORTED), another signing key or an incompatible APK
     * (CONFLICT, INCOMPATIBLE) and a full storage (STORAGE). Those show their reason, with "Instalar pelo instalador
     * do Android" beside "Tentar novamente".
     */
    public static boolean fallsBackAutomatically(int status) {
        switch (status) {
            case PackageInstaller.STATUS_SUCCESS:
            case PackageInstaller.STATUS_PENDING_USER_ACTION:
            case PackageInstaller.STATUS_FAILURE_ABORTED:
            case PackageInstaller.STATUS_FAILURE_CONFLICT:
            case PackageInstaller.STATUS_FAILURE_INCOMPATIBLE:
            case PackageInstaller.STATUS_FAILURE_STORAGE:
                return false;
            default:
                // STATUS_FAILURE (MIUI's "Permission Denied"), BLOCKED, INVALID, TIMEOUT and statuses newer than this code.
                return true;
        }
    }

    private static boolean isXiaomiMaker(String name) {
        if (isBlank(name)) {
            return false;
        }
        String lower = name.trim().toLowerCase(Locale.ROOT);
        for (String maker : XIAOMI_MAKERS) {
            if (lower.equals(maker)) {
                return true;
            }
        }
        return false;
    }

    private static boolean isBlank(String text) {
        return text == null || text.trim().isEmpty();
    }
}
