using System.Globalization;

namespace MuLauncher.Ui;

/// <summary>A slider for a whole number from the setting's minimum to its maximum, with the number beside it.</summary>
internal sealed class RangeEditor : SettingEditor
{
    private readonly FlowLayoutPanel _panel = new() { AutoSize = true, BackColor = Color.Transparent, WrapContents = false, Anchor = AnchorStyles.Left };
    private readonly TrackBar _slider;
    private readonly Label _number = new() { AutoSize = true, ForeColor = LauncherTheme.GoldLight, BackColor = Color.Transparent, Padding = new Padding(0, 6, 0, 0) };

    public RangeEditor(int min, int max)
    {
        _slider = new TrackBar
        {
            Minimum = min,
            Maximum = max,
            Width = 180,
            TickStyle = TickStyle.None,
            BackColor = LauncherTheme.Panel,
            SmallChange = 1,
            LargeChange = Math.Max(1, (max - min) / 10),
        };
        _slider.ValueChanged += (_, _) => _number.Text = _slider.Value.ToString(CultureInfo.InvariantCulture);
        _panel.Controls.Add(_slider);
        _panel.Controls.Add(_number);
    }

    public override Control Control => _panel;

    public override string Value
    {
        get => _slider.Value.ToString(CultureInfo.InvariantCulture);
        set
        {
            var number = int.TryParse(value, NumberStyles.AllowLeadingSign, CultureInfo.InvariantCulture, out var parsed) ? parsed : _slider.Minimum;
            _slider.Value = Math.Clamp(number, _slider.Minimum, _slider.Maximum);
            _number.Text = _slider.Value.ToString(CultureInfo.InvariantCulture);
        }
    }
}
