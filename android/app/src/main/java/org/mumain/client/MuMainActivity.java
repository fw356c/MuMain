package org.mumain.client;

import android.content.Context;

import org.libsdl.app.SDLActivity;
import org.libsdl.app.SDLSurface;

/**
 * The client's activity: SDL's, which loads libSDL3.so and the game, libmain.so. The network library
 * (libMUniqueClientLibrary.so) is loaded by the game itself. The surface is {@link MuMainSurface}, drawn at 540p.
 */
public class MuMainActivity extends SDLActivity {
    @Override
    protected SDLSurface createSDLSurface(Context context) {
        return new MuMainSurface(context);
    }

    @Override
    protected String[] getLibraries() {
        return new String[] {"SDL3", "main"};
    }
}
