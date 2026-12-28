using System.Drawing.Drawing2D;

namespace MuLauncher.Ui;

/// <summary>Minimize or close, for the windows without a system frame. Opaque: the art moves behind it.</summary>
internal sealed class WindowButton : InteractiveControl
{
    private const int GlyphSize = 10;
    private readonly bool _closes;

    public WindowButton(bool closes)
    {
        _closes = closes;
        AccessibleName = closes ? "Fechar" : "Minimizar";
        TabStop = false;
    }

    protected override void OnPaint(PaintEventArgs pevent)
    {
        var graphics = pevent.Graphics;
        var background = Hovered && _closes ? LauncherTheme.Crimson : Hovered ? LauncherTheme.Line : LauncherTheme.Night;
        using (var fill = new SolidBrush(background))
        {
            graphics.FillRectangle(fill, ClientRectangle);
        }

        var size = LogicalToDeviceUnits(GlyphSize);
        var glyph = new Rectangle((Width - size) / 2, (Height - size) / 2, size, size);
        graphics.SmoothingMode = SmoothingMode.AntiAlias;
        using var pen = new Pen(LauncherTheme.Text, LogicalToDeviceUnits(1) + 0.4f);
        if (!_closes)
        {
            graphics.DrawLine(pen, glyph.Left, glyph.Bottom, glyph.Right, glyph.Bottom);
            return;
        }

        graphics.DrawLine(pen, glyph.Left, glyph.Top, glyph.Right, glyph.Bottom);
        graphics.DrawLine(pen, glyph.Right, glyph.Top, glyph.Left, glyph.Bottom);
    }
}
