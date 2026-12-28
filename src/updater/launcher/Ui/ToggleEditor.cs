namespace MuLauncher.Ui;

/// <summary>An on/off switch: "1" on, "0" off, or the other way round for the keys that turn something off.</summary>
internal sealed class ToggleEditor : SettingEditor
{
    private readonly ThemeSwitch _switch = new() { Anchor = AnchorStyles.Left };
    private readonly string _on;
    private readonly string _off;

    public ToggleEditor(bool inverted)
    {
        (_on, _off) = inverted ? ("0", "1") : ("1", "0");
    }

    public override Control Control => _switch;

    public override string Value
    {
        get => _switch.Checked ? _on : _off;
        set => _switch.Checked = value == _on;
    }
}
