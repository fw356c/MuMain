using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.Runtime.InteropServices;

namespace MuLauncher.Ui;

/// <summary>
/// The launcher's look, the same as the server's site: cold neutral night, crimson only for the main action, ice for
/// what is on or under way, gold for the chosen place.
/// Everything here is drawn in code; the site's pictures are optional and come from <see cref="LauncherSkin"/>.
/// </summary>
internal static class LauncherTheme
{
    public static readonly Color Night = Color.FromArgb(7, 10, 16);
    public static readonly Color Panel = Night;
    public static readonly Color PanelRaised = Color.FromArgb(21, 28, 39);
    public static readonly Color Line = Color.FromArgb(38, 45, 56);
    public static readonly Color ControlLine = Color.FromArgb(84, 97, 115);
    public static readonly Color Crimson = Color.FromArgb(184, 31, 41);
    public static readonly Color CrimsonDark = Color.FromArgb(142, 22, 31);
    public static readonly Color CrimsonSide = Color.FromArgb(84, 12, 19);
    public static readonly Color CrimsonLight = Color.FromArgb(207, 43, 53);
    public static readonly Color Gold = Color.FromArgb(227, 194, 122);
    public static readonly Color GoldLight = Color.FromArgb(255, 238, 216);
    public static readonly Color GoldDark = Color.FromArgb(154, 106, 34);
    public static readonly Color Ice = Color.FromArgb(165, 216, 234);
    public static readonly Color IceDark = Color.FromArgb(62, 122, 150);
    public static readonly Color Text = Color.FromArgb(232, 238, 245);
    public static readonly Color TextDim = Color.FromArgb(148, 160, 177);
    public static readonly Color Warning = Color.FromArgb(255, 204, 102);
    public static readonly Color Error = Color.FromArgb(255, 132, 118);
    public static readonly Color Success = Color.FromArgb(76, 195, 138);

    public const string ServerName = "Mu Skadi";
    public const string WindowTitle = ServerName + " — Launcher";
    private const string TitleFontResource = "launcher-title.ttf";
    private const string FallbackTitleFontFamily = "Georgia";
    private const string ActionFontFamily = "Bahnschrift";
    private const string BodyFontFamily = "Segoe UI";
    private static readonly PrivateFontCollection EmbeddedFonts = LoadEmbeddedFonts();

    public static Font TitleFont(float size, GraphicsUnit unit = GraphicsUnit.Point) => EmbeddedFonts.Families.Length > 0
        ? new Font(EmbeddedFonts.Families[0], size, FontStyle.Regular, unit)
        : new Font(FallbackTitleFontFamily, size, FontStyle.Bold, unit);

    public static Font BodyFont(float size, FontStyle style = FontStyle.Regular) => new(BodyFontFamily, size, style, GraphicsUnit.Point);

    /// <summary>The same red under a light. Stays saturated, where ControlPaint.Light goes pink.</summary>
    public static Color Lit(Color color) => Color.FromArgb(Math.Min(255, color.R * 6 / 5), Math.Min(255, color.G * 6 / 5), Math.Min(255, color.B * 6 / 5));

    /// <summary>For the word on the main button: Bahnschrift, plain and strong; Windows before 1709 has only the body font.</summary>
    public static Font ActionFont(float size)
    {
        var font = new Font(ActionFontFamily, size, FontStyle.Bold, GraphicsUnit.Point);
        if (font.Name == ActionFontFamily)
        {
            return font;
        }

        font.Dispose();
        return BodyFont(size, FontStyle.Bold);
    }

    /// <summary>One line in an embedded or any other font, in the middle of `bounds` unless `alignment` says otherwise. TextRenderer (GDI) can't use an embedded font.</summary>
    public static void DrawTitleText(Graphics graphics, string text, Font font, Rectangle bounds, Color color, StringAlignment alignment = StringAlignment.Center)
    {
        using var brush = new SolidBrush(color);
        using var format = CenteredLine();
        format.Alignment = alignment;
        graphics.TextRenderingHint = TextRenderingHint.AntiAliasGridFit;
        graphics.DrawString(text, font, brush, bounds, format);
    }

