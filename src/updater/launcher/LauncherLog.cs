using MuLauncher.Core;

namespace MuLauncher;

/// <summary>A short log in the launcher's work folder (.mu-update/launcher.log), for support; never required.</summary>
internal static class LauncherLog
{
    private const string FileName = "launcher.log";
    private const long MaxSize = 256 * 1024;

    public static void Write(string clientRoot, string message)
    {
        try
        {
            var folder = Path.Combine(clientRoot, ProtectedFiles.WorkFolder);
            Directory.CreateDirectory(folder);
            var path = Path.Combine(folder, FileName);
            if (File.Exists(path) && new FileInfo(path).Length > MaxSize)
            {
                File.Delete(path);
            }

            File.AppendAllText(path, $"{DateTime.Now:yyyy-MM-dd HH:mm:ss} {message}{Environment.NewLine}");
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException)
        {
        }
    }
}
