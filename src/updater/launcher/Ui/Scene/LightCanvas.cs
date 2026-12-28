using System.Drawing.Imaging;
using System.Runtime.InteropServices;

namespace MuLauncher.Ui.Scene;

/// <summary>
/// A picture whose pixels the scene writes itself, because GDI+ can't add light to light: glows, embers and smoke
/// brighten what is under them instead of covering it.
/// </summary>
internal sealed class LightCanvas : IDisposable
{
    private readonly int[] _pixels;
    private readonly GCHandle _pin;

    public LightCanvas(int width, int height)
    {
        Width = width;
        Height = height;
        _pixels = new int[width * height];
        _pin = GCHandle.Alloc(_pixels, GCHandleType.Pinned);
        Picture = new Bitmap(width, height, width * sizeof(int), PixelFormat.Format32bppRgb, _pin.AddrOfPinnedObject());
    }

    public int Width { get; }

    public int Height { get; }

    /// <summary>The same pixels as a bitmap: drawing on either changes both.</summary>
    public Bitmap Picture { get; }

    public Span<int> Row(int y) => _pixels.AsSpan(y * Width, Width);

    /// <summary>Adds a round light; `strength` 1 gives the full color in the middle.</summary>
    public void AddGlow(double centerX, double centerY, double radius, Color color, double strength)
    {
        if (strength <= 0 || radius <= 0)
        {
            return;
        }

        var top = Math.Max(0, (int)(centerY - radius));
        var bottom = Math.Min(Height - 1, (int)(centerY + radius) + 1);
        var left = Math.Max(0, (int)(centerX - radius));
        var right = Math.Min(Width - 1, (int)(centerX + radius) + 1);
        var perSquare = 1 / (radius * radius);
        for (var y = top; y <= bottom; y++)
        {
            var row = Row(y);
            var squareY = (y - centerY) * (y - centerY);
            for (var x = left; x <= right; x++)
            {
                var falloff = 1 - ((x - centerX) * (x - centerX) + squareY) * perSquare;
                if (falloff > 0)
                {
                    row[x] = Add(row[x], color, (int)(falloff * falloff * strength * 256));
                }
            }
        }
    }

    /// <summary>`pixel` plus `color` times `amount` / 256, each channel stopping at white.</summary>
    public static int Add(int pixel, Color color, int amount)
    {
        var red = Math.Min(255, ((pixel >> 16) & 255) + ((color.R * amount) >> 8));
        var green = Math.Min(255, ((pixel >> 8) & 255) + ((color.G * amount) >> 8));
        var blue = Math.Min(255, (pixel & 255) + ((color.B * amount) >> 8));
        return (red << 16) | (green << 8) | blue;
    }

    public void Dispose()
    {
        Picture.Dispose();
        _pin.Free();
    }
}