    /// <summary>
    /// The server's name as the site's header shows it: a gold gradient over a soft dark halo. `size` is in pixels,
    /// already scaled: a window's own painting doesn't follow a change of display scale by itself.
    /// </summary>
    public static void DrawGoldTitle(Graphics graphics, string text, int size, Rectangle bounds)
    {
        // Winding: the letters' outlines overlap, and the default mode would leave holes there.
        using var path = new GraphicsPath(FillMode.Winding);
        using var format = CenteredLine();
        using var font = TitleFont(size, GraphicsUnit.Pixel);
        path.AddString(text, font.FontFamily, (int)font.Style, size, bounds, format);
        graphics.SmoothingMode = SmoothingMode.AntiAlias;
        for (var width = 14; width >= 2; width -= 4)
        {
            using var halo = new Pen(Color.FromArgb(46, 0, 0, 0), width) { LineJoin = LineJoin.Round };
            graphics.DrawPath(halo, path);
        }

        using var gold = new LinearGradientBrush(path.GetBounds(), GoldLight, GoldDark, LinearGradientMode.Vertical)
        {
            InterpolationColors = new ColorBlend
            {
                Colors = [GoldLight, Gold, GoldDark, Gold],
                Positions = [0f, 0.45f, 0.62f, 1f],
            },
        };
        graphics.FillPath(gold, path);
    }

    /// <summary>The header without pictures: the site's cold light on the left, the warm one on the right; `barHeight` 0 for no menu bar.</summary>
    public static void PaintPlainHeader(Graphics graphics, Rectangle bounds, int barHeight)
    {
        using (var night = new SolidBrush(Night))
        {
            graphics.FillRectangle(night, bounds);
        }

        var art = new Rectangle(bounds.X, bounds.Y, bounds.Width, bounds.Height - barHeight);
        graphics.SetClip(art);
        PaintGlow(graphics, new Rectangle(art.X - art.Width / 3, art.Y, art.Width, art.Height * 2), Color.FromArgb(150, 34, 84, 160));
        PaintGlow(graphics, new Rectangle(art.X + art.Width / 3, art.Y, art.Width, art.Height * 2), Color.FromArgb(150, 150, 20, 44));
        graphics.ResetClip();
        if (barHeight <= 0)
        {
            return;
        }

        var bar = new Rectangle(bounds.X, art.Bottom, bounds.Width, barHeight);
        using var fill = new LinearGradientBrush(bar, PanelRaised, Night, LinearGradientMode.Vertical);
        graphics.FillRectangle(fill, bar);
        using var line = new Pen(ControlLine);
        graphics.DrawLine(line, bar.Left, bar.Top, bar.Right, bar.Top);
    }

    /// <summary>The site's blade: a shape whose right edge is cut slantwise, `cut` narrower at the bottom.</summary>
    public static GraphicsPath BladePath(RectangleF bounds, float cut)
    {
        var path = new GraphicsPath();
        path.AddPolygon([new PointF(bounds.Left, bounds.Top), new PointF(bounds.Right, bounds.Top), new PointF(bounds.Right - cut, bounds.Bottom), new PointF(bounds.Left, bounds.Bottom)]);
        return path;
    }

    /// <summary>The crimson light at the foot of a box, as the site's boxes have it.</summary>
    public static void PaintFootGlow(Graphics graphics, Rectangle box, int height)
    {
        graphics.SetClip(box);
        PaintGlow(graphics, new Rectangle(box.X + box.Width / 5, box.Bottom - height, box.Width * 3 / 5, height * 2), Color.FromArgb(120, Crimson));
        graphics.ResetClip();
    }

    private static void PaintGlow(Graphics graphics, Rectangle bounds, Color color)
    {
        if (bounds.Width <= 0 || bounds.Height <= 0)
        {
            return;
        }

        using var path = new GraphicsPath();
        path.AddEllipse(bounds);
        using var brush = new PathGradientBrush(path) { CenterColor = color, SurroundColors = [Color.FromArgb(0, color)] };
        graphics.FillPath(brush, path);
    }

    private static StringFormat CenteredLine() => new(StringFormat.GenericTypographic)
    {
        Alignment = StringAlignment.Center,
        LineAlignment = StringAlignment.Center,
        FormatFlags = StringFormatFlags.NoWrap | StringFormatFlags.NoClip,
    };

    private static PrivateFontCollection LoadEmbeddedFonts()
    {
        var fonts = new PrivateFontCollection();
        using var stream = typeof(LauncherTheme).Assembly.GetManifestResourceStream(TitleFontResource);
        if (stream is null)
        {
            return fonts;
        }

        var data = new byte[stream.Length];
        stream.ReadExactly(data);
        // Never freed on purpose: GDI+ reads the font from this memory for as long as the program runs.
        var memory = Marshal.AllocCoTaskMem(data.Length);
        Marshal.Copy(data, 0, memory, data.Length);
        fonts.AddMemoryFont(memory, data.Length);
        return fonts;
    }
}
