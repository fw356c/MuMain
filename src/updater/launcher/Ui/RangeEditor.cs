using System.Globalization;

namespace MuLauncher.Ui;

/// <summary>A slider for a whole number from the setting's minimum to its maximum, with the number beside it.</summary>
internal sealed class RangeEditor : SettingEditor
{
    private readonly Panel _panel = new() { Size = new Size(230, 28), BackColor = Color.Transparent, Anchor = AnchorStyles.Left };
    private readonly ThemeSlider _slider;
    private readonly Label _number = new() { TextAlign = ContentAlignment.MiddleRight, ForeColor = LauncherTheme.Text, BackColor = Color.Transparent };

    public RangeEditor(int min, int max)
    {
        _slider = new ThemeSlider(min, max);
        _slider.SetBounds(0, 0, 186, 28);
        _number.SetBounds(188, 0, 42, 28);
        _slider.ValueChanged += (_, _) => ShowNumber();
        _panel.Controls.Add(_slider);
        _panel.Controls.Add(_number);
        ShowNumber();
    }

    public override Control Control => _panel;

    public override string Value
    {
        get => _slider.Value.ToString(CultureInfo.InvariantCulture);
        set
        {
            if (int.TryParse(value, NumberStyles.AllowLeadingSign, CultureInfo.InvariantCulture, out var number))
            {
                _slider.Value = number;
            }
        }
    }

    private void ShowNumber() => _number.Text = _slider.Value.ToString(CultureInfo.InvariantCulture);
}
