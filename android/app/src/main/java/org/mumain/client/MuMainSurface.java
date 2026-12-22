package org.mumain.client;

import android.content.Context;
import android.graphics.Matrix;
import android.util.DisplayMetrics;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;

import org.libsdl.app.SDLSurface;

/**
 * SDL's surface, drawn at most {@link #MAXIMUM_HEIGHT} pixels high and stretched to the screen by the display
 * hardware: a phone's screen has more pixels than its GPU fills fast enough for the game. The game sees a window of
 * the surface's size, so touches are moved from the screen's pixels to the surface's.
 */
public class MuMainSurface extends SDLSurface {
    /** The height the game is drawn at, 540p; a screen lower than that is drawn at its own size. */
    static final int MAXIMUM_HEIGHT = 540;

    private final Matrix mScreenToSurface = new Matrix();
    private boolean mScaled;
    private int mSurfaceWidth;
    private int mSurfaceHeight;

    public MuMainSurface(Context context) {
        super(context);
        // The surface takes its size once, from the screen in landscape, before Android creates it. Set from the
        // view's size, it was created at the screen's size and replaced whenever the view resized (the keyboard),
        // and the game drew into a corner of the other one.
        DisplayMetrics screen = new DisplayMetrics();
        ((WindowManager) context.getSystemService(Context.WINDOW_SERVICE)).getDefaultDisplay().getRealMetrics(screen);
        int width = Math.max(screen.widthPixels, screen.heightPixels);
        int height = Math.min(screen.widthPixels, screen.heightPixels);
        if (height > MAXIMUM_HEIGHT) {
            mSurfaceHeight = MAXIMUM_HEIGHT;
            mSurfaceWidth = Math.round(width * (float) MAXIMUM_HEIGHT / height);
            getHolder().setFixedSize(mSurfaceWidth, mSurfaceHeight);
        }
    }

    @Override
    protected void onSizeChanged(int width, int height, int oldWidth, int oldHeight) {
        super.onSizeChanged(width, height, oldWidth, oldHeight);
        // The surface keeps its size; only the touches follow the view, which the display stretches it onto.
        mScaled = mSurfaceWidth > 0 && width > 0 && height > 0;
        if (mScaled) {
            mScreenToSurface.setScale((float) mSurfaceWidth / width, (float) mSurfaceHeight / height);
        }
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
