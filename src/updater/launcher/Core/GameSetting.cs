namespace MuLauncher.Core;

/// <summary>A key of the game's config.ini that the launcher's options window edits, with the client's default.
/// `Inverted`: the key turns something off, so the window shows the opposite (on = "0").</summary>
public sealed record GameSetting(
    string Group,
    string Section,
    string Key,
    string Label,
    SettingKind Kind,
    string Default,
    IReadOnlyList<SettingChoice>? Choices = null,
    int Min = 0,
    int Max = 0,
    bool Inverted = false);
