using MuLauncher.Core;

namespace MuLauncher.Ui;

/// <summary>A drop-down list of the setting's values, showing their labels.</summary>
internal sealed class ChoiceEditor : SettingEditor
{
    private readonly ThemeComboBox _list;
    private readonly IReadOnlyList<SettingChoice> _choices;

    public ChoiceEditor(IReadOnlyList<SettingChoice> choices)
    {
        _choices = choices;
        _list = new ThemeComboBox();
        _list.Items.AddRange(choices.Select(choice => (object)choice.Label).ToArray());
    }

    public override Control Control => _list;

    public override string Value
    {
        get => _list.SelectedIndex >= 0 ? _choices[_list.SelectedIndex].Value : string.Empty;
        set => _list.SelectedIndex = Math.Max(0, _choices.ToList().FindIndex(choice => choice.Value == value));
    }
}
