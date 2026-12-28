using System.Drawing.Drawing2D;

namespace MuLauncher.Ui;

/// <summary>A drop-down list in the launcher's colors; Windows would draw its frame and arrow in white.</summary>
internal sealed class ThemeComboBox : ComboBox
{
    private const int RowHeight = 22;
    private const int ArrowWidth = 26;
    private const int TextLeft = 6;

    public ThemeComboBox()
    {
        SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer, true);
        DropDownStyle = ComboBoxStyle.DropDownList;
        FlatStyle = FlatStyle.Flat;
        DrawMode = DrawMode.OwnerDrawFixed;
        ItemHeight = RowHeight;
        BackColor = LauncherTheme.PanelRaised;
        ForeColor = LauncherTheme.Text;
        Width = 230;
        Anchor = AnchorStyles.Left;
    }

    protected override void OnDrawItem(DrawItemEventArgs e)
    {
        if (e.Index < 0)
        {
            return;
        }

        var highlighted = (e.State & DrawItemState.Selected) != 0 && (e.State & DrawItemState.ComboBoxEdit) == 0;
        using (var fill = new SolidBrush(highlighted ? LauncherTheme.CrimsonDark : LauncherTheme.PanelRaised))
        {
            e.Graphics.FillRectangle(fill, e.Bounds);
        }

        DrawItemText(e.Graphics, GetItemText(Items[e.Index]), e.Bounds);
    }

    protected override void OnPaint(PaintEventArgs e) => PaintFrame(e.Graphics);

    protected override void OnSelectedIndexChanged(EventArgs e)
    {
        Invalidate();
        base.OnSelectedIndexChanged(e);
    }

    protected override void OnGotFocus(EventArgs e)
    {
        Invalidate();
        base.OnGotFocus(e);
    }

    protected override void OnLostFocus(EventArgs e)
    {
        Invalidate();
        base.OnLostFocus(e);
    }

    private void PaintFrame(Graphics graphics)
    {
        using (var fill = new SolidBrush(LauncherTheme.PanelRaised))
        {
            graphics.FillRectangle(fill, ClientRectangle);
        }

        var arrowWidth = LogicalToDeviceUnits(ArrowWidth);
        DrawItemText(graphics, Text, new Rectangle(0, 0, Width - arrowWidth, Height));
        var center = new PointF(Width - arrowWidth / 2f, Height / 2f);
        var half = LogicalToDeviceUnits(4);
        graphics.SmoothingMode = SmoothingMode.AntiAlias;
        using (var arrow = new Pen(LauncherTheme.Ice, LogicalToDeviceUnits(2)))
        {
            graphics.DrawLines(arrow, [new PointF(center.X - half, center.Y - half / 2f), new PointF(center.X, center.Y + half / 2f), new PointF(center.X + half, center.Y - half / 2f)]);
        }

        graphics.SmoothingMode = SmoothingMode.Default;
        using var border = new Pen(Focused ? LauncherTheme.GoldLight : LauncherTheme.ControlLine);
        graphics.DrawRectangle(border, 0, 0, Width - 1, Height - 1);
    }

    private void DrawItemText(Graphics graphics, string? text, Rectangle bounds)
    {
        var left = LogicalToDeviceUnits(TextLeft);
        var area = new Rectangle(bounds.X + left, bounds.Y, bounds.Width - left, bounds.Height);
        TextRenderer.DrawText(graphics, text, Font, area, LauncherTheme.Text, TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis);
    }
}
