using System.Text;

namespace MuLauncher.Core;

/// <summary>
/// Where the game keeps config.ini: the same rules as the client's Core/Platform/UserFolder.cpp, so the launcher edits
/// the file the game reads. MU_USER_FOLDER when set; else %APPDATA%\MuMain\&lt;name&gt;, the name being the
/// distributor's [Client] Name of config.ini.template, or the install folder's name and a hash of its path.
/// The game's working directory is that path, so the launcher starts it in the client folder.
/// </summary>
public static class UserFolderLocator
{
    public const string VariableName = "MU_USER_FOLDER";
    public const string DefaultsFile = "config.ini.template";
    public const string ConfigFile = "config.ini";
    public const string Organization = "MuMain";
    private const int MaxClientNameLength = 64;
    private const int MaxInstallNameLength = 32;
    private const string FallbackName = "MuMain";
    private const ulong FnvOffsetBasis = 14695981039346656037UL;
    private const ulong FnvPrime = 1099511628211UL;

    /// <summary>The folder for the client in `clientFolder`; `appData` is the roaming application data folder.</summary>
    public static string Resolve(string clientFolder, string? variable, string appData, string? defaultsIni)
    {
        if (!string.IsNullOrEmpty(variable))
        {
            return variable;
        }

        var name = ClientNameFromDefaults(defaultsIni) ?? InstallFolderName(clientFolder);
        return Path.Combine(appData, Organization, name);
    }

    /// <summary>The [Client] Name of the shipped defaults when it is a plain folder name; null otherwise.</summary>
    public static string? ClientNameFromDefaults(string? defaultsIni)
    {
        var inClientSection = false;
        foreach (var rawLine in (defaultsIni ?? string.Empty).Split('\n'))
        {
            var line = TrimAscii(rawLine);
            if (line.Length >= 2 && line[0] == '[' && line[^1] == ']')
            {
                inClientSection = TrimAscii(line[1..^1]).Equals("Client", StringComparison.OrdinalIgnoreCase);
                continue;
            }

            var equals = line.IndexOf('=');
            if (inClientSection && equals >= 0 && TrimAscii(line[..equals]).Equals("Name", StringComparison.OrdinalIgnoreCase))
            {
                var name = TrimAscii(line[(equals + 1)..]);
                return IsPlainFolderName(name) ? name : null;
            }
        }

        return null;
    }

    /// <summary>"&lt;folder name&gt;-&lt;hash&gt;": FNV-1a 64 of the UTF-8 path without trailing separators, low 32 bits.</summary>
    public static string InstallFolderName(string clientFolder)
    {
        var full = clientFolder;
        while (full.Length > 1 && (full[^1] == '/' || full[^1] == '\\'))
        {
            full = full[..^1];
        }

        var utf8 = Encoding.UTF8.GetBytes(full);
        var hash = FnvOffsetBasis;
        foreach (var b in utf8)
        {
            hash ^= b;
            hash *= FnvPrime;
        }

        var name = SanitizedName(FileNameOf(full));
        return $"{name}-{hash & 0xFFFFFFFFUL:x8}";
    }

    // Each UTF-8 byte that isn't a letter, digit, space, '-', '_' or '.' becomes '_', as the client does.
    private static string SanitizedName(string fileName)
    {
        var builder = new StringBuilder();
        foreach (var b in Encoding.UTF8.GetBytes(fileName))
        {
            builder.Append(IsNameByte(b) ? (char)b : '_');
        }

        var name = builder.Length > MaxInstallNameLength ? builder.ToString(0, MaxInstallNameLength) : builder.ToString();
        return name.Length == 0 || name[0] == '.' ? FallbackName : name;
    }

    // The last segment, '/' or '\' separated; a drive alone ("C:") has none.
    private static string FileNameOf(string path)
    {
        var name = path[(path.LastIndexOfAny(['/', '\\']) + 1)..];
        return name.Length == 2 && name[1] == ':' ? string.Empty : name;
    }

    private static bool IsPlainFolderName(string name) =>
        name.Length > 0 && name.Length <= MaxClientNameLength && name[0] != '.' && name.All(c => c < 0x80 && IsNameByte((byte)c));

    private static bool IsNameByte(byte b) => char.IsAsciiLetterOrDigit((char)b) || b == ' ' || b == '-' || b == '_' || b == '.';

    private static string TrimAscii(string text) => text.Trim(' ', '\t', '\r', '\n', '\v', '\f');
}
