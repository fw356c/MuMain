namespace MuLauncher.Ui;

/// <summary>A button that paints itself; keeps track of the pointer and scales its drawing with the display.</summary>
internal abstract class InteractiveControl : Button
{
    protected InteractiveControl()
    {
        SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.SupportsTransparentBackColor, true);
        // Button is opaque by default: what a control leaves unpainted would show leftovers of other windows.
        SetStyle(ControlStyles.Opaque, false);
        Cursor = Cursors.Hand;
        BackColor = Color.Transparent;
    }

    protected bool Hovered { get; private set; }

    protected bool Pressed { get; private set; }

    protected bool ShowsFocus => Focused && ShowFocusCues;

    protected override void OnMouseEnter(EventArgs e)
    {
        Hovered = true;
        Invalidate();
        base.OnMouseEnter(e);
    }

    protected override void OnMouseLeave(EventArgs e)
    {
        Hovered = false;
        Pressed = false;
        Invalidate();
        base.OnMouseLeave(e);
    }

    protected override void OnMouseDown(MouseEventArgs mevent)
    {
        Pressed = true;
        Invalidate();
        base.OnMouseDown(mevent);
    }

    protected override void OnMouseUp(MouseEventArgs mevent)
    {
        Pressed = false;
        Invalidate();
        base.OnMouseUp(mevent);
    }

    protected override void OnEnabledChanged(EventArgs e)
    {
        Invalidate();
        base.OnEnabledChanged(e);
    }

    protected void PaintFocus(Graphics graphics)
    {
        if (!ShowsFocus)
        {
            return;
        }

        using var pen = new Pen(LauncherTheme.GoldLight, LogicalToDeviceUnits(2));
        var inset = LogicalToDeviceUnits(3);
        graphics.DrawRectangle(pen, Rectangle.Inflate(new Rectangle(0, 0, Width - 1, Height - 1), -inset, -inset));
    }
}
