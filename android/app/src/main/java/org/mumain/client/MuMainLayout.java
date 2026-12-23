package org.mumain.client;

import android.content.Context;
import android.graphics.RectF;
import android.view.View;
import android.widget.RelativeLayout;

/**
 * SDL's layout, holding the surface and the invisible view that takes the keyboard's text (SDLDummyEdit). SDL places
 * that view over the text being typed, from the area the game gives in the window's pixels, so that the keyboard pans
 * the screen until the text is above it. The window's pixels are the surface's, smaller than the view's
 * ({@link MuMainSurface}): placed in them, the view was too high and too far left, and the keyboard covered the text.
 * Every view but the surface is moved from the surface's pixels to the view's here.
 */
class MuMainLayout extends RelativeLayout {
    private final MuMainSurface mSurface;
    private final RectF mBounds = new RectF();
    private View mSplash;

    MuMainLayout(Context context, MuMainSurface surface) {
        super(context);
        mSurface = surface;
    }

    /** The opening picture: laid out over the whole view, not moved to the surface's pixels. */
    void setSplash(View splash) {
        mSplash = splash;
    }

    @Override
    protected void onLayout(boolean changed, int left, int top, int right, int bottom) {
        super.onLayout(changed, left, top, right, bottom);
        for (int index = 0; index < getChildCount(); ++index) {
            View child = getChildAt(index);
            if (child == mSurface || child == mSplash || child.getVisibility() == GONE) {
                continue;
            }
            mBounds.set(child.getLeft(), child.getTop(), child.getRight(), child.getBottom());
            mSurface.mapSurfaceToView(mBounds);
            child.layout(Math.round(mBounds.left), Math.round(mBounds.top), Math.round(mBounds.right),
                    Math.round(mBounds.bottom));
        }
    }
}
