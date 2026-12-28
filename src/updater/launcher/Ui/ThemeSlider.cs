using System.Drawing.Drawing2D;

namespace MuLauncher.Ui;

/// <summary>A slider for a whole number: mouse, wheel, arrows, Home and End.</summary>
internal sealed class ThemeSlider : Control
{
    private const int KnobSize = 16;
    private const int TrackHeight = 4;
    private readonly int _min;
    private readonly int _max;
    private int _value;

    public ThemeSlider(int min, int max)
    {
        SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.Selectable | ControlStyles.SupportsTransparentBackColor, true);
        _min = min;
        _max = max;
        _value = min;
        TabStop = true;
        BackColor = Color.Transparent;
        Cursor = Cursors.Hand;
        AccessibleRole = AccessibleRole.Slider;
    }

    public event EventHandler? ValueChanged;

    [System.ComponentModel.DesignerSerializationVisibility(System.ComponentModel.DesignerSerializationVisibility.Hidden)]
    public int Value
    {
        get => _value;
        set
        {
            var clamped = Math.Clamp(value, _min, _max);
            if (clamped == _value)
            {
                return;
            }

            _value = clamped;
            AccessibleDescription = $"{clamped}";
            Invalidate();
            ValueChanged?.Invoke(this, EventArgs.Empty);
        }
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        var graphics = e.Graphics;
        graphics.SmoothingMode = SmoothingMode.AntiAlias;
        var knob = LogicalToDeviceUnits(KnobSize);
        var height = LogicalToDeviceUnits(TrackHeight);
        var travel = Width - knob - 1;
        var x = (int)((long)travel * (_value - _min) / Math.Max(1, _max - _min));
        using (var track = new SolidBrush(LauncherTheme.ControlLine))
        {
            graphics.FillRectangle(track, knob / 2, (Height - height) / 2, travel, height);
        }

        using (var filled = new SolidBrush(LauncherTheme.CrimsonLight))
        {
            graphics.FillRectangle(filled, knob / 2, (Height - height) / 2, x, height);
        }

        using var fill = new SolidBrush(LauncherTheme.Text);
        graphics.FillEllipse(fill, x, (Height - knob) / 2, knob, knob);
        if (Focused)
        {
            using var edge = new Pen(LauncherTheme.Gold, LogicalToDeviceUnits(2));
            graphics.DrawEllipse(edge, x + 1, (Height - knob) / 2 + 1, knob - 2, knob - 2);
        }
    }

    protected override bool IsInputKey(Keys keyData) => keyData is Keys.Left or Keys.Right or Keys.Up or Keys.Down || base.IsInputKey(keyData);

    protected override void OnKeyDown(KeyEventArgs e)
    {
        Value = e.KeyCode switch
        {
            Keys.Left or Keys.Down => Value - 1,
            Keys.Right or Keys.Up => Value + 1,
            Keys.Home => _min,
            Keys.End => _max,
            _ => Value,
        };
        base.OnKeyDown(e);
    }

    protected override void OnMouseDown(MouseEventArgs e)
    {
        Focus();
        MoveTo(e);
        base.OnMouseDown(e);
    }

    protected override void OnMouseMove(MouseEventArgs e)
    {
        MoveTo(e);
        base.OnMouseMove(e);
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

    private void MoveTo(MouseEventArgs e)
    {
        if (e.Button != MouseButtons.Left)
        {
            return;
        }

        var knob = LogicalToDeviceUnits(KnobSize);
        var travel = Math.Max(1, Width - knob);
        Value = _min + (int)Math.Round((double)(e.X - knob / 2) * (_max - _min) / travel);
    }
}
