using System.Drawing.Drawing2D;
using System.Drawing.Imaging;

namespace MuLauncher.Ui.Scene;

/// <summary>The server's name or logo over the art: it lights up, and a gleam can run along its letters.</summary>
internal sealed class SceneTitle : IDisposable
{
    private const double GleamWidth = 46;
    private const double Slant = 0.6;
    private static readonly Color Gleam = Color.FromArgb(225, 244, 255);
    private static readonly Color EyeHalo = Color.FromArgb(40, 150, 230);
    private static readonly Color EyeLight = Color.FromArgb(120, 215, 255);
    // Where the eyes of the logo's skull are, as parts of the picture; another logo needs others.
    private static readonly PointF[] Eyes = [new(0.446f, 0.677f), new(0.558f, 0.673f)];

    private readonly Bitmap _picture;
    private readonly byte[] _letters;
    private readonly Rectangle _bounds;
    private readonly bool _isLogo;

    public SceneTitle(string text, int size, Rectangle bounds)
    {
        _bounds = bounds;
        var area = new Rectangle(Point.Empty, bounds.Size);
        _picture = new Bitmap(area.Width, area.Height, PixelFormat.Format32bppPArgb);
        using (var graphics = Graphics.FromImage(_picture))
        {
            LauncherTheme.DrawGoldTitle(graphics, text, size, area);
        }

        _letters = ReadLetters(text, size, area);
    }

    /// <summary>The logo, as large as fits into `bounds`.</summary>
    public SceneTitle(Image logo, Rectangle bounds)
    {
        var fit = Math.Min(bounds.Width / (double)logo.Width, bounds.Height / (double)logo.Height);
        var size = new Size(Math.Max(1, (int)(logo.Width * fit)), Math.Max(1, (int)(logo.Height * fit)));
        _bounds = new Rectangle(bounds.X + (bounds.Width - size.Width) / 2, bounds.Y + (bounds.Height - size.Height) / 2, size.Width, size.Height);
        _picture = new Bitmap(size.Width, size.Height, PixelFormat.Format32bppPArgb);
        using (var graphics = Graphics.FromImage(_picture))
        {
            graphics.InterpolationMode = InterpolationMode.HighQualityBicubic;
            graphics.PixelOffsetMode = PixelOffsetMode.HighQuality;
            graphics.DrawImage(logo, new Rectangle(Point.Empty, size));
        }

        _letters = ReadBrightParts(_picture);
        _isLogo = true;
    }

    /// <summary>`gleam` runs from 0 (before the first letter) to 1 (past the last).</summary>
    public void Draw(LightCanvas canvas, double opacity, double gleam, double scale)
    {
        if (opacity <= 0)
        {
            return;
        }

        using (var graphics = Graphics.FromImage(canvas.Picture))
        using (var attributes = new ImageAttributes())
        {
            attributes.SetColorMatrix(new ColorMatrix { Matrix33 = (float)Math.Min(1, opacity) });
            graphics.DrawImage(_picture, _bounds, 0, 0, _picture.Width, _picture.Height, GraphicsUnit.Pixel, attributes);
        }

        if (gleam is > 0 and < 1)
        {
            DrawGleam(canvas, gleam, scale);
        }
    }

    /// <summary>The light in the eyes of the logo's skull; the written name has none.</summary>
    public void DrawEyes(LightCanvas canvas, double strength, double scale)
    {
        if (!_isLogo)
        {
            return;
        }

        foreach (var eye in Eyes)
        {
            var x = _bounds.X + eye.X * _bounds.Width;
            var y = _bounds.Y + eye.Y * _bounds.Height;
            canvas.AddGlow(x, y, 20 * scale, EyeHalo, strength * 0.8);
            canvas.AddGlow(x, y, 9 * scale, EyeLight, strength * 0.9);
            canvas.AddGlow(x, y, 4 * scale, Color.White, strength);
        }
    }

    public void Dispose() => _picture.Dispose();

    private void DrawGleam(LightCanvas canvas, double gleam, double scale)
    {
        var half = GleamWidth * scale;
        for (var y = 0; y < _bounds.Height; y++)
        {
            var row = canvas.Row(_bounds.Y + y);
            var center = gleam * (_bounds.Width + 2 * half) - half - (y - _bounds.Height / 2.0) * Slant;
            var last = Math.Min(_bounds.Width - 1, (int)(center + half));
            for (var x = Math.Max(0, (int)(center - half)); x <= last; x++)
            {
                var strength = 1 - Math.Abs(x - center) / half;
                row[_bounds.X + x] = LightCanvas.Add(row[_bounds.X + x], Gleam, (int)(strength * strength * _letters[y * _bounds.Width + x]));
            }
        }
    }

    // Where the logo shines: its bright faces take the gleam, its shadows and the transparent ground don't.
    private static byte[] ReadBrightParts(Bitmap logo)
    {
        using var canvas = new LightCanvas(logo.Width, logo.Height);
        using (var graphics = Graphics.FromImage(canvas.Picture))
        {
            graphics.DrawImage(logo, new Rectangle(0, 0, logo.Width, logo.Height));
        }

        var bright = new byte[logo.Width * logo.Height];
        for (var y = 0; y < logo.Height; y++)
        {
            var row = canvas.Row(y);
            for (var x = 0; x < logo.Width; x++)
            {
                bright[y * logo.Width + x] = (byte)Math.Max((row[x] >> 16) & 255, Math.Max((row[x] >> 8) & 255, row[x] & 255));
            }
        }

        return bright;
    }

    private static byte[] ReadLetters(string text, int size, Rectangle area)
    {
        using var canvas = new LightCanvas(area.Width, area.Height);
        using var font = LauncherTheme.TitleFont(size, GraphicsUnit.Pixel);
        using (var graphics = Graphics.FromImage(canvas.Picture))
        {
            LauncherTheme.DrawTitleText(graphics, text, font, area, Color.White);
        }

        var letters = new byte[area.Width * area.Height];
        for (var y = 0; y < area.Height; y++)
        {
            var row = canvas.Row(y);
            for (var x = 0; x < area.Width; x++)
            {
                letters[y * area.Width + x] = (byte)(row[x] & 255);
            }
        }

        return letters;
    }
}
