namespace MuLauncher.Core;

/// <summary>
/// The launcher replacing itself: the new one is downloaded next to it as "&lt;name&gt;.new.exe" and checked, the
/// running one is renamed to "&lt;name&gt;.old.exe" (Windows allows renaming a running program), the new one takes its
/// name, and the launcher starts again. The next start removes the old one.
/// </summary>
public static class SelfUpdate
{
    /// <summary>The argument the restarted launcher gets, so a launcher that still differs stops instead of looping.</summary>
    public const string RestartedArgument = "--after-self-update";

    public static string NewPath(string exePath) => SiblingPath(exePath, ".new");

    public static string OldPath(string exePath) => SiblingPath(exePath, ".old");

    /// <summary>True when the running launcher's size or SHA-256 differs from the manifest's.</summary>
    public static bool IsOutdated(string exePath, ManifestEntry launcher)
    {
        var info = new FileInfo(exePath);
        return !info.Exists || info.Length != launcher.Size || FileHash.ComputeSha256(exePath) != launcher.Sha256;
    }

    /// <summary>Puts the checked `newPath` in place of `exePath`, keeping the running one as the old copy.</summary>
    public static void Swap(string exePath, string newPath)
    {
        var oldPath = OldPath(exePath);
        File.Delete(oldPath);
        File.Move(exePath, oldPath);
        try
        {
            File.Move(newPath, exePath);
        }
        catch
        {
            File.Move(oldPath, exePath);
            throw;
        }
    }

    /// <summary>Removes the old copy and a stale download; false while the old launcher is still closing.</summary>
    public static bool TryCleanUp(string exePath)
    {
        try
        {
            File.Delete(OldPath(exePath));
            File.Delete(NewPath(exePath));
            return true;
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException)
        {
            return false;
        }
    }

    private static string SiblingPath(string exePath, string suffix)
    {
        var folder = Path.GetDirectoryName(exePath) ?? string.Empty;
        return Path.Combine(folder, Path.GetFileNameWithoutExtension(exePath) + suffix + Path.GetExtension(exePath));
    }
}
