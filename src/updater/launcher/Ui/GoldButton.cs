using System.Drawing.Drawing2D;

namespace MuLauncher.Ui;

/// <summary>A button drawn in the launcher's stone and gold, with hover, pressed and disabled looks.</summary>
internal sealed class GoldButton : Button
{
    private bool _hovered;
    private bool _pressed;

    public GoldButton()
    {
        SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer, true);
        Cursor = Cursors.Hand;
        ForeColor = LauncherTheme.Text;
        BackColor = LauncherTheme.StoneDark;
        Font = LauncherTheme.BodyFont(10f, FontStyle.Bold);
    }

    /// <summary>A highlighted button (Jogar): brighter gold.</summary>
    [System.ComponentModel.DesignerSerializationVisibility(System.ComponentModel.DesignerSerializationVisibility.Hidden)]
    public bool Primary { get; set; }

    /// <summary>A toggle that looks pressed while selected (the options window's groups).</summary>
    [System.ComponentModel.DesignerSerializationVisibility(System.ComponentModel.DesignerSerializationVisibility.Hidden)]
    public bool Selected { get; set; }

    protected override void OnPaint(PaintEventArgs pevent)
    {
        var graphics = pevent.Graphics;
        graphics.SmoothingMode = SmoothingMode.AntiAlias;
        var bounds = new Rectangle(0, 0, Width - 1, Height - 1);
        var (top, bottom, border, text) = ColorsForState();
        using (var fill = new LinearGradientBrush(bounds, top, bottom, LinearGradientMode.Vertical))
        {
            graphics.FillRectangle(fill, bounds);
        }

        using (var pen = new Pen(border, Primary ? 2 : 1))
        {
            graphics.DrawRectangle(pen, bounds);
        }

        using (var inner = new Pen(Color.FromArgb(60, LauncherTheme.GoldLight), 1))
        {
            graphics.DrawRectangle(inner, Rectangle.Inflate(bounds, -3, -3));
        }

        LauncherTheme.DrawEmbossedText(graphics, Text, Font, bounds, text);
        if (Focused && ShowFocusCues)
        {
            ControlPaint.DrawFocusRectangle(graphics, Rectangle.Inflate(bounds, -5, -5), text, top);
        }
    }

    protected override void OnMouseEnter(EventArgs e)
    {
        _hovered = true;
        Invalidate();
        base.OnMouseEnter(e);
    }

    protected override void OnMouseLeave(EventArgs e)
    {
        _hovered = false;
        _pressed = false;
        Invalidate();
        base.OnMouseLeave(e);
    }

    protected override void OnMouseDown(MouseEventArgs mevent)
    {
        _pressed = true;
        Invalidate();
        base.OnMouseDown(mevent);
    }

    protected override void OnMouseUp(MouseEventArgs mevent)
    {
        _pressed = false;
        Invalidate();
        base.OnMouseUp(mevent);
    }

    protected override void OnEnabledChanged(EventArgs e)
    {
        Invalidate();
        base.OnEnabledChanged(e);
    }

    private (Color Top, Color Bottom, Color Border, Color Text) ColorsForState()
    {
        if (!Enabled)
        {
            return (Color.FromArgb(40, 37, 33), Color.FromArgb(24, 22, 20), Color.FromArgb(70, 64, 56), LauncherTheme.TextDim);
        }

        if (_pressed || Selected)
        {
            return (Color.FromArgb(30, 24, 14), Color.FromArgb(70, 54, 22), LauncherTheme.GoldLight, LauncherTheme.GoldLight);
        }

        var top = Primary ? Color.FromArgb(120, 90, 30) : Color.FromArgb(64, 54, 40);
        var bottom = Primary ? Color.FromArgb(54, 38, 12) : Color.FromArgb(30, 26, 20);
        if (_hovered)
        {
            top = ControlPaint.Light(top, 0.2f);
        }

        return (top, bottom, _hovered ? LauncherTheme.GoldLight : LauncherTheme.Gold, Primary ? LauncherTheme.GoldLight : LauncherTheme.Text);
    }
}
