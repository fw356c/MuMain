package org.mumain.client;

import android.content.Context;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.ViewGroup;

import org.libsdl.app.SDLActivity;
import org.libsdl.app.SDLSurface;

/**
 * The client's activity: SDL's, which loads libSDL3.so and the game, libmain.so. The network library
 * (libMUniqueClientLibrary.so) is loaded by the game itself. The surface is {@link MuMainSurface}, drawn at a reduced resolution, in
 * {@link MuMainLayout}. Its static methods answer the game (Core/Platform/Android/AndroidScreen.cpp), from the game's
 * thread.
 */
public class MuMainActivity extends SDLActivity {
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

    private static MuMainSurface gameSurface() {
        return mSurface instanceof MuMainSurface ? (MuMainSurface) mSurface : null;
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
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
        setContentView(mLayout);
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
