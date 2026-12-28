using System.Drawing.Drawing2D;

namespace MuLauncher.Ui;

/// <summary>A progress bar with a gold fill on a dark groove; <see cref="Fraction"/> runs from 0 to 1.</summary>
internal sealed class ThemeProgressBar : Control
{
    private const int GleamLength = 120;
    private double _fraction;

    public ThemeProgressBar()
    {
        SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.ResizeRedraw, true);
        SetStyle(ControlStyles.Selectable, false);
        AccessibleRole = AccessibleRole.ProgressBar;
        AccessibleName = "Progresso da atualização";
    }

    [System.ComponentModel.DesignerSerializationVisibility(System.ComponentModel.DesignerSerializationVisibility.Hidden)]
    public double Fraction
    {
        get => _fraction;
        set
        {
            var clamped = Math.Clamp(double.IsNaN(value) ? 0 : value, 0, 1);
            if (clamped == _fraction)
            {
                return;
            }

            _fraction = clamped;
            AccessibleDescription = $"{clamped:0%}";
            Invalidate();
        }
    }

    /// <summary>The light travelling along the fill while files arrive, 0 to 1; negative for none.</summary>
    [System.ComponentModel.DesignerSerializationVisibility(System.ComponentModel.DesignerSerializationVisibility.Hidden)]
    public double Gleam { get; set; } = -1;

    protected override void OnPaint(PaintEventArgs e)
    {
        var graphics = e.Graphics;
        using (var groove = new SolidBrush(LauncherTheme.PanelRaised))
        {
            graphics.FillRectangle(groove, ClientRectangle);
        }

        var fillWidth = (int)Math.Round(Width * _fraction);
        if (fillWidth > 0)
        {
            using var gold = new LinearGradientBrush(ClientRectangle, LauncherTheme.GoldDark, LauncherTheme.Gold, LinearGradientMode.Horizontal);
            graphics.FillRectangle(gold, 0, 0, fillWidth, Height);
            PaintGleam(graphics, fillWidth);
        }

        using var border = new Pen(LauncherTheme.Line);
        graphics.DrawRectangle(border, 0, 0, Width - 1, Height - 1);
    }

    private void PaintGleam(Graphics graphics, int fillWidth)
    {
        if (Gleam < 0)
        {
            return;
        }

        var length = LogicalToDeviceUnits(GleamLength);
        var band = new Rectangle((int)(Gleam * (fillWidth + length)) - length, 0, length, Height);
        graphics.SetClip(new Rectangle(0, 0, fillWidth, Height));
        using var light = new LinearGradientBrush(band, Color.FromArgb(0, Color.White), Color.FromArgb(190, LauncherTheme.GoldLight), LinearGradientMode.Horizontal);
        graphics.FillRectangle(light, Rectangle.Inflate(band, -1, 0));
        graphics.ResetClip();
    }
}
