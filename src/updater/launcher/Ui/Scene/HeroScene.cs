namespace MuLauncher.Ui.Scene;

/// <summary>
/// The launcher's living header. It opens with a cold and a hot light meeting in the middle; the art then lights up as
/// far as the update has come (<see cref="Light"/>), and a finished update sets it ablaze (<see cref="Ignite"/>). Fully
/// lit, the skull of the logo opens its eyes.
/// </summary>
internal sealed class HeroScene : IDisposable
{
    public const int Width = 960;
    public const int Height = 370;
    /// <summary>What moves: under this line the picture never changes.</summary>
    public const int LivingHeight = 332;
    private const int ArtHeight = 302;
    private const int BarHeight = Height - ArtHeight;
    private const int FadeTop = 310;
    private const int TitleTop = 44;
    private const int TitleHeight = 76;
    private const int TitleSize = 46;
    private static readonly Rectangle LogoArea = new(290, 24, 380, 212);
    private const int Overscan = 10;

    private const double MeetingTime = 0.75;
    private const double TitleFadeTime = 0.6;
    private const double IntroEnd = MeetingTime + TitleFadeTime;
    private const double LightSpeed = 2.2;
    private const double PointerSpeed = 3;
    private const double FlashTime = 0.7;
    private const double GleamTime = 1.3;
    // The eyes flare, falter and stay lit: each moment in seconds and how bright they are then.
    private static readonly (double Time, double Strength)[] EyesOpening = [(0, 0), (0.45, 1), (0.65, 0.35), (0.95, 1), (1.5, 0.7)];
    private const double LeaveTime = 0.45;

    // Where the art's own lights are, at 100% scale.
    private static readonly PointF Hand = new(34, 268);
    private static readonly PointF Clash = new(480, ArtHeight);
    private static readonly PointF Flare = new(634, ArtHeight);
    private static readonly PointF DragonEye = new(742, 31);
    private static readonly Color ColdLight = Color.FromArgb(90, 160, 255);
    private static readonly Color HotLight = Color.FromArgb(255, 60, 60);
    private static readonly Color GoldLight = Color.FromArgb(255, 214, 150);

    private readonly EmberField _embers = new();
    private readonly SmokeBand _smoke = new();
    private readonly LightningArc _lightning = new();
    private readonly bool _hasArt;
    private readonly double _scale;
    private readonly LightCanvas _canvas;
    private readonly Backdrop _backdrop;
    private readonly SceneTitle _title;

    private double _time;
    private double _light;
    private double _pointer;
    private double _flash;
    private double _gleam = 1;
    private double _nextGleam = double.MaxValue;
    private double _leaving = -1;
    private double _eyesTime;

    public HeroScene(Image? art, Image? logo, string title, double scale)
    {
        _hasArt = art is not null;
        _scale = scale;
        _canvas = new LightCanvas(Scaled(Width), Scaled(Height));
        _backdrop = new Backdrop(art, _canvas.Width, _canvas.Height, Scaled(BarHeight), Scaled(Overscan), Scaled(FadeTop), Scaled(LivingHeight));
        _title = logo is not null
            ? new SceneTitle(logo, new Rectangle(Scaled(LogoArea.X), Scaled(LogoArea.Y), Scaled(LogoArea.Width), Scaled(LogoArea.Height)))
            : new SceneTitle(title, Scaled(TitleSize), new Rectangle(0, Scaled(TitleTop), _canvas.Width, Scaled(TitleHeight)));
        // The window may paint before the first frame.
        Render();
    }

    public Image Picture => _canvas.Picture;

    /// <summary>How awake the art should be, 0 to 1; the scene moves there smoothly.</summary>
    public double Light { get; set; }

    /// <summary>The pointer across the window, -1 to 1: the art and the embers give way to it.</summary>
    public double Pointer { get; set; }

    /// <summary>In the opening, a flash or the closing: the moments that need every frame.</summary>
    public bool IsInFullSwing => _time < IntroEnd || _flash > 0 || _leaving >= 0;

    /// <summary>True once the closing flash has played.</summary>
    public bool HasLeft => _leaving >= LeaveTime;

    /// <summary>The update is done: a flash from the ornament, embers and a gleam along the title.</summary>
    public void Ignite()
    {
        Light = 1;
        if (_time < IntroEnd)
        {
            // Already up to date: the opening's own flash is enough.
            _nextGleam = IntroEnd;
            return;
        }

        _flash = 1;
        _gleam = 0;
        _embers.Burst(Clash.X, Clash.Y, 90);
    }

    /// <summary>The game is starting: everything goes up in light.</summary>
    public void Leave()
    {
        _leaving = 0;
        _embers.Burst(Clash.X, Clash.Y, 120);
    }

    /// <summary>For players who turned animations off in Windows: the final state at once.</summary>
    public void ShowStill()
    {
        _time = IntroEnd;
        _light = Light;
        _eyesTime = Light >= 1 ? EyesOpening[^1].Time : 0;
        Render();
    }

