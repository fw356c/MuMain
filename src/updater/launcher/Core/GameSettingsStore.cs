using System.Globalization;
using System.Text;

namespace MuLauncher.Core;

/// <summary>
/// The game's config.ini as the options window sees it: the catalog's settings read with the client's validation
/// (an invalid value shows as the default) and written back without touching any other line.
/// </summary>
public sealed class GameSettingsStore
{
    private readonly IniDocument _ini;
    private readonly Encoding _encoding;

    private GameSettingsStore(string? path, IniDocument ini, Encoding encoding)
    {
        ConfigPath = path;
        _ini = ini;
        _encoding = encoding;
    }

    /// <summary>The file this store saves to; null for a store over text only (the shipped defaults).</summary>
    public string? ConfigPath { get; }

    /// <summary>
    /// config.ini at `configPath`. Missing, it starts as the game would create it: a copy of a config.ini next to the
    /// game (`legacyPath`, from clients that kept it there), else the shipped defaults, else empty.
    /// </summary>
    public static GameSettingsStore Open(string configPath, string? legacyPath, string? defaultsText)
    {
        if (File.Exists(configPath))
        {
            return FromBytes(configPath, File.ReadAllBytes(configPath));
        }

        if (!string.IsNullOrEmpty(legacyPath) && File.Exists(legacyPath))
        {
            return FromBytes(configPath, File.ReadAllBytes(legacyPath));
        }

        return new GameSettingsStore(configPath, IniDocument.Parse(defaultsText ?? string.Empty), Encoding.Latin1);
    }

    /// <summary>A read-only view of INI text, e.g. config.ini.template for the "Padrão" button.</summary>
    public static GameSettingsStore FromText(string? text) =>
        new(null, IniDocument.Parse(text ?? string.Empty), Encoding.Latin1);

    public string Get(GameSetting setting) => Normalize(setting, _ini.Get(setting.Section, setting.Key));

    public void Set(GameSetting setting, string value) => _ini.Set(setting.Section, setting.Key, Normalize(setting, value));

    public (int Width, int Height) GetResolution()
    {
        var width = ReadPositive(GameSettingsCatalog.WidthKey, GameSettingsCatalog.DefaultWidth);
        var height = ReadPositive(GameSettingsCatalog.HeightKey, GameSettingsCatalog.DefaultHeight);
        return (width, height);
    }

    public void SetResolution(int width, int height)
    {
        _ini.Set(GameSettingsCatalog.WindowSection, GameSettingsCatalog.WidthKey, width.ToString(CultureInfo.InvariantCulture));
        _ini.Set(GameSettingsCatalog.WindowSection, GameSettingsCatalog.HeightKey, height.ToString(CultureInfo.InvariantCulture));
    }

    /// <summary>Every setting of the catalog and the resolution as `defaults` has them.</summary>
    public void CopyFrom(GameSettingsStore defaults)
    {
        foreach (var setting in GameSettingsCatalog.All)
        {
            Set(setting, defaults.Get(setting));
        }

        var (width, height) = defaults.GetResolution();
        SetResolution(width, height);
    }

    /// <summary>Writes config.ini through a temporary file, so a failure never leaves it half-written.</summary>
    public void Save()
    {
        if (ConfigPath is null)
        {
            throw new InvalidOperationException("This store has no file.");
        }

        Directory.CreateDirectory(Path.GetDirectoryName(ConfigPath)!);
        var temporary = ConfigPath + ".tmp";
        File.WriteAllBytes(temporary, ConfigFileText.Encode(_ini.ToString(), _encoding));
        File.Move(temporary, ConfigPath, overwrite: true);
    }

    /// <summary>`value` as the client reads it, in the form the catalog writes; the default when it is invalid.</summary>
    public static string Normalize(GameSetting setting, string? value)
    {
        var text = value?.Trim() ?? string.Empty;
        return setting.Kind switch
        {
            SettingKind.Toggle => TryParseInt(text, out var number) ? (number != 0 ? "1" : "0") : setting.Default,
            SettingKind.Range => TryParseInt(text, out var number)
                ? Math.Clamp(number, setting.Min, setting.Max).ToString(CultureInfo.InvariantCulture)
                : setting.Default,
            _ => setting.Choices?.FirstOrDefault(choice => choice.Value.Equals(text, StringComparison.OrdinalIgnoreCase))?.Value ?? setting.Default,
        };
    }

    private static GameSettingsStore FromBytes(string path, byte[] bytes)
    {
        var file = ConfigFileText.Decode(bytes);
        return new GameSettingsStore(path, IniDocument.Parse(file.Text), file.Encoding);
    }

    private int ReadPositive(string key, int fallback) =>
        TryParseInt(_ini.Get(GameSettingsCatalog.WindowSection, key) ?? string.Empty, out var value) && value > 0 ? value : fallback;

    private static bool TryParseInt(string text, out int value) =>
        int.TryParse(text, NumberStyles.AllowLeadingSign, CultureInfo.InvariantCulture, out value);
}
