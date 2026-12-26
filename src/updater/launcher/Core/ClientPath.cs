namespace MuLauncher.Core;

/// <summary>
/// Paths of the manifest, which come from the network: only plain relative paths inside the client folder are
/// accepted, so a manifest can never reach a file outside it.
/// </summary>
public static class ClientPath
{
    private const int MaxPathLength = 400;

    /// <summary>A relative path with '/' separators, no empty, "." or ".." segment, no drive, colon or backslash.</summary>
    public static bool IsSafeRelative(string? path)
    {
        if (string.IsNullOrEmpty(path) || path.Length > MaxPathLength || path.StartsWith('/'))
        {
            return false;
        }

        if (path.Any(c => char.IsControl(c) || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|'))
        {
            return false;
        }

        foreach (var segment in path.Split('/'))
        {
            if (segment.Length == 0 || segment == "." || segment == ".." || segment.EndsWith('.') || segment.EndsWith(' '))
            {
                return false;
            }
        }

        return true;
    }

    /// <summary>The full path of `relative` under `root`; throws when it would leave the root.</summary>
    public static string Resolve(string root, string relative)
    {
        if (!IsSafeRelative(relative))
        {
            throw new ArgumentException($"Not a safe relative path: {relative}", nameof(relative));
        }

        var fullRoot = Path.TrimEndingDirectorySeparator(Path.GetFullPath(root));
        var full = Path.GetFullPath(Path.Combine(fullRoot, relative.Replace('/', Path.DirectorySeparatorChar)));
        if (!full.StartsWith(fullRoot + Path.DirectorySeparatorChar, StringComparison.OrdinalIgnoreCase))
        {
            throw new ArgumentException($"Path leaves the client folder: {relative}", nameof(relative));
        }

        return full;
    }
}
