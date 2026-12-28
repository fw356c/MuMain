namespace MuLauncher.Ui;

/// <summary>A group of the options window; the chosen one has the crimson mark and the lit text.</summary>
internal sealed class GroupTab : InteractiveControl
{
    private const int MarkWidth = 3;
    private const int TextLeft = 20;
    private bool _selected;

    public GroupTab()
    {
        Font = LauncherTheme.BodyFont(10f, FontStyle.Bold);
        AccessibleRole = AccessibleRole.PageTab;
    }

    [System.ComponentModel.DesignerSerializationVisibility(System.ComponentModel.DesignerSerializationVisibility.Hidden)]
    public bool Selected
    {
        get => _selected;
        set
        {
            _selected = value;
            Invalidate();
        }
    }

    protected override void OnPaint(PaintEventArgs pevent)
    {
        var graphics = pevent.Graphics;
        if (Selected || Hovered)
        {
            using var fill = new SolidBrush(Selected ? LauncherTheme.PanelRaised : Color.FromArgb(120, LauncherTheme.PanelRaised));
            graphics.FillRectangle(fill, ClientRectangle);
        }

        if (Selected)
        {
            using var mark = new SolidBrush(LauncherTheme.CrimsonLight);
            graphics.FillRectangle(mark, 0, 0, LogicalToDeviceUnits(MarkWidth), Height);
        }

        var left = LogicalToDeviceUnits(TextLeft);
        TextRenderer.DrawText(graphics, Text, Font, new Rectangle(left, 0, Width - left, Height),
            Selected ? LauncherTheme.GoldLight : LauncherTheme.TextDim, TextFormatFlags.Left | TextFormatFlags.VerticalCenter);
        PaintFocus(graphics);
    }
}
