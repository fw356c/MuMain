using System.ComponentModel;
using System.Diagnostics;
using System.Runtime.InteropServices;

namespace MuLauncher;

/// <summary>The launcher that already runs from the same .exe, for a second one to show instead of itself.</summary>
internal static class RunningLauncher
{
    private const int Restore = 9;

    /// <summary>Brings its window to the front; false when it has none this launcher may touch.</summary>
    public static bool BringToFront(string exePath)
    {
        foreach (var process in Process.GetProcessesByName(Path.GetFileNameWithoutExtension(exePath)))
        {
            using (process)
            {
                if (process.Id != Environment.ProcessId && WindowOf(process, exePath) is var window && window != IntPtr.Zero)
                {
                    if (IsIconic(window))
                    {
                        ShowWindow(window, Restore);
                    }

                    // The options window, when it is open: the main one takes no input then.
                    return SetForegroundWindow(GetLastActivePopup(window));
                }
            }
        }

        return false;
    }

    private static IntPtr WindowOf(Process process, string exePath)
    {
        try
        {
            return string.Equals(process.MainModule?.FileName, exePath, StringComparison.OrdinalIgnoreCase) ? process.MainWindowHandle : IntPtr.Zero;
        }
        catch (Exception exception) when (exception is Win32Exception or InvalidOperationException)
        {
            // It runs as administrator, or has just ended.
            return IntPtr.Zero;
        }
    }

    [DllImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool IsIconic(IntPtr window);

    [DllImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool ShowWindow(IntPtr window, int command);

    [DllImport("user32.dll")]
    private static extern IntPtr GetLastActivePopup(IntPtr window);

    [DllImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool SetForegroundWindow(IntPtr window);
}
