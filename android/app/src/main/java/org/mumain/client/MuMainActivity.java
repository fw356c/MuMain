package org.mumain.client;

import android.content.ActivityNotFoundException;
import android.content.ClipData;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import android.view.HapticFeedbackConstants;
import android.view.View;
import android.view.ViewGroup;
import android.view.inputmethod.InputMethodManager;
import android.widget.Toast;

import org.libsdl.app.SDLActivity;
import org.libsdl.app.SDLSurface;

import java.io.File;
import java.io.IOException;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;

/**
 * The client's activity: SDL's, which loads libSDL3.so and the game, libmain.so. The network library
 * (libMUniqueClientLibrary.so) is loaded by the game itself. The surface is {@link MuMainSurface}, drawn at a reduced resolution, in
 * {@link MuMainLayout}. Its static methods answer the game (Core/Platform/Android/AndroidScreen.cpp), from the game's
 * thread. {@link UpdateActivity} opens it once the app is up to date.
 */
public class MuMainActivity extends SDLActivity {
    /** How long the opening picture may stay without the game drawing. */
    private static final long SPLASH_LONGEST_MILLISECONDS = 60000;
    private static View sSplash;
    /** Whether the game's activity exists: UpdateActivity then brings it back instead of checking again. */
    private static boolean sRunning;

    public static boolean isRunning() {
        return sRunning;
    }

    /** The player's image quality: 0 for Automatic, or a percentage of the screen. */
    public static int getRenderResolution() {
        MuMainSurface surface = gameSurface();
        return surface != null ? surface.renderResolution() : 0;
    }

    /** Saves the image quality and resizes the surface to it, on the UI thread; the game follows the new size. */
    public static void setRenderResolution(final int choice) {
        new Handler(Looper.getMainLooper()).post(new Runnable() {
            @Override
            public void run() {
                MuMainSurface surface = gameSurface();
                if (surface != null) {
                    surface.applyRenderResolution(choice);
                }
            }
        });
    }

    /** The screen's short side in inches, 0 when unknown: the game sizes its interface for fingers from it. */
    public static float getScreenShortSideInches() {
        MuMainSurface surface = gameSurface();
        return surface != null ? surface.screenShortSideInches() : 0.0f;
    }

    /** The app's version, such as 0.1.70, which the login screen shows. */
    public static String getAppVersion() {
        return BuildConfig.VERSION_NAME;
    }

    /** Encrypts a saved login for this phone, null when it can't. Called from the game's thread. */
    public static byte[] sealLogin(byte[] plain) {
        return LoginKeystore.seal(plain);
    }

    /** The login sealLogin() encrypted, null when this phone can't open it. Called from the game's thread. */
    public static byte[] openLogin(byte[] sealed) {
        return LoginKeystore.open(sealed);
    }

    /** The phone's own tick for a touch, which its settings turn off. Called from the game's thread. */
    public static void tapFeedback() {
        new Handler(Looper.getMainLooper()).post(new Runnable() {
            @Override
            public void run() {
                MuMainSurface surface = gameSurface();
                if (surface != null) {
                    surface.performHapticFeedback(HapticFeedbackConstants.LONG_PRESS);
                }
            }
        });
    }

    /**
     * Gives the open keyboard another type (android.text.InputType) and the area of the field it types in now: SDL's
     * view takes the type, but Android asks for it only as the keyboard starts. Called from the game's thread.
     */
    public static void retypeKeyboard(int inputType, int x, int y, int width, int height) {
        if (mSingleton == null || !showTextInput(inputType, x, y, width, height)) {
            return;
        }
        // After the task above, which the same thread runs.
        new Handler(Looper.getMainLooper()).post(() -> {
            if (mSingleton != null && mTextEdit != null) {
                InputMethodManager keyboard =
                        (InputMethodManager) mSingleton.getSystemService(Context.INPUT_METHOD_SERVICE);
                keyboard.restartInput(mTextEdit);
            }
        });
    }