    public void Advance(double seconds)
    {
        var before = _time;
        _time += seconds;
        if (before < MeetingTime && _time >= MeetingTime)
        {
            _flash = Math.Max(_flash, 0.8);
            _embers.Burst(Clash.X, Clash.Y, 60);
        }

        var target = _time < MeetingTime ? 0 : Light;
        _light += (target - _light) * Math.Min(1, LightSpeed * seconds);
        _pointer += (Pointer - _pointer) * Math.Min(1, PointerSpeed * seconds);
        _flash = Math.Max(0, _flash - seconds / FlashTime);
        AdvanceGleam(seconds);
        _eyesTime = Light >= 1 && _time >= IntroEnd ? _eyesTime + seconds : 0;
        if (_leaving >= 0)
        {
            _leaving += seconds;
        }

        _embers.Advance(seconds, _light, Width, ArtHeight);
        _lightning.Advance(seconds, _hasArt ? _light : 0, Hand);
        Render();
    }

    public void Dispose()
    {
        _title.Dispose();
        _canvas.Dispose();
    }

    private void AdvanceGleam(double seconds)
    {
        if (_time >= _nextGleam)
        {
            _gleam = 0;
            _nextGleam = double.MaxValue;
        }

        _gleam = Math.Min(1, _gleam + seconds / GleamTime);
    }

    private void Render()
    {
        var shift = (int)Math.Round(_pointer * _backdrop.Overscan);
        _backdrop.CopyTo(_canvas, _light, shift);
        if (_hasArt)
        {
            DrawArtLights(-shift);
        }

        _smoke.Draw(_canvas, _scale, _time, _light, Scaled(150), Scaled(ArtHeight));
        _embers.Draw(_canvas, _scale, -_pointer * 16 * _scale);
        _lightning.Draw(_canvas, _scale);
        DrawMeetingLights();
        _title.Draw(_canvas, (_time - MeetingTime) / TitleFadeTime, _gleam, _scale);
        _title.DrawEyes(_canvas, EyesStrength(), _scale);
        Glow(Clash, 330, GoldLight, _flash * _flash * 0.75);
        Glow(Clash, 110, Color.White, _flash * _flash);
        if (_leaving >= 0)
        {
            var progress = Math.Min(1, _leaving / LeaveTime);
            Glow(Clash, 300 + 900 * progress, GoldLight, progress * 1.1);
        }

        _backdrop.Quench(_canvas, _light, shift, Scaled(ArtHeight + 2), Scaled(LivingHeight));
    }

    private double EyesStrength()
    {
        for (var index = 1; index < EyesOpening.Length; index++)
        {
            var (start, from) = EyesOpening[index - 1];
            var (end, to) = EyesOpening[index];
            if (_eyesTime < end)
            {
                return from + (to - from) * (_eyesTime - start) / (end - start);
            }
        }

        return EyesOpening[^1].Strength;
    }

    // The lights already painted in the art breathe, each at its own pace.
    private void DrawArtLights(int shift)
    {
        var sway = shift / _scale;
        Glow(Hand, 105, ColdLight, _light * (0.24 + 0.16 * Math.Sin(_time * 2.3)), sway);
        Glow(Flare, 130, HotLight, _light * (0.22 + 0.13 * Math.Sin(_time * 1.6 + 1)), sway);
        var stare = _light * (0.5 + 0.5 * Math.Sin(_time * 1.1));
        Glow(DragonEye, 20, HotLight, stare * 0.7, sway);
        Glow(DragonEye, 5, GoldLight, stare, sway);
    }

    // The opening: a cold light from the left and a hot one from the right, along the ornament's line.
    private void DrawMeetingLights()
    {
        if (_time >= MeetingTime)
        {
            return;
        }

        const int Trail = 70;
        const double TrailLength = 0.34;
        var flight = _time / MeetingTime;
        for (var index = Trail - 1; index >= 0; index--)
        {
            var behind = index / (double)Trail;
            var moment = Math.Max(0, flight - behind * TrailLength);
            var reach = moment * moment * Clash.X;
            var fade = (1 - behind) * (1 - behind);
            DrawMeetingLight(reach, 3 + 9 * fade, ColdLight, fade * 0.4);
            DrawMeetingLight(Width - reach, 3 + 9 * fade, HotLight, fade * 0.4);
        }

        var head = flight * flight * Clash.X;
        DrawMeetingLight(head, 110, ColdLight, 0.4);
        DrawMeetingLight(Width - head, 110, HotLight, 0.4);
        DrawMeetingLight(head, 6, Color.White, 1);
        DrawMeetingLight(Width - head, 6, Color.White, 1);
    }

    private void DrawMeetingLight(double x, double radius, Color color, double strength) =>
        Glow(new PointF((float)x, Clash.Y), radius, color, strength);

    private void Glow(PointF center, double radius, Color color, double strength, double sway = 0) =>
        _canvas.AddGlow((center.X + sway) * _scale, center.Y * _scale, radius * _scale, color, strength);

    private int Scaled(int value) => (int)Math.Round(value * _scale);
}
