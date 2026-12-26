using System.Drawing.Drawing2D;

namespace MuLauncher.Ui;

/// <summary>
/// The launcher's look, drawn with gradients and lines only (no images): dark stone and gold, in the spirit of the
/// Season 2 interface.
/// </summary>
internal static class LauncherTheme
{
    public static readonly Color StoneLight = Color.FromArgb(46, 40, 33);
    public static readonly Color StoneDark = Color.FromArgb(14, 12, 10);
    public static readonly Color Panel = Color.FromArgb(28, 24, 20);
    public static readonly Color Gold = Color.FromArgb(212, 175, 55);
    public static readonly Color GoldLight = Color.FromArgb(244, 214, 120);
    public static readonly Color GoldDark = Color.FromArgb(122, 94, 30);
    public static readonly Color Text = Color.FromArgb(232, 222, 200);
    public static readonly Color TextDim = Color.FromArgb(150, 140, 120);
    public static readonly Color Warning = Color.FromArgb(236, 160, 64);
    public static readonly Color Error = Color.FromArgb(226, 92, 76);
    public static readonly Color Success = Color.FromArgb(140, 200, 110);

    private const string TitleFontFamily = "Georgia";
    private const string BodyFontFamily = "Segoe UI";
    private const int FrameInset = 6;

    public static Font TitleFont(float size) => new(TitleFontFamily, size, FontStyle.Bold, GraphicsUnit.Point);

    public static Font BodyFont(float size, FontStyle style = FontStyle.Regular) => new(BodyFontFamily, size, style, GraphicsUnit.Point);

    /// <summary>The stone background with a double gold frame, for a whole window.</summary>
    public static void PaintWindowBackground(Graphics graphics, Rectangle bounds)
    {
        if (bounds.Width <= 0 || bounds.Height <= 0)
        {
            return;
        }

        using (var stone = new LinearGradientBrush(bounds, StoneLight, StoneDark, LinearGradientMode.Vertical))
        {
            graphics.FillRectangle(stone, bounds);
        }

        PaintVignette(graphics, bounds);
        var outer = Rectangle.Inflate(bounds, -FrameInset, -FrameInset);
        using var goldPen = new Pen(GoldDark, 2);
        graphics.DrawRectangle(goldPen, outer);
        using var thinPen = new Pen(Color.FromArgb(90, Gold), 1);
        graphics.DrawRectangle(thinPen, Rectangle.Inflate(outer, -4, -4));
    }

    /// <summary>A gold line fading out to both ends with a diamond in the middle, as an ornament under titles.</summary>
    public static void PaintOrnamentLine(Graphics graphics, int centerX, int y, int halfWidth)
    {
        if (halfWidth <= 0)
        {
            return;
        }

        var left = new Rectangle(centerX - halfWidth, y, halfWidth, 2);
        var right = new Rectangle(centerX, y, halfWidth, 2);
        using (var toLeft = new LinearGradientBrush(left, Color.Transparent, Gold, LinearGradientMode.Horizontal))
        {
            graphics.FillRectangle(toLeft, left);
        }

        using (var toRight = new LinearGradientBrush(right, Gold, Color.Transparent, LinearGradientMode.Horizontal))
        {
            graphics.FillRectangle(toRight, right);
        }

        var diamond = new[] { new Point(centerX, y - 4), new Point(centerX + 5, y + 1), new Point(centerX, y + 6), new Point(centerX - 5, y + 1) };
        using var goldBrush = new SolidBrush(GoldLight);
        graphics.SmoothingMode = SmoothingMode.AntiAlias;
        graphics.FillPolygon(goldBrush, diamond);
    }

    /// <summary>Text with a dark drop shadow, centred in `bounds`.</summary>
    public static void DrawEmbossedText(Graphics graphics, string text, Font font, Rectangle bounds, Color color)
    {
        const TextFormatFlags Centered = TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding;
        var shadow = bounds;
        shadow.Offset(2, 2);
        TextRenderer.DrawText(graphics, text, font, shadow, Color.Black, Centered);
        TextRenderer.DrawText(graphics, text, font, bounds, color, Centered);
    }

    // Darker corners, so the middle reads as lit.
    private static void PaintVignette(Graphics graphics, Rectangle bounds)
    {
        using var path = new GraphicsPath();
        path.AddEllipse(bounds.X - bounds.Width / 4, bounds.Y - bounds.Height / 3, bounds.Width * 3 / 2, bounds.Height * 5 / 3);
        using var brush = new PathGradientBrush(path)
        {
            CenterColor = Color.FromArgb(0, 0, 0, 0),
            SurroundColors = [Color.FromArgb(150, 0, 0, 0)],
        };
        graphics.FillRectangle(brush, bounds);
    }
}