    /**
     * Sends the game's log: opens Android's share list with it as one text file. Called from the game's thread, which
     * has written the log out; logFolder is where it is (MuError.log, and MuError.1.log when it got full).
     */
    public static void sendLog(final String logFolder) {
        new Handler(Looper.getMainLooper()).post(() -> {
            if (mSingleton instanceof MuMainActivity) {
                ((MuMainActivity) mSingleton).shareLog(new File(logFolder));
            }
        });
    }

    private void shareLog(File logFolder) {
        File folder = LogProvider.logFolder(getCacheDir());
        File[] earlier = folder.listFiles();
        if (earlier != null) {
            for (File report : earlier) {
                report.delete();
            }
        }
        Date now = new Date();
        File report = new File(folder, LogReport.fileName(new SimpleDateFormat("dd-MM-HH'h'mm", Locale.ROOT).format(now)));
        String heading = getString(R.string.app_name) + " " + BuildConfig.VERSION_NAME + " (" + BuildConfig.VERSION_CODE
                + "), " + Build.MANUFACTURER + " " + Build.MODEL + ", Android " + Build.VERSION.RELEASE + ", "
                + new SimpleDateFormat("yyyy-MM-dd HH:mm:ss Z", Locale.ROOT).format(now);
        try {
            LogReport.write(report, heading, new File(logFolder, "MuError.log"), new File(logFolder, "MuError.1.log"));
            Uri uri = LogProvider.uriFor(getPackageName(), report);
            Intent send = new Intent(Intent.ACTION_SEND).setType(LogReport.MIME_TYPE)
                    .putExtra(Intent.EXTRA_STREAM, uri).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            // The share list passes the grant on to the app chosen from the clip data.
            send.setClipData(ClipData.newRawUri(report.getName(), uri));
            startActivity(Intent.createChooser(send, getString(R.string.send_log)));
        } catch (IOException | ActivityNotFoundException e) {
            Log.w("MuMain", "The log can't be sent: " + e);
            Toast.makeText(this, R.string.send_log_failed, Toast.LENGTH_LONG).show();
        }
    }

    private static MuMainSurface gameSurface() {
        return mSurface instanceof MuMainSurface ? (MuMainSurface) mSurface : null;
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        sRunning = true;
        // SDL's own layout, before the window shows it: the surface moves to one that places the keyboard's view in the
        // view's pixels. SDL keeps no other reference to the layout it made. When its libraries failed to load, SDL
        // made no surface and shows its error instead.
        if (mBrokenLibraries || !(mSurface instanceof MuMainSurface) || mSurface.getParent() != mLayout) {
            return;
        }
        mLayout.removeView(mSurface);
        mLayout = new MuMainLayout(this, (MuMainSurface) mSurface);
        mLayout.addView(mSurface, new ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT));
        // The opening picture over the surface, which shows black until the game's first frame (hideSplash).
        sSplash = new View(this);
        sSplash.setBackgroundResource(R.drawable.splash);
        mLayout.addView(sSplash, new ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT));
        ((MuMainLayout) mLayout).setSplash(sSplash);
        // Should the game never draw (an error message instead), the picture doesn't stay for good.
        sSplash.postDelayed(MuMainActivity::removeSplash, SPLASH_LONGEST_MILLISECONDS);
        setContentView(mLayout);
    }

    /** The game drew its first frame: the opening picture fades out. Called from the game's thread. */
    public static void hideSplash() {
        new Handler(Looper.getMainLooper()).post(new Runnable() {
            @Override
            public void run() {
                if (sSplash != null) {
                    sSplash.animate().alpha(0.0f).setDuration(250).withEndAction(MuMainActivity::removeSplash);
                }
            }
        });
    }

    private static void removeSplash() {
        if (sSplash != null && sSplash.getParent() instanceof ViewGroup) {
            ((ViewGroup) sSplash.getParent()).removeView(sSplash);
        }
        sSplash = null;
    }

    @Override
    protected void onDestroy() {
        sRunning = false;
        super.onDestroy();
    }

    @Override
    protected SDLSurface createSDLSurface(Context context) {
        return new MuMainSurface(context);
    }

    @Override
    protected String[] getLibraries() {
        return new String[] {"SDL3", "main"};
    }
}
