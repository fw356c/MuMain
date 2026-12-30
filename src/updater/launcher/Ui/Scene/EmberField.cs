namespace MuLauncher.Ui.Scene;

/// <summary>The air over the art, as on the site: flakes of ice come down on the mage's side, embers rise on the red knight's.</summary>
internal sealed class EmberField
{
    private const int Capacity = 260;
    private const double PerSecond = 26;
    private const double ColdSide = 0.45;
    private const double FlakeStrength = 0.7;
    private const double Drag = 1.6;
    private const double BurstSpeed = 330;
    private static readonly Color Cold = Color.FromArgb(130, 190, 240);
    private static readonly Color Hot = Color.FromArgb(255, 96, 48);
    private static readonly Color Golden = Color.FromArgb(255, 196, 110);

    private readonly Random _random = new();
    private readonly List<Ember> _embers = new(Capacity);
    private double _pending;

    /// <summary>`energy` 0 lets nothing new appear. The scene is `width` x `height` at 100% scale.</summary>
    public void Advance(double seconds, double energy, int width, int height)
    {
        _pending += seconds * PerSecond * energy;
        for (; _pending >= 1; _pending--)
        {
            Appear(width, height);
        }

        for (var index = _embers.Count - 1; index >= 0; index--)
        {
            var ember = _embers[index];
            ember.Age += seconds;
            if (ember.Age >= ember.Life)
            {
                _embers.RemoveAt(index);
                continue;
            }

            var settle = Math.Min(1, Drag * seconds);
            ember.SpeedX += (Math.Sin(ember.Age * 1.7 + ember.Phase) * 14 - ember.SpeedX) * settle;
            ember.SpeedY += (-ember.Lift - ember.SpeedY) * settle;
            ember.X += ember.SpeedX * seconds;
            ember.Y += ember.SpeedY * seconds;
        }
    }

    /// <summary>Embers thrown out in every direction from one point.</summary>
    public void Burst(double x, double y, int count)
    {
        for (var index = 0; index < count; index++)
        {
            var angle = _random.NextDouble() * Math.PI * 2;
            var speed = BurstSpeed * (0.25 + _random.NextDouble());
            var color = index % 3 == 0 ? Golden : Math.Cos(angle) < 0 ? Cold : Hot;
            Add(x, y, Math.Cos(angle) * speed, Math.Sin(angle) * speed * 0.7, 0.9 + _random.NextDouble() * 1.6, color);
        }
    }

    /// <summary>`shift`: how far the pointer moves the nearest embers, in pixels.</summary>
    public void Draw(LightCanvas canvas, double scale, double shift)
    {
        foreach (var ember in _embers)
        {
            var progress = ember.Age / ember.Life;
            var flicker = ember.Lift < 0 ? 1 : 0.75 + 0.25 * Math.Sin(ember.Age * 17 + ember.Phase);
            var strength = Math.Min(1, progress * 8) * (1 - progress) * flicker * (ember.Lift < 0 ? FlakeStrength : 1);
            var x = ember.X * scale + shift * ember.Size;
            var y = ember.Y * scale;
            canvas.AddGlow(x, y, ember.Size * 6 * scale, ember.Color, strength * 0.45);
            canvas.AddGlow(x, y, ember.Size * 1.7 * scale, Color.White, strength);
        }
    }

    private void Appear(int width, int height)
    {
        var x = _random.NextDouble() * width;
        if (x < width * ColdSide)
        {
            Add(x, height * (_random.NextDouble() * 0.8 - 0.05), 0, 0, 4 + _random.NextDouble() * 4, Cold, falls: true);
            return;
        }

        var color = _random.Next(4) == 0 ? Golden : Hot;
        Add(x, height * (0.62 + _random.NextDouble() * 0.38), 0, 0, 2.5 + _random.NextDouble() * 3.5, color);
    }

    private void Add(double x, double y, double speedX, double speedY, double life, Color color, bool falls = false)
    {
        if (_embers.Count >= Capacity)
        {
            return;
        }

        _embers.Add(new Ember
        {
            X = x,
            Y = y,
            SpeedX = speedX,
            SpeedY = speedY,
            Life = life,
            Color = color,
            Size = 0.6 + _random.NextDouble() * 1.1,
            Lift = falls ? -(12 + _random.NextDouble() * 20) : 18 + _random.NextDouble() * 34,
            Phase = _random.NextDouble() * Math.PI * 2,
        });
    }

    private sealed class Ember
    {
        public required double X { get; set; }

        public required double Y { get; set; }

        public required double SpeedX { get; set; }

        public required double SpeedY { get; set; }

        public required double Life { get; init; }

        public required Color Color { get; init; }

        public required double Size { get; init; }

        public required double Lift { get; init; }

        public required double Phase { get; init; }

        public double Age { get; set; }
    }
}
