package org.mumain.client;

import android.content.Context;
import android.graphics.Matrix;
import android.view.MotionEvent;
import android.view.View;

import org.libsdl.app.SDLSurface;

/**
 * SDL's surface, drawn at most {@link #MAXIMUM_HEIGHT} pixels high and stretched to the screen by the display
 * hardware: a phone's screen has more pixels than its GPU fills fast enough for the game. The game sees a window of
 * the surface's size, so touches are moved from the screen's pixels to the surface's.
 */
public class MuMainSurface extends SDLSurface {
    /** The height the game is drawn at, 720p; a screen lower than that is drawn at its own size. */
    static final int MAXIMUM_HEIGHT = 720;

    private final Matrix mScreenToSurface = new Matrix();
    private boolean mScaled;

    public MuMainSurface(Context context) {
        super(context);
    }

    @Override
    protected void onSizeChanged(int width, int height, int oldWidth, int oldHeight) {
        super.onSizeChanged(width, height, oldWidth, oldHeight);
        if (width <= 0 || height <= 0 || height <= MAXIMUM_HEIGHT) {
            mScaled = false;
            getHolder().setSizeFromLayout();
            return;
        }
        int surfaceHeight = MAXIMUM_HEIGHT;
        int surfaceWidth = Math.round(width * (float) surfaceHeight / height);
        mScreenToSurface.setScale((float) surfaceWidth / width, (float) surfaceHeight / height);
        mScaled = true;
        getHolder().setFixedSize(surfaceWidth, surfaceHeight);
    }

    @Override
    public boolean onTouch(View view, MotionEvent event) {
        if (!mScaled) {
            return super.onTouch(view, event);
        }
        MotionEvent scaled = MotionEvent.obtain(event);
        scaled.transform(mScreenToSurface);
        try {
            return super.onTouch(view, scaled);
        } finally {
            scaled.recycle();
        }
    }
}
