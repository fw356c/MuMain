namespace MuLauncher.Core;

/// <summary>The client version of the last complete update, kept in the launcher's work folder for the footer.</summary>
public static class InstalledVersion
{
    private const string FileName = "version.txt";

    public static string? Read(string root)
    {
        try
        {
            var text = File.ReadAllText(PathIn(root)).Trim();
            return text.Length == 0 ? null : text;
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException)
        {
            return null;
        }
    }

    public static void Write(string root, string version)
    {
        Directory.CreateDirectory(Path.Combine(root, ProtectedFiles.WorkFolder));
        File.WriteAllText(PathIn(root), version);
    }

    private static string PathIn(string root) => Path.Combine(root, ProtectedFiles.WorkFolder, FileName);
}
