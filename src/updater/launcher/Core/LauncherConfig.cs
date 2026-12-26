namespace MuLauncher.Core;

/// <summary>
/// launcher.ini next to the launcher: where the update channel and the site are. The build writes it from the game
/// server's address; a key missing there falls back to the address compiled into the launcher.
/// </summary>
public sealed record LauncherConfig(Uri? UpdateUrl, Uri? SiteUrl)
{
    public const string FileName = "launcher.ini";
    public const string Section = "Launcher";
    public const string UpdateUrlKey = "UpdateUrl";
    public const string SiteUrlKey = "SiteUrl";

    public static LauncherConfig Load(string? iniText, string? compiledUpdateUrl, string? compiledSiteUrl)
    {
        var ini = IniDocument.Parse(iniText ?? string.Empty);
        var updateUrl = ParseUrl(Read(ini, UpdateUrlKey) ?? compiledUpdateUrl, asFolder: true);
        var siteUrl = ParseUrl(Read(ini, SiteUrlKey) ?? compiledSiteUrl, asFolder: false);
        return new LauncherConfig(updateUrl, siteUrl);
    }

    /// <summary>An absolute http(s) URL; a folder URL always ends with '/', so file names resolve inside it.</summary>
    public static Uri? ParseUrl(string? text, bool asFolder)
    {
        var trimmed = text?.Trim();
        if (string.IsNullOrEmpty(trimmed))
        {
            return null;
        }

        if (asFolder && !trimmed.EndsWith('/'))
        {
            trimmed += "/";
        }

        if (!Uri.TryCreate(trimmed, UriKind.Absolute, out var url) || (url.Scheme != Uri.UriSchemeHttp && url.Scheme != Uri.UriSchemeHttps))
        {
            return null;
        }

        return url;
    }

    // In the [Launcher] section, or before any section.
    private static string? Read(IniDocument ini, string key)
    {
        var value = ini.Get(Section, key) ?? ini.Get(string.Empty, key);
        return string.IsNullOrWhiteSpace(value) ? null : value;
    }
}
