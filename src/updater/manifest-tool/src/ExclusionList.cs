using System.Text.RegularExpressions;

namespace MuManifestTool;

/// <summary>
/// The files the PC manifest leaves out (the player's settings, logs, screenshots, build by-products). The patterns
/// are data: exclusions.txt next to the tool, whose header says how they match.
/// </summary>
public sealed class ExclusionList
{
    public const string DefaultFileName = "exclusions.txt";

    private const char CommentStart = '#';
    private const char Separator = '/';

    private readonly List<Regex> _namePatterns = [];
    private readonly List<Regex> _pathPatterns = [];
    private readonly List<string> _folderPrefixes = [];

    public ExclusionList(IEnumerable<string> lines)
    {
        foreach (var rawLine in lines)
        {
            var line = rawLine.Trim();
            if (line.Length == 0 || line[0] == CommentStart)
            {
                continue;
            }

            AddPattern(line.Replace('\\', Separator));
        }
    }

    public static ExclusionList LoadDefault() =>
        new(File.ReadAllLines(Path.Combine(AppContext.BaseDirectory, DefaultFileName)));

    /// <summary>Whether a client-relative path ('/' separators) stays out of the manifest.</summary>
    public bool IsExcluded(string relativePath)
    {
        foreach (var prefix in _folderPrefixes)
        {
            if (relativePath.StartsWith(prefix, StringComparison.OrdinalIgnoreCase))
            {
                return true;
            }
        }

        var name = relativePath[(relativePath.LastIndexOf(Separator) + 1)..];
        return _namePatterns.Any(pattern => pattern.IsMatch(name))
               || _pathPatterns.Any(pattern => pattern.IsMatch(relativePath));
    }

    private void AddPattern(string pattern)
    {
        if (pattern.EndsWith(Separator))
        {
            _folderPrefixes.Add(pattern.TrimStart(Separator));
            return;
        }

        var target = pattern.Contains(Separator) ? _pathPatterns : _namePatterns;
        target.Add(GlobToRegex(pattern.TrimStart(Separator)));
    }

    private static Regex GlobToRegex(string glob)
    {
        var expression = Regex.Escape(glob).Replace(@"\*", "[^/]*").Replace(@"\?", "[^/]");
        return new Regex($"^{expression}$", RegexOptions.IgnoreCase | RegexOptions.CultureInvariant);
    }
}
