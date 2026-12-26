namespace MuLauncher.Core;

/// <summary>
/// The player's files and the launcher's own work folder. The manifest never lists them (the manifest tool excludes
/// them); this is the launcher's second line, so even a wrong manifest cannot overwrite a player's settings.
/// </summary>
public static class ProtectedFiles
{
    /// <summary>The launcher's work folder in the client root: downloads in progress, the hash cache, the version.</summary>
    public const string WorkFolder = ".mu-update";

    private static readonly string[] ProtectedRootFolders = [WorkFolder + "/", "Screenshots/", "Logs/"];

    public static bool IsProtected(string relativePath)
    {
        if (relativePath.Equals("config.ini", StringComparison.OrdinalIgnoreCase) ||
            relativePath.EndsWith(".log", StringComparison.OrdinalIgnoreCase))
        {
            return true;
        }

        return ProtectedRootFolders.Any(folder => relativePath.StartsWith(folder, StringComparison.OrdinalIgnoreCase));
    }
}
