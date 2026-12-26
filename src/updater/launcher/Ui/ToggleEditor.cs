namespace MuLauncher.Ui;

/// <summary>A check box: "1" checked, "0" not.</summary>
internal sealed class ToggleEditor : SettingEditor
{
    private readonly CheckBox _box = new()
    {
        AutoSize = true,
        FlatStyle = FlatStyle.Flat,
        BackColor = Color.Transparent,
        ForeColor = LauncherTheme.Text,
        Anchor = AnchorStyles.Left,
    };

    public override Control Control => _box;

    public override string Value
    {
        get => _box.Checked ? "1" : "0";
        set => _box.Checked = value == "1";
    }
}
