using System.Drawing.Drawing2D;

namespace MuLauncher.Ui;

/// <summary>The site's two buttons: crimson for the window's main action, night blue with a crimson edge for the others.</summary>
internal sealed class ThemeButton : InteractiveControl
{
    private const float GleamSlant = 0.5f;

    public ThemeButton()
    {
        Font = LauncherTheme.BodyFont(10f, FontStyle.Bold);
    }

    /// <summary>The window's main action (Jogar, Salvar).</summary>
    [System.ComponentModel.DesignerSerializationVisibility(System.ComponentModel.DesignerSerializationVisibility.Hidden)]
    public bool Primary { get; set; }

    /// <summary>Light inside the button, 0 to 1: Jogar breathes while the game is ready.</summary>
    [System.ComponentModel.DesignerSerializationVisibility(System.ComponentModel.DesignerSerializationVisibility.Hidden)]
    public double Glow { get; set; }

    /// <summary>A gleam crossing the button, 0 to 1; at either end there is none.</summary>
    [System.ComponentModel.DesignerSerializationVisibility(System.ComponentModel.DesignerSerializationVisibility.Hidden)]
    public double Gleam { get; set; }

    protected override void OnPaint(PaintEventArgs pevent)
    {
        var graphics = pevent.Graphics;
        var bounds = new Rectangle(0, 0, Width - 1, Height - 1);
        var (top, bottom, border, text) = ColorsForState();
        using (var fill = new LinearGradientBrush(ClientRectangle, top, bottom, LinearGradientMode.Vertical))
        {
            graphics.FillRectangle(fill, bounds);
        }

        if (Primary && Enabled)
        {
            PaintLight(graphics);
        }

        using (var pen = new Pen(border))
        {
            graphics.DrawRectangle(pen, bounds);
        }

        if (Primary)
        {
            LauncherTheme.DrawTitleText(graphics, Text, Font, bounds, text);
        }
        else
        {
            TextRenderer.DrawText(graphics, Text, Font, bounds, text, TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter);
        }

        PaintFocus(graphics);
    }

    private void PaintLight(Graphics graphics)
    {
        if (Glow > 0)
        {
            using var shape = new GraphicsPath();
            shape.AddEllipse(-Width / 4, Height / 4, Width * 3 / 2, Height * 3 / 2);
            using var light = new PathGradientBrush(shape)
            {
                CenterColor = Color.FromArgb((int)(170 * Math.Min(1, Glow)), LauncherTheme.EmberLight),
                SurroundColors = [Color.FromArgb(0, LauncherTheme.EmberLight)],
            };
            graphics.FillPath(light, shape);
        }

        if (Gleam is <= 0 or >= 1)
        {
            return;
        }

        var half = Height * 0.6f;
        var center = (float)(Gleam * (Width + 6 * half)) - 3 * half;
        var band = new RectangleF(-half, 0, 2 * half, Height);
        using var gleam = new LinearGradientBrush(band, Color.Transparent, Color.Transparent, LinearGradientMode.Horizontal)
        {
            InterpolationColors = new ColorBlend
            {
                Colors = [Color.FromArgb(0, Color.White), Color.FromArgb(95, Color.White), Color.FromArgb(0, Color.White)],
                Positions = [0f, 0.5f, 1f],
            },
        };
        var state = graphics.Save();
        graphics.TranslateTransform(center + GleamSlant * Height / 2, 0);
        using (var slant = new Matrix(1, 0, -GleamSlant, 1, 0, 0))
        {
            graphics.MultiplyTransform(slant);
        }

        graphics.FillRectangle(gleam, RectangleF.Inflate(band, -1, 0));
        graphics.Restore(state);
    }

    private (Color Top, Color Bottom, Color Border, Color Text) ColorsForState()
    {
        if (!Enabled)
        {
            return (LauncherTheme.PanelRaised, LauncherTheme.Panel, LauncherTheme.Line, LauncherTheme.TextDim);
        }

        if (Primary)
        {
            var top = Hovered ? LauncherTheme.CrimsonLight : LauncherTheme.Crimson;
            return Pressed
                ? (LauncherTheme.CrimsonDark, LauncherTheme.Crimson, LauncherTheme.CrimsonLight, Color.White)
                : (top, LauncherTheme.CrimsonDark, LauncherTheme.CrimsonLight, Color.White);
        }

        var fill = Hovered && !Pressed ? LauncherTheme.Line : LauncherTheme.PanelRaised;
        return (fill, LauncherTheme.Panel, LauncherTheme.Crimson, LauncherTheme.Text);
    }
}
