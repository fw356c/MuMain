namespace MuLauncher.Ui.Scene;

/// <summary>Lit smoke drifting along the foot of the art, blue on the left and crimson on the right.</summary>
internal sealed class SmokeBand
{
    private const int TileSize = 256;
    private const int TileMask = TileSize - 1;
    private const int Octaves = 4;
    private const int FirstCells = 4;
    private const int Seed = 2;
    // Two noises multiplied: below this product there is no smoke, so it breaks into wisps.
    private const int Threshold = 11500;
    private static readonly Color Cold = Color.FromArgb(70, 120, 255);
    private static readonly Color Warm = Color.FromArgb(255, 44, 70);

    private readonly byte[] _noise = BuildNoise();

    public void Draw(LightCanvas canvas, double scale, double seconds, double energy, int top, int bottom)
    {
        if (energy <= 0)
        {
            return;
        }

        var step = 256 * 0.55 / scale;
        Parallel.For(top, bottom, y =>
        {
            var row = canvas.Row(y);
            var height = (y - top) / (double)(bottom - top);
            var weight = height * height * energy * 1.5;
            var firstRow = ((int)(y * step / 256 * 1.6 + seconds * 16) & TileMask) * TileSize;
            var secondRow = ((int)(y * step / 256 * 1.1 + seconds * 9) & TileMask) * TileSize;
            var first = (int)(seconds * 11 * 256);
            var second = (int)(-seconds * 15 * 256);
            for (var x = 0; x < row.Length; x++)
            {
                var along = (int)(x * step);
                var density = _noise[firstRow + (((along + first) >> 8) & TileMask)] * _noise[secondRow + (((along * 3 / 4 + second) >> 8) & TileMask)] - Threshold;
                if (density <= 0)
                {
                    continue;
                }

                var warmth = x / (double)row.Length;
                var strength = density / 200.0 * weight;
                row[x] = LightCanvas.Add(LightCanvas.Add(row[x], Cold, (int)(strength * Math.Max(0, 1 - warmth * 1.5))), Warm, (int)(strength * Math.Max(0, warmth * 1.5 - 0.5)));
            }
        });
    }

    // Value noise that repeats at the tile's edges, so the smoke never shows a seam.
    private static byte[] BuildNoise()
    {
        var random = new Random(Seed);
        var sum = new double[TileSize * TileSize];
        var weight = 0.5;
        for (int octave = 0, cells = FirstCells; octave < Octaves; octave++, cells *= 2, weight /= 2)
        {
            var grid = new double[cells * cells];
            for (var index = 0; index < grid.Length; index++)
            {
                grid[index] = random.NextDouble();
            }

            AddOctave(sum, grid, cells, weight);
        }

        return sum.Select(value => (byte)Math.Clamp(value * 272, 0, 255)).ToArray();
    }

    private static void AddOctave(double[] sum, double[] grid, int cells, double weight)
    {
        for (var index = 0; index < sum.Length; index++)
        {
            var x = (double)(index % TileSize) * cells / TileSize;
            var y = (double)(index / TileSize) * cells / TileSize;
            int left = (int)x, top = (int)y, right = (left + 1) % cells, bottom = (top + 1) % cells;
            double alongX = Smooth(x - left), alongY = Smooth(y - top);
            var upper = double.Lerp(grid[top * cells + left], grid[top * cells + right], alongX);
            var lower = double.Lerp(grid[bottom * cells + left], grid[bottom * cells + right], alongX);
            sum[index] += double.Lerp(upper, lower, alongY) * weight;
        }
    }

    private static double Smooth(double value) => value * value * (3 - 2 * value);
}
