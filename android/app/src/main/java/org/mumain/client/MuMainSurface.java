package org.mumain.client;

import android.app.ActivityManager;
import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Matrix;
import android.graphics.RectF;
import android.util.DisplayMetrics;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewParent;
import android.view.WindowManager;

import org.libsdl.app.SDLSurface;

/**
 * SDL's surface, drawn at the player's image quality and stretched to the view by the display hardware: a phone's
 * screen has more pixels than its GPU fills fast enough for the game. The surface's size is set before Android creates
 * it, from the quality saved on the phone ("Automatic" or a share of the screen; the rule is the game's own,
 * Core/Platform/Android/SurfaceResolution.cpp), so the game's window and SDL's swapchain have it from the first frame.
 * It changes only when the player picks another quality in the options ({@link #applyRenderResolution}); nothing the
 * view goes through (the system bars, the keyboard, a rotation) resizes it. The mapping between the view's pixels and
 * the surface's follows both: touches are moved onto the surface, and the area of the text being typed, which the game
 * gives in the surface's pixels, onto the view ({@link MuMainLayout}).
 */
public class MuMainSurface extends SDLSurface {
    private static final String PREFERENCES = "display";
    private static final String RENDER_RESOLUTION_KEY = "render_resolution";
    /** The choice "Automatic" (any other value is a percentage of the screen). */
    private static final int AUTOMATIC_RESOLUTION = 0;
    private static final long BYTES_PER_MEGABYTE = 1024L * 1024L;
    /** A reported density further than this share from the screen's density bucket is not trusted. */
    private static final float MAX_DPI_DEVIATION = 0.5f;

    private final SharedPreferences mPreferences;
    private final int mScreenWidth;
    private final int mScreenHeight;
    private final float mPixelsPerInch;
    private final long mMemoryMegabytes;

    private final Matrix mViewToSurface = new Matrix();
    private final Matrix mSurfaceToView = new Matrix();
    private boolean mScaled;
    private int mSurfaceWidth;
    private int mSurfaceHeight;
    private int mViewWidth;
    private int mViewHeight;

    public MuMainSurface(Context context) {
        super(context);
        mPreferences = context.getSharedPreferences(PREFERENCES, Context.MODE_PRIVATE);
        // From the screen in landscape, whichever way the phone is held now. Set later, from the view's size, the
        // surface was created at the screen's size first and replaced when the view resized; the game drew into a
        // corner of the frame in between.
        DisplayMetrics screen = new DisplayMetrics();
        ((WindowManager) context.getSystemService(Context.WINDOW_SERVICE)).getDefaultDisplay().getRealMetrics(screen);
        mScreenWidth = Math.max(screen.widthPixels, screen.heightPixels);
        mScreenHeight = Math.min(screen.widthPixels, screen.heightPixels);
        mPixelsPerInch = pixelsPerInch(screen);
        mMemoryMegabytes = memoryMegabytes(context);
        resizeSurface(renderResolution());
    }

    /** The player's image quality, as saved: {@link #AUTOMATIC_RESOLUTION} or a percentage of the screen. */
    int renderResolution() {
        return mPreferences.getInt(RENDER_RESOLUTION_KEY, AUTOMATIC_RESOLUTION);
    }

    /** Saves the image quality and resizes the surface to it; on the UI thread. The game follows the new size. */
    void applyRenderResolution(int choice) {
        mPreferences.edit().putInt(RENDER_RESOLUTION_KEY, choice).apply();
        resizeSurface(choice);
    }

    /** The screen's short side in inches, 0 when the screen doesn't tell its density. */
    float screenShortSideInches() {
        return mPixelsPerInch > 0.0f ? mScreenHeight / mPixelsPerInch : 0.0f;
    }

    private void resizeSurface(int choice) {
        int[] size = surfaceSize(choice);
        if (size[0] == mSurfaceWidth && size[1] == mSurfaceHeight) {
            return;
        }
        mSurfaceWidth = size[0];
        mSurfaceHeight = size[1];
        getHolder().setFixedSize(mSurfaceWidth, mSurfaceHeight);
        updateMapping();
        // The keyboard's view is placed through the mapping: placed again with the new one.
        ViewParent parent = getParent();
        if (parent != null) {
            parent.requestLayout();
        }
    }

    private int[] surfaceSize(int choice) {
        try {
            int[] size = nativeSurfaceSize(mScreenWidth, mScreenHeight, mPixelsPerInch, mMemoryMegabytes, choice);
            if (size != null && size.length == 2 && size[0] > 0 && size[1] > 0) {
                return size;
            }
        } catch (UnsatisfiedLinkError error) {
            // The game's library failed to load; SDL shows its error instead of the game.
        }
        return new int[] {mScreenWidth, mScreenHeight};
    }

    /** The surface's size for a choice, {width, height}: the game's rule (SurfaceResolution.cpp). */
    private static native int[] nativeSurfaceSize(int screenWidth, int screenHeight, float pixelsPerInch,
            long memoryMegabytes, int choice);

    /** The screen's pixels per inch: the measured ones, or the density bucket's when they look wrong. */
    private static float pixelsPerInch(DisplayMetrics screen) {
        float measured = (screen.xdpi + screen.ydpi) / 2.0f;
        float bucket = screen.densityDpi;
        if (bucket <= 0.0f) {
            return measured > 0.0f ? measured : 0.0f;
        }
        return Math.abs(measured - bucket) <= bucket * MAX_DPI_DEVIATION ? measured : bucket;
    }

    private static long memoryMegabytes(Context context) {
        ActivityManager manager = (ActivityManager) context.getSystemService(Context.ACTIVITY_SERVICE);
        if (manager == null) {
            return 0L;
        }
        ActivityManager.MemoryInfo memory = new ActivityManager.MemoryInfo();
        manager.getMemoryInfo(memory);
        return memory.totalMem / BYTES_PER_MEGABYTE;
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
        mViewWidth = width;
        mViewHeight = height;
        updateMapping();
    }

    private void updateMapping() {
        mScaled = mSurfaceWidth > 0 && mSurfaceHeight > 0 && mViewWidth > 0 && mViewHeight > 0
                && (mSurfaceWidth != mViewWidth || mSurfaceHeight != mViewHeight);
        if (mScaled) {
            mViewToSurface.setScale((float) mSurfaceWidth / mViewWidth, (float) mSurfaceHeight / mViewHeight);
            mSurfaceToView.setScale((float) mViewWidth / mSurfaceWidth, (float) mViewHeight / mSurfaceHeight);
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
            return passTouch(view, event);
        }
        MotionEvent scaled = MotionEvent.obtain(event);
        scaled.transform(mViewToSurface);
        try {
            return passTouch(view, scaled);
        } finally {
            scaled.recycle();
        }
    }

    /**
     * SDL reports a lifted finger where it last moved to, not where it was lifted, and a quick drag would stop short:
     * the place of the lift goes first as a move. SDL drops a move that changes nothing.
     */
    private boolean passTouch(View view, MotionEvent event) {
        int action = event.getActionMasked();
        if (action == MotionEvent.ACTION_UP || action == MotionEvent.ACTION_POINTER_UP) {
            MotionEvent lastMove = MotionEvent.obtain(event);
            lastMove.setAction(MotionEvent.ACTION_MOVE);
            super.onTouch(view, lastMove);
            lastMove.recycle();
        }
        return super.onTouch(view, event);
    }
}
