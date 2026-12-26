using System.Drawing.Drawing2D;

namespace MuLauncher.Ui;

/// <summary>A progress bar with a gold fill on a dark groove; <see cref="Fraction"/> runs from 0 to 1.</summary>
internal sealed class GoldProgressBar : Control
{
    private double _fraction;

    public GoldProgressBar()
    {
        SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.ResizeRedraw, true);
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
            Invalidate();
        }
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        var graphics = e.Graphics;
        var groove = new Rectangle(0, 0, Width - 1, Height - 1);
        using (var dark = new SolidBrush(Color.FromArgb(10, 9, 8)))
        {
            graphics.FillRectangle(dark, groove);
        }

        var fillWidth = (int)Math.Round((groove.Width - 1) * _fraction);
        if (fillWidth > 0)
        {
            var fill = new Rectangle(1, 1, fillWidth, groove.Height - 1);
            using var gold = new LinearGradientBrush(fill, LauncherTheme.GoldLight, LauncherTheme.GoldDark, LinearGradientMode.Vertical);
            graphics.FillRectangle(gold, fill);
        }

        using var border = new Pen(LauncherTheme.GoldDark);
        graphics.DrawRectangle(border, groove);
    }
}
