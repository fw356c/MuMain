package org.mumain.client;

import android.content.Context;
import android.graphics.Matrix;
import android.graphics.RectF;
import android.util.DisplayMetrics;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;

import org.libsdl.app.SDLSurface;

/**
 * SDL's surface, drawn with at most {@link #PIXEL_BUDGET} pixels and stretched to the view by the display hardware:
 * a phone's screen has more pixels than its GPU fills fast enough for the game. The surface's size is set once, before
 * Android creates it, and never changes: the game's window and SDL's swapchain have that size from the first frame, and
 * nothing the view goes through (the system bars, the keyboard, a rotation) resizes them. Only the mapping between the
 * view's pixels and the surface's follows the view: touches are moved onto the surface, and the area of the text being
 * typed, which the game gives in the surface's pixels, onto the view ({@link MuMainLayout}).
 */
public class MuMainSurface extends SDLSurface {
    /**
     * The pixels the game draws per frame, about 1280x540: what a mid-range phone's GPU fills at a playable rate. A
     * screen with more is drawn at its own shape scaled down to that many pixels; one with fewer at its own size.
     */
    static final int PIXEL_BUDGET = 1280 * 540;

    private final Matrix mViewToSurface = new Matrix();
    private final Matrix mSurfaceToView = new Matrix();
    private boolean mScaled;
    private int mSurfaceWidth;
    private int mSurfaceHeight;

    public MuMainSurface(Context context) {
        super(context);
        // From the screen in landscape, whichever way the phone is held now. Set later, from the view's size, the
        // surface was created at the screen's size first and replaced when the view resized; the game drew into a
        // corner of the frame in between.
        DisplayMetrics screen = new DisplayMetrics();
        ((WindowManager) context.getSystemService(Context.WINDOW_SERVICE)).getDefaultDisplay().getRealMetrics(screen);
        int width = Math.max(screen.widthPixels, screen.heightPixels);
        int height = Math.min(screen.widthPixels, screen.heightPixels);
        double scale = Math.sqrt((double) PIXEL_BUDGET / ((double) width * height));
        if (scale < 1.0) {
            // Even sizes: some drivers round odd ones.
            mSurfaceWidth = (int) Math.round(width * scale / 2.0) * 2;
            mSurfaceHeight = (int) Math.round(height * scale / 2.0) * 2;
            getHolder().setFixedSize(mSurfaceWidth, mSurfaceHeight);
        }
    }

    /**
     * Always the whole of what the layout gives. A SurfaceView with a fixed size measures to that size when its layout
     * lets it choose (wrap content), and the reduced picture was drawn unstretched in a corner of the screen.
     */
    @Override
    protected void onMeasure(int widthMeasureSpec, int heightMeasureSpec) {
        setMeasuredDimension(MeasureSpec.getSize(widthMeasureSpec), MeasureSpec.getSize(heightMeasureSpec));
    }

    @Override
    protected void onSizeChanged(int width, int height, int oldWidth, int oldHeight) {
        super.onSizeChanged(width, height, oldWidth, oldHeight);
        mScaled = mSurfaceWidth > 0 && width > 0 && height > 0;
        if (mScaled) {
            mViewToSurface.setScale((float) mSurfaceWidth / width, (float) mSurfaceHeight / height);
            mSurfaceToView.setScale((float) width / mSurfaceWidth, (float) height / mSurfaceHeight);
        }
    }

    /** Moves a rectangle in the surface's pixels, where the game places things, to the view's. */
    void mapSurfaceToView(RectF rect) {
        if (mScaled) {
            mSurfaceToView.mapRect(rect);
        }
    }

    @Override
    public boolean onTouch(View view, MotionEvent event) {
        if (!mScaled) {
            return super.onTouch(view, event);
        }
        MotionEvent scaled = MotionEvent.obtain(event);
        scaled.transform(mViewToSurface);
        try {
            return super.onTouch(view, scaled);
        } finally {
            scaled.recycle();
        }
    }
}
