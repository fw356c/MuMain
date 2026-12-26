namespace MuLauncher.Core;

/// <summary>How the options window edits a setting.</summary>
public enum SettingKind
{
    /// <summary>A check box: "1" or "0".</summary>
    Toggle,
    /// <summary>A list of fixed values.</summary>
    Choice,
    /// <summary>A whole number from Min to Max.</summary>
    Range,
}
