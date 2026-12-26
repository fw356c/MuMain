namespace MuLauncher.Core;

/// <summary>
/// An INI file edited in place: every line, comment and unknown key stays as it was; a changed key keeps its line,
/// a new key goes at the end of its section. Sections and keys match ignoring case, the first one wins, as Windows'
/// GetPrivateProfileString (which the game reads config.ini with) does. Keys before any section are in section "".
/// </summary>
public sealed class IniDocument
{
    private readonly List<string> _lines;
    private readonly string _newline;
    private readonly bool _endsWithNewline;

    private IniDocument(List<string> lines, string newline, bool endsWithNewline)
    {
        _lines = lines;
        _newline = newline;
        _endsWithNewline = endsWithNewline;
    }

    public static IniDocument Parse(string text)
    {
        var newline = text.Contains("\r\n", StringComparison.Ordinal) ? "\r\n" : "\n";
        var endsWithNewline = text.Length == 0 || text.EndsWith('\n');
        var lines = text.Split('\n').Select(line => line.TrimEnd('\r')).ToList();
        if (endsWithNewline)
        {
            lines.RemoveAt(lines.Count - 1);
        }

        return new IniDocument(lines, newline, endsWithNewline);
    }

    public string? Get(string section, string key)
    {
        var index = FindKey(section, key);
        return index < 0 ? null : ValueOf(_lines[index]);
    }

    public void Set(string section, string key, string value)
    {
        var index = FindKey(section, key);
        if (index >= 0)
        {
            var line = _lines[index];
            _lines[index] = line[..line.IndexOf('=')].TrimEnd() + "=" + value;
            return;
        }

        var header = FindSection(section);
        if (header < 0 && section.Length > 0)
        {
            _lines.Add($"[{section}]");
            _lines.Add($"{key}={value}");
            return;
        }

        _lines.Insert(EndOfSectionContent(header), $"{key}={value}");
    }

    public override string ToString()
    {
        var text = string.Join(_newline, _lines);
        return _endsWithNewline && _lines.Count > 0 ? text + _newline : text;
    }

    private int FindKey(string section, string key)
    {
        var current = string.Empty;
        for (var i = 0; i < _lines.Count; i++)
        {
            if (TrySectionName(_lines[i], out var name))
            {
                current = name;
                continue;
            }

            if (current.Equals(section, StringComparison.OrdinalIgnoreCase) && KeyOf(_lines[i]) is { } found &&
                found.Equals(key, StringComparison.OrdinalIgnoreCase))
            {
                return i;
            }
        }

        return -1;
    }

    // The header line of `section`; -1 for the part before any section, and when it is missing.
    private int FindSection(string section)
    {
        for (var i = 0; i < _lines.Count; i++)
        {
            if (TrySectionName(_lines[i], out var name) && name.Equals(section, StringComparison.OrdinalIgnoreCase))
            {
                return i;
            }
        }

        return -1;
    }

    // After the section's last key line (comments and blank lines after it stay with the next section).
    private int EndOfSectionContent(int header)
    {
        var insertAt = header + 1;
        for (var i = header + 1; i < _lines.Count && !TrySectionName(_lines[i], out _); i++)
        {
            if (KeyOf(_lines[i]) is not null)
            {
                insertAt = i + 1;
            }
        }

        return insertAt;
    }

    private static bool TrySectionName(string line, out string name)
    {
        var trimmed = line.Trim();
        if (trimmed.Length >= 2 && trimmed[0] == '[' && trimmed[^1] == ']')
        {
            name = trimmed[1..^1].Trim();
            return true;
        }

        name = string.Empty;
        return false;
    }

    private static string? KeyOf(string line)
    {
        var trimmed = line.TrimStart();
        if (trimmed.StartsWith(';') || trimmed.StartsWith('#'))
        {
            return null;
        }

        var equals = trimmed.IndexOf('=');
        return equals <= 0 ? null : trimmed[..equals].Trim();
    }

    private static string ValueOf(string line) => line[(line.IndexOf('=') + 1)..].Trim();
}
