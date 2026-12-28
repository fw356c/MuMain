namespace MuLauncher.Ui.Scene;

/// <summary>Short arcs that leap now and then from the mage's hand.</summary>
internal sealed class LightningArc
{
    private const double Life = 0.22;
    private const int Segments = 9;
    private static readonly Color Light = Color.FromArgb(120, 170, 255);

    private readonly Random _random = new();
    private PointF[] _points = [];
    private double _age = Life;
    private double _wait = 1.5;

    public void Advance(double seconds, double energy, PointF hand)
    {
        _age += seconds;
        _wait -= seconds * energy;
        if (_wait > 0)
        {
            return;
        }

        _wait = 1.2 + _random.NextDouble() * 2.8;
        _age = 0;
        var angle = -Math.PI * 0.62 + _random.NextDouble() * Math.PI * 0.75;
        var length = 60 + _random.NextDouble() * 70;
        _points = Enumerable.Range(0, Segments + 1).Select(index =>
        {
            var along = index / (double)Segments;
            var jitter = index == 0 ? 0 : (_random.NextDouble() - 0.5) * 20;
            return new PointF(
                (float)(hand.X + Math.Cos(angle) * length * along - Math.Sin(angle) * jitter),
                (float)(hand.Y + Math.Sin(angle) * length * along + Math.Cos(angle) * jitter));
        }).ToArray();
    }

    public void Draw(LightCanvas canvas, double scale)
    {
        if (_age >= Life || _points.Length == 0)
        {
            return;
        }

        var strength = 1 - _age / Life;
        canvas.AddGlow(_points[0].X * scale, _points[0].Y * scale, 90 * scale, Light, strength * 0.6);
        for (var index = 1; index < _points.Length; index++)
        {
            DrawSegment(canvas, _points[index - 1], _points[index], scale, strength * (1 - 0.6 * index / _points.Length));
        }
    }

    private static void DrawSegment(LightCanvas canvas, PointF from, PointF to, double scale, double strength)
    {
        var steps = Math.Max(1, (int)(Math.Max(Math.Abs(to.X - from.X), Math.Abs(to.Y - from.Y)) * scale));
        for (var step = 0; step < steps; step++)
        {
            var along = step / (double)steps;
            var x = double.Lerp(from.X, to.X, along) * scale;
            var y = double.Lerp(from.Y, to.Y, along) * scale;
            canvas.AddGlow(x, y, 6 * scale, Light, strength * 0.16);
            canvas.AddGlow(x, y, 1.4 * scale, Color.White, strength * 0.9);
        }
    }
}
