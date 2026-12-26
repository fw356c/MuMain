namespace MuLauncher.Core;

/// <summary>One value of a choice setting, as written to config.ini, and its label in the launcher.</summary>
public sealed record SettingChoice(string Value, string Label);
