namespace MuLauncher.Ui;

/// <summary>The control that edits one setting of the options window, with the value as config.ini writes it.</summary>
internal abstract class SettingEditor
{
    public abstract Control Control { get; }

    public abstract string Value { get; set; }
}
