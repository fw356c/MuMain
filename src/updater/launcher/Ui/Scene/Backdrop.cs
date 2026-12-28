using System.Drawing.Drawing2D;

namespace MuLauncher.Ui.Scene;

/// <summary>The header's art in two states, asleep (dark, almost without color) and lit, and everything between.</summary>
internal sealed class Backdrop
{
    private const double SleepingColor = 0.12;
    private const double SleepingLight = 0.26;

    private readonly int _stride;
    private readonly int[] _lit;
    private readonly int[] _asleep;

    /// <summary>
    /// `overscan` is how far the art can move to each side without showing its edge. Between `fadeTop` and `fadeBottom`
    /// it melts into the panel; under that there is only the panel's color, whatever the light.
    /// </summary>
    public Backdrop(Image? art, int width, int height, int barHeight, int overscan, int fadeTop, int fadeBottom)
    {
        Overscan = overscan;
        _stride = width + 2 * overscan;
        using var canvas = new LightCanvas(_stride, height);
        using (var graphics = Graphics.FromImage(canvas.Picture))
        {
            PaintArt(graphics, art, new Rectangle(0, 0, _stride, height), barHeight);
        }

        _lit = new int[_stride * height];
        _asleep = new int[_stride * height];
        for (var y = 0; y < height; y++)
        {
            var toPanel = Math.Clamp((y - fadeTop) / (double)(fadeBottom - fadeTop), 0, 1);
            var row = canvas.Row(y);
            for (var x = 0; x < _stride; x++)
            {
                var pixel = Blend(row[x], LauncherTheme.Panel.ToArgb(), (int)(toPanel * 256));
                _lit[y * _stride + x] = pixel;
                _asleep[y * _stride + x] = Blend(Asleep(pixel), LauncherTheme.Panel.ToArgb(), (int)(toPanel * 256));
            }
        }
    }

    public int Overscan { get; }

    /// <summary>`light` 0 is asleep, 1 is lit; `shift` moves the art sideways within the overscan.</summary>
    public void CopyTo(LightCanvas canvas, double light, int shift)
    {
        var amount = (int)(Math.Clamp(light, 0, 1) * 256);
        var left = Overscan + Math.Clamp(shift, -Overscan, Overscan);
        Parallel.For(0, canvas.Height, y =>
        {
            var target = canvas.Row(y);
            var lit = _lit.AsSpan(y * _stride + left, canvas.Width);
            if (amount == 256)
            {
                lit.CopyTo(target);
                return;
            }

            var asleep = _asleep.AsSpan(y * _stride + left, canvas.Width);
            for (var x = 0; x < target.Length; x++)
            {
                target[x] = Blend(asleep[x], lit[x], amount);
            }
        });
    }

    /// <summary>Takes the scene's lights back from `top` on, until at `bottom` only the art is left.</summary>
    public void Quench(LightCanvas canvas, double light, int shift, int top, int bottom)
    {
        var amount = (int)(Math.Clamp(light, 0, 1) * 256);
        var left = Overscan + Math.Clamp(shift, -Overscan, Overscan);
        for (var y = top; y < canvas.Height; y++)
        {
            var quenched = (int)(256 * Math.Min(1, (y - top) / (double)(bottom - top)));
            var target = canvas.Row(y);
            for (var x = 0; x < target.Length; x++)
            {
                var index = y * _stride + left + x;
                target[x] = Blend(target[x], Blend(_asleep[index], _lit[index], amount), quenched);
            }
        }
    }

    private static void PaintArt(Graphics graphics, Image? art, Rectangle bounds, int barHeight)
    {
        if (art is null)
        {
            LauncherTheme.PaintPlainHeader(graphics, bounds, barHeight);
            return;
        }

        graphics.InterpolationMode = InterpolationMode.HighQualityBicubic;
        graphics.PixelOffsetMode = PixelOffsetMode.HighQuality;
        graphics.DrawImage(art, bounds);
    }

    private static int Asleep(int pixel)
    {
        int red = (pixel >> 16) & 255, green = (pixel >> 8) & 255, blue = pixel & 255;
        var grey = (red * 0.3 + green * 0.59 + blue * 0.11) * SleepingLight;
        return ((int)(grey * 0.8 + red * SleepingColor) << 16) | ((int)(grey * 0.95 + green * SleepingColor) << 8) | Math.Min(255, (int)(grey * 1.3 + blue * SleepingColor));
    }

    // Two channels at a time: red and blue never touch each other's bits.
    private static int Blend(int from, int to, int amount)
    {
        const int RedBlue = 0xFF00FF;
        const int Green = 0x00FF00;
        var redBlue = (((from & RedBlue) * (256 - amount) + (to & RedBlue) * amount) >>> 8) & RedBlue;
        var green = (((from & Green) * (256 - amount) + (to & Green) * amount) >>> 8) & Green;
        return redBlue | green;
    }
}
