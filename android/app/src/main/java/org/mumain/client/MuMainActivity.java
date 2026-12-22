package org.mumain.client;

import android.content.Context;
import android.os.Bundle;
import android.view.ViewGroup;

import org.libsdl.app.SDLActivity;
import org.libsdl.app.SDLSurface;

/**
 * The client's activity: SDL's, which loads libSDL3.so and the game, libmain.so. The network library
 * (libMUniqueClientLibrary.so) is loaded by the game itself. The surface is {@link MuMainSurface}, drawn at a reduced resolution, in
 * {@link MuMainLayout}.
 */
public class MuMainActivity extends SDLActivity {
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
