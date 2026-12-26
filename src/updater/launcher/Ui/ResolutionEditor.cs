using MuLauncher.Core;

namespace MuLauncher.Ui;

/// <summary>The window's resolution ([Window] Width and Height), from the main display's modes and the current one.</summary>
internal sealed class ResolutionEditor
{
    private readonly ComboBox _list = ChoiceEditor.StyledComboBox();
    private readonly IReadOnlyList<(int Width, int Height)> _displayModes;
    private IReadOnlyList<(int Width, int Height)> _resolutions = [];

    public ResolutionEditor(IReadOnlyList<(int Width, int Height)> displayModes)
    {
        _displayModes = displayModes;
    }

    public Control Control => _list;

    public (int Width, int Height) Value
    {
        get => _list.SelectedIndex >= 0 ? _resolutions[_list.SelectedIndex] : (GameSettingsCatalog.DefaultWidth, GameSettingsCatalog.DefaultHeight);
        set
        {
            _resolutions = ResolutionList.Build(_displayModes, value);
            _list.Items.Clear();
            _list.Items.AddRange(_resolutions.Select(mode => (object)$"{mode.Width} x {mode.Height}").ToArray());
            _list.SelectedIndex = _resolutions.ToList().IndexOf(value);
        }
    }
}
