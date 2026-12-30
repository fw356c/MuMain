using System.Drawing.Drawing2D;

namespace MuLauncher.Ui;

/// <summary>The site's two buttons: a thick crimson key with the blade's cut, which sinks when pressed, for the window's main action, a quiet box for the others.</summary>
internal sealed class ThemeButton : InteractiveControl
{
    private const float GleamSlant = 0.5f;
    // The cut leans as the site's: a quarter of the button's height.
    private const float BladeLean = 0.25f;
    // How thick the main button is, as a part of its height.
    private const float Thickness = 0.08f;
    // Seconds: the gleam's way across, and from one gleam to the next.
    private const double GleamTime = 1.3;
    private const double GleamPause = 7;

    public ThemeButton()
    {
        Font = LauncherTheme.BodyFont(10f, FontStyle.Bold);
    }

    /// <summary>The window's main action (Jogar, Salvar).</summary>
    [System.ComponentModel.DesignerSerializationVisibility(System.ComponentModel.DesignerSerializationVisibility.Hidden)]
    public bool Primary { get; set; }

    /// <summary>Seconds since the main action was unlocked: a gleam crosses it now and then.</summary>
    [System.ComponentModel.DesignerSerializationVisibility(System.ComponentModel.DesignerSerializationVisibility.Hidden)]
    public double Life { get; set; }

    protected override void OnPaint(PaintEventArgs pevent)
    {
        var graphics = pevent.Graphics;
        graphics.SmoothingMode = SmoothingMode.AntiAlias;
        var bounds = new Rectangle(0, 0, Width - 1, Height - 1);
        var (fill, border, text) = ColorsForState();
        if (Primary)
        {
            PaintKey(graphics, bounds, fill, border, text);
        }
        else
        {
            using var brush = new SolidBrush(fill);
            using var pen = new Pen(border);
            graphics.FillRectangle(brush, bounds);
            graphics.DrawRectangle(pen, bounds);
            TextRenderer.DrawText(graphics, Text, Font, bounds, text, TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter);
        }

        PaintFocus(graphics);
    }

    // The side of the key stays; its face sinks onto it when pressed.
    private void PaintKey(Graphics graphics, Rectangle bounds, Color fill, Color border, Color text)
    {
        var thickness = Math.Max(2, (int)Math.Round(Height * Thickness));
        var face = bounds with { Y = Pressed ? thickness - 1 : 0, Height = bounds.Height - thickness };
        var lean = Height * BladeLean;
        using (var side = LauncherTheme.BladePath(face with { Y = thickness }, lean))
        using (var dark = new SolidBrush(Enabled ? LauncherTheme.CrimsonSide : LauncherTheme.Line))
        {
            graphics.FillPath(dark, side);
        }

        using var shape = LauncherTheme.BladePath(face, lean);
        using (var brush = new LinearGradientBrush(Rectangle.Inflate(face, 1, 1), Enabled ? LauncherTheme.Lit(fill) : fill, Enabled ? ControlPaint.Dark(fill, 0.02f) : fill, LinearGradientMode.Vertical))
        using (var pen = new Pen(border))
        {
            graphics.FillPath(brush, shape);
            graphics.DrawPath(pen, shape);
        }

        if (Enabled)
        {
            PaintGleam(graphics, shape);
            using var light = new Pen(Color.FromArgb(110, Color.White), LogicalToDeviceUnits(1));
            graphics.DrawLine(light, face.Left + 1, face.Top + 1, face.Right - 2, face.Top + 1);
        }

        LauncherTheme.DrawTitleText(graphics, Text, Font, face with { Width = (int)(face.Width - lean / 2) }, text);
    }

    private void PaintGleam(Graphics graphics, GraphicsPath shape)
    {
        var progress = Life % GleamPause / GleamTime;
        if (progress is <= 0 or >= 1)
        {
            return;
        }

        var half = Height * 0.6f;
        var center = (float)(progress * (Width + 6 * half)) - 3 * half;
        var band = new RectangleF(-half, 0, 2 * half, Height);
        using var gleam = new LinearGradientBrush(band, Color.Transparent, Color.Transparent, LinearGradientMode.Horizontal)
        {
            InterpolationColors = new ColorBlend
            {
                Colors = [Color.FromArgb(0, Color.White), Color.FromArgb(95, Color.White), Color.FromArgb(0, Color.White)],
                Positions = [0f, 0.5f, 1f],
            },
        };
        var state = graphics.Save();
        graphics.SetClip(shape);
        graphics.TranslateTransform(center + GleamSlant * Height / 2, 0);
        using (var slant = new Matrix(1, 0, -GleamSlant, 1, 0, 0))
        {
            graphics.MultiplyTransform(slant);
        }

        graphics.FillRectangle(gleam, RectangleF.Inflate(band, -1, 0));
        graphics.Restore(state);
    }

    private (Color Fill, Color Border, Color Text) ColorsForState()
    {
        if (!Enabled)
        {
            return (LauncherTheme.PanelRaised, LauncherTheme.Line, LauncherTheme.TextDim);
        }

        if (Primary)
        {
            var fill = Pressed ? LauncherTheme.CrimsonDark : Hovered ? LauncherTheme.CrimsonLight : LauncherTheme.Crimson;
            return (fill, fill, Color.White);
        }

        return (Hovered && !Pressed ? LauncherTheme.Line : LauncherTheme.PanelRaised, Hovered ? LauncherTheme.ControlLine : LauncherTheme.Line, LauncherTheme.Text);
    }
}
