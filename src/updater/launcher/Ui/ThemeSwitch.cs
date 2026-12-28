using System.Drawing.Drawing2D;

namespace MuLauncher.Ui;

/// <summary>A check box drawn as an on/off switch with its state in words, so on and off never look alike.</summary>
internal sealed class ThemeSwitch : CheckBox
{
    private const int TrackWidth = 40;
    private const int TrackHeight = 20;
    private const int KnobInset = 3;
    private const int TextGap = 10;

    public ThemeSwitch()
    {
        SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.SupportsTransparentBackColor, true);
        AutoSize = false;
        Size = new Size(150, 28);
        BackColor = Color.Transparent;
        Cursor = Cursors.Hand;
    }

    protected override void OnPaint(PaintEventArgs pevent)
    {
        var graphics = pevent.Graphics;
        base.OnPaintBackground(pevent);
        graphics.SmoothingMode = SmoothingMode.AntiAlias;
        var track = new Rectangle(1, (Height - LogicalToDeviceUnits(TrackHeight)) / 2, LogicalToDeviceUnits(TrackWidth), LogicalToDeviceUnits(TrackHeight));
        using (var shape = new GraphicsPath())
        {
            shape.AddArc(track.Left, track.Top, track.Height, track.Height, 90, 180);
            shape.AddArc(track.Right - track.Height, track.Top, track.Height, track.Height, 270, 180);
            shape.CloseFigure();
            using var fill = new SolidBrush(Checked ? LauncherTheme.Crimson : LauncherTheme.PanelRaised);
            using var edge = new Pen(Focused ? LauncherTheme.GoldLight : Checked ? LauncherTheme.CrimsonLight : LauncherTheme.ControlLine, LogicalToDeviceUnits(Focused ? 2 : 1));
            graphics.FillPath(fill, shape);
            graphics.DrawPath(edge, shape);
        }

        var inset = LogicalToDeviceUnits(KnobInset);
        var size = track.Height - 2 * inset;
        using (var knob = new SolidBrush(Checked ? Color.White : LauncherTheme.TextDim))
        {
            graphics.FillEllipse(knob, Checked ? track.Right - inset - size : track.Left + inset, track.Top + inset, size, size);
        }

        var left = track.Right + LogicalToDeviceUnits(TextGap);
        TextRenderer.DrawText(graphics, Checked ? "Ligado" : "Desligado", Font, new Rectangle(left, 0, Width - left, Height),
            Checked ? LauncherTheme.Text : LauncherTheme.TextDim, TextFormatFlags.Left | TextFormatFlags.VerticalCenter);
    }

    protected override void OnCheckedChanged(EventArgs e)
    {
        Invalidate();
        base.OnCheckedChanged(e);
    }

    protected override void OnGotFocus(EventArgs e)
    {
        Invalidate();
        base.OnGotFocus(e);
    }

    protected override void OnLostFocus(EventArgs e)
    {
        Invalidate();
        base.OnLostFocus(e);
    }
}
